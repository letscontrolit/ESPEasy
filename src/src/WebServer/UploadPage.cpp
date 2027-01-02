#include "../WebServer/UploadPage.h"

#include "../WebServer/AccessControl.h"
#include "../WebServer/ESPEasy_WebServer.h"
#include "../WebServer/Markup_Buttons.h"
#include "../WebServer/HTML_wrappers.h"

#include "../Helpers/ESPEasy_Storage.h"
#include "../Helpers/StringConverter.h"
#if FEATURE_TARSTREAM_SUPPORT
# include "../Helpers/TarStream.h"
#endif // if FEATURE_TARSTREAM_SUPPORT
#include "../../ESPEasy-Globals.h"


#ifdef WEBSERVER_UPLOAD

# ifndef FEATURE_UPLOAD_CLEANUP_CONFIG
#  define FEATURE_UPLOAD_CLEANUP_CONFIG 1 // Enable/Disable removing of extcfg<tasknr>.dat files when a .tar file is uploaded having
                                          // a valid config.dat included
# endif // ifndef FEATURE_UPLOAD_CLEANUP_CONFIG

// ********************************************************************************
// Web Interface upload page
// ********************************************************************************
uploadResult_e uploadResult = uploadResult_e::UploadStarted;

void handle_upload() {
  if (!startStream_send_stdTemplate(MENU_INDEX_TOOLS)) { return; }

  addHtml(F(
            "<form enctype='multipart/form-data' method='post'><p>Upload settings file:<br><input type='file' name='datafile' size='40'></p><div><input class='button link' type='submit' value='Upload'></div><input type='hidden' name='edit' value='1'></form>"));
  sendTail_stdtemplate();
  free_string(printWebString);
  printToWeb     = false;
}

// ********************************************************************************
// Web Interface upload page
// ********************************************************************************
void handle_upload_post() {
  # ifndef BUILD_NO_RAM_TRACKER
  checkRAM(F("handle_upload_post"));
  # endif // ifndef BUILD_NO_RAM_TRACKER

  if (!startStream_send_stdTemplate(MENU_INDEX_TOOLS)) { return; }

  switch (uploadResult) {
    case uploadResult_e::Success:
    case uploadResult_e::SuccessReboot:
      addHtml(F("Upload OK!<BR>"));

      if (uploadResult_e::SuccessReboot == uploadResult) { // Enable string de-duplication
        addHtml(F("<font color='red'>"));
        addHtml(F("You REALLY need to reboot to apply all settings..."));
        addHtml(F("</font>&nbsp;"));
        addWideButton(F("/?cmd=reboot"), F("Reboot now"));
        addHtml(F("<BR>"));
      } else {
        addHtml(F("You may"));
        addHtml(F(" need to reboot to apply all settings..."));
      }
      LoadSettings();
      break;
    case uploadResult_e::InvalidFile:
      addHtml(F("<font color='red'>"));
      addHtml(F("Upload file invalid!"));
      addHtml(F("</font><BR>"));
      break;
    case uploadResult_e::NoFilename:
      addHtml(F("<font color='red'>"));
      addHtml(F("No filename!"));
      addHtml(F("</font><BR>"));
      break;
    case uploadResult_e::WriteError:
      addHtml(F("<font color='red'>"));
      addHtml(F("Upload failed, not all data is stored! Check the log and free space."));
      addHtml(F("</font><BR>"));
      break;
    case uploadResult_e::UploadStarted:
      break;
  }

  addHtml(F("Upload finished"));
  sendTail_stdtemplate();
  free_string(printWebString);
  printToWeb     = false;
}

# ifdef WEBSERVER_NEW_UI
void handle_upload_json() {
  #  ifndef BUILD_NO_RAM_TRACKER
  checkRAM(F("handle_upload_post"));
  #  endif // ifndef BUILD_NO_RAM_TRACKER
  uint8_t result = static_cast<int>(uploadResult);

  if (!isLoggedIn()) { result = 255; }

  TXBuffer.startJsonStream();
  addHtml('{');
  stream_next_json_object_value(F("status"), result);
  addHtml('}');

  TXBuffer.endStream();
}

# endif // WEBSERVER_NEW_UI

// ********************************************************************************
// Web Interface upload handler
// ********************************************************************************
fs::File uploadFile;
# if FEATURE_TARSTREAM_SUPPORT
TarStream *tarStream = nullptr;
# endif // if FEATURE_TARSTREAM_SUPPORT

// Check before deleting the existing file, so that's not lost when the new file won't fit
static bool uploadFileFits(const String& filename, FileDestination_e destination) {
  if (FileDestination_e::SD == destination) { return true; } // Check flash storage only

  // Length of the entire request, so somewhat more than the file size. 0 when not available.
  const int contentLength = web_server.header(F("Content-Length")).toInt();
  size_t    available     = SpiffsFreeSpace() + 1024u; // Compensate for the extra data in the request
  fs::File  currentFile   = tryOpenFile(filename, F("r"), destination);

  if (currentFile) {
    available += currentFile.size(); // Existing file will be deleted
    currentFile.close();
  }
  return contentLength <= static_cast<int>(available);
}

static void handleFileUploadBase(bool toSDcard) {
  if (!isLoggedIn()) { return; }

  static boolean valid                = false;
  static bool writeError              = false;
  bool receivedConfigDat              = false;
  const FileDestination_e destination = toSDcard ? FileDestination_e::SD : FileDestination_e::ANY;

  HTTPUpload& upload = web_server.upload();

  if (upload.filename.isEmpty())
  {
    uploadResult = uploadResult_e::NoFilename;
    return;
  }

  if (upload.status == UPLOAD_FILE_START)
  {
#ifndef BUILD_NO_DEBUG
    if (loglevelActiveFor(LOG_LEVEL_INFO)) {
      addLogMove(LOG_LEVEL_INFO, concat(F("Upload: START, filename: "), upload.filename));
    }
#endif
    valid        = false;
    writeError   = false;
    uploadResult = uploadResult_e::UploadStarted;
  }
  else if (upload.status == UPLOAD_FILE_WRITE)
  {
    // first data block, if this is the config file, check PID/Version
    if (upload.totalSize == 0)
    {
      if (matchFileType(upload.filename, FileType::CONFIG_DAT)) {
        valid             = validateUploadConfigDat(upload.buf);
        receivedConfigDat = true;
      } else {
        // other files are always assumed valid...
        valid = true;
      }

      if (valid) {
        # if FEATURE_TARSTREAM_SUPPORT

        if ((upload.filename.length() > 3) && upload.filename.substring(upload.filename.length() - 4).equalsIgnoreCase(F(".tar"))) {
          constexpr unsigned size = sizeof(TarStream);
          void *ptr               = special_calloc(1, size);
    
          if (ptr != nullptr) {  
            tarStream = new (ptr) TarStream(upload.filename, destination);
          } else {
            writeError = true;
            addLog(LOG_LEVEL_ERROR, F("Upload: Not enough memory"));
          }
          #  ifndef BUILD_NO_DEBUG

          if (loglevelActiveFor(LOG_LEVEL_INFO)) {
            addLogMove(LOG_LEVEL_INFO, concat(F("Upload: TAR Processing .tar file: "), upload.filename));
          }
          #  endif // ifndef BUILD_NO_DEBUG
        } else
        # endif // if FEATURE_TARSTREAM_SUPPORT
        if (uploadFileFits(upload.filename, destination)) {
          // once we're safe, remove file and create empty one...
          tryDeleteFile(upload.filename, destination);
          uploadFile = tryOpenFile(upload.filename, F("w"), destination);

          if (!uploadFile) {
            writeError = true;
            addLog(LOG_LEVEL_ERROR, concat(F("Upload: Can't create file: "), upload.filename));
          }
        } else {
          writeError = true;
          addLog(LOG_LEVEL_ERROR, concat(F("Upload: Not enough space to save file: "), upload.filename));
        }

        // dont count manual uploads: flashCount();
      }
    }

    # if FEATURE_TARSTREAM_SUPPORT

    if (nullptr != tarStream) {
      tarStream->write(upload.buf, upload.currentSize);
    } else
    # endif // if FEATURE_TARSTREAM_SUPPORT
    {
      if (uploadFile && (uploadFile.write(upload.buf, upload.currentSize) != upload.currentSize)) {
        uploadFile.close(); // Skip the rest of this file
        writeError = true;
        addLog(LOG_LEVEL_ERROR, concat(F("Upload: Error writing file: "), upload.filename));
      }
    }
#ifndef BUILD_NO_DEBUG
    if (loglevelActiveFor(LOG_LEVEL_INFO)) {
      addLogMove(LOG_LEVEL_INFO, concat(F("Upload: WRITE, Bytes: "), upload.currentSize));
    }
#endif
  }
  else if (upload.status == UPLOAD_FILE_END)
  {
    # if FEATURE_TARSTREAM_SUPPORT

    if (nullptr != tarStream) {
      tarStream->flush();

      if (tarStream->hasWriteError()) { writeError = true; }
      #  if FEATURE_EXTENDED_CUSTOM_SETTINGS && FEATURE_UPLOAD_CLEANUP_CONFIG

      // If we have received a valid config.dat, and extended custom settings is available,
      // delete all NOT included extcfg<tasknr>.dat files
      // FIXME Keep this feature enabled ??? (the extra files _can't_ be deleted manually)
      if (!writeError && tarStream->isFileIncluded(getFileName(FileType::CONFIG_DAT))) { // Is config.dat included?
        receivedConfigDat = true;

        for (uint8_t n = 0; n < TASKS_MAX; n++) {
          const String extcfgFilename = SettingsType::getSettingsFileName(SettingsType::Enum::CustomTaskSettings_Type, n);

          if (!tarStream->isFileIncluded(extcfgFilename) &&
              tryDeleteFile(extcfgFilename) && loglevelActiveFor(LOG_LEVEL_INFO)) {
            addLogMove(LOG_LEVEL_INFO, concat(F("Upload: Removing not included extended settings: "), extcfgFilename));
          }
        }
      }
      #  endif // if FEATURE_EXTENDED_CUSTOM_SETTINGS && FEATURE_UPLOAD_CLEANUP_CONFIG
      delete tarStream;
      tarStream = nullptr;
    } else
    # endif // if FEATURE_TARSTREAM_SUPPORT
    {
      if (uploadFile) {
        uploadFile.close();

        // Writes can be buffered, so check the stored size after closing the file
        uploadFile = tryOpenFile(upload.filename, F("r"), destination);

        if (!uploadFile || (uploadFile.size() != upload.totalSize)) {
          writeError = true;
          addLog(LOG_LEVEL_ERROR, concat(F("Upload: File not stored correctly: "), upload.filename));
        }

        if (uploadFile) { uploadFile.close(); }
      }
    }
#ifndef BUILD_NO_DEBUG
    if (loglevelActiveFor(LOG_LEVEL_INFO)) {
      addLogMove(LOG_LEVEL_INFO, concat(F("Upload: END, Size: "), upload.totalSize));
    }
#endif
  }
  else if (upload.status == UPLOAD_FILE_ABORTED)
  {
    # if FEATURE_TARSTREAM_SUPPORT

    if (nullptr != tarStream) {
      delete tarStream; // Also closes the file being extracted
      tarStream = nullptr;
    }
    # endif // if FEATURE_TARSTREAM_SUPPORT

    if (uploadFile) { uploadFile.close(); }
    valid = false;
    addLog(LOG_LEVEL_ERROR, F("Upload: Aborted"));
  }

  if (writeError) {
    uploadResult = uploadResult_e::WriteError;
  }
  else if (valid) {
    if (receivedConfigDat) {
      uploadResult = uploadResult_e::SuccessReboot;
    } else {
      uploadResult = uploadResult_e::Success;
    }
  }
  else {
    uploadResult = uploadResult_e::InvalidFile;
  }
}

void handleFileUpload() {
  # ifndef BUILD_NO_RAM_TRACKER
  checkRAM(F("handleFileUpload"));
  # endif // ifndef BUILD_NO_RAM_TRACKER
  handleFileUploadBase(false);
}

# if FEATURE_SD
void handleSDFileUpload() {
  #  ifndef BUILD_NO_RAM_TRACKER
  checkRAM(F("handleSDFileUpload"));
  #  endif // ifndef BUILD_NO_RAM_TRACKER
  handleFileUploadBase(true);
}

# endif // if FEATURE_SD



#endif // ifdef WEBSERVER_UPLOAD
