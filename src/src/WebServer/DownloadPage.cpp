#include "../WebServer/DownloadPage.h"

#ifdef WEBSERVER_DOWNLOAD

# include "../WebServer/AccessControl.h"
# include "../WebServer/ESPEasy_WebServer.h"
# include "../DataTypes/SettingsType.h"
# include "../Globals/ESPEasy_time.h"
# include "../Globals/Settings.h"
# include "../Helpers/ESPEasy_Storage.h"
# include "../Helpers/StringGenerator_System.h"

# if FEATURE_TARSTREAM_SUPPORT
#  include "../Controller_config/C018_config.h"
#  include "../Controller_config/C023_config.h"
#  include "../Helpers/TarStream.h"
#  include <cstddef>
# endif // if FEATURE_TARSTREAM_SUPPORT

# if FEATURE_TARSTREAM_SUPPORT

// Files that (may) contain usernames, passwords or other secrets
static bool isCredentialsFile(const String& filename) {
  return matchFileType(filename, FileType::SECURITY_DAT) ||
#  if FEATURE_STORE_CREDENTIALS_SEPARATE_FILE
         matchFileType(filename, FileType::DEV_SECURITY_DAT) ||
#  endif // if FEATURE_STORE_CREDENTIALS_SEPARATE_FILE
         matchFileType(filename, FileType::NOTIFICATION_DAT) ||
         matchFileType(filename, FileType::PROVISIONING_DAT);
}

// The LoRaWAN controllers store their session keys in config.dat, in the custom controller settings.
// Also leave these out when the controller isn't included in this build, as the settings can still be present.
static void blankControllerKeys(TarStream& tarStream) {
  constexpr size_t keysOffset = 50; // NetworkSessionKey and AppSessionKey, same location for C018 and C023
  constexpr size_t keysSize   = 66;

#  ifdef USES_C018
  static_assert(offsetof(C018_ConfigStruct, NetworkSessionKey) == keysOffset, "C018: check location of the keys");
  static_assert(offsetof(C018_ConfigStruct, AppSessionKey) + sizeof(C018_ConfigStruct::AppSessionKey) == keysOffset + keysSize,
                "C018: check size of the keys");
#  endif // ifdef USES_C018
#  ifdef USES_C023
  static_assert(offsetof(C023_ConfigStruct, NetworkSessionKey) == keysOffset, "C023: check location of the keys");
  static_assert(offsetof(C023_ConfigStruct, AppSessionKey) + sizeof(C023_ConfigStruct::AppSessionKey) == keysOffset + keysSize,
                "C023: check size of the keys");
#  endif // ifdef USES_C023

  for (controllerIndex_t x = 0; x < CONTROLLER_MAX; ++x) {
    if ((Settings.Protocol[x] == 18) || (Settings.Protocol[x] == 23)) {
      int offset{};
      int max_size{};

      if (SettingsType::getSettingsParameters(SettingsType::Enum::CustomControllerSettings_Type, x, offset, max_size)) {
        tarStream.blankRange(FileType::CONFIG_DAT, offset + keysOffset, keysSize);
      }
    }
  }
}

# endif // if FEATURE_TARSTREAM_SUPPORT

// ********************************************************************************
// Web Interface download page
// ********************************************************************************
static void handle_config_download(bool fullBackup,
                                   bool noCreds) {
  # ifndef BUILD_NO_RAM_TRACKER
  checkRAM(F("handle_download"));
  # endif // ifndef BUILD_NO_RAM_TRACKER

  if (!isLoggedIn()) { return; }
  navMenuIndex = MENU_INDEX_TOOLS;

  //  TXBuffer.startStream();
  //  sendHeadandTail_stdtemplate(_HEAD);


  fs::File dataFile = tryOpenFile(getFileName(FileType::CONFIG_DAT), "r");

  if (!dataFile) {
    return;
  }

  String str = F("attachment; filename=");
  # if FEATURE_TARSTREAM_SUPPORT

  if (fullBackup) {
    str += F("backup_");
  } else
  # endif // if FEATURE_TARSTREAM_SUPPORT
  {
    str += F("config_");
  }

  if (noCreds) {
    str += F("no_creds_");
  }
  str += strformat(F("%s_U%d_Build%s_"),
                   Settings.getName().c_str(),
                   Settings.Unit,
                   getSystemBuildString().c_str());

  if (node_time.systemTimePresent())
  {
    str += node_time.getDateTimeString('\0', '\0', '\0');
  }

  # if FEATURE_TARSTREAM_SUPPORT
  bool useTarFile       = false;
  const int  equalsSign = str.indexOf('=');
  TarStream *tarStream  = (fullBackup || !Settings.DisableSaveConfigAsTar())
    ? new TarStream(str.substring(equalsSign + 1) + F(".tar"))
    : nullptr;

  if (fullBackup && (nullptr != tarStream)) {
    #  if defined(ESP8266)

    fs::Dir dir = ESPEASY_FS.openDir("");

    while (dir.next()) {
      fs::File file = dir.openFile("r");

      if (file) {
        if (!noCreds || !isCredentialsFile(file.name())) {
          tarStream->addFile(file.name(), file.size());
        }
        file.close();
      }
    }
    #  endif // if defined(ESP8266)
    #  if defined(ESP32)
    fs::File root = ESPEASY_FS.open("/");
    fs::File file = root.openNextFile();

    while (file) {
      if (!file.isDirectory()) {
        if (!noCreds || !isCredentialsFile(file.name())) {
          tarStream->addFileIfExists(file.name());
        }
      }
      file = root.openNextFile();
    }
    #  endif // if defined(ESP32)
  } else {
    if (nullptr != tarStream) {
      tarStream->addFile(dataFile.name(), dataFile.size());

      #  if FEATURE_EXTENDED_CUSTOM_SETTINGS

      // extcfg<tasknr>.dat files
      for (uint8_t n = 0; n < TASKS_MAX; ++n) {
        tarStream->addFileIfExists(SettingsType::getSettingsFileName(SettingsType::Enum::CustomTaskSettings_Type, n));
      }
      #  endif // if FEATURE_EXTENDED_CUSTOM_SETTINGS

      // other config files
      if (!noCreds) {
        tarStream->addFileIfExists(getFileName(FileType::NOTIFICATION_DAT));
        tarStream->addFileIfExists(getFileName(FileType::PROVISIONING_DAT));
        tarStream->addFileIfExists(getFileName(FileType::SECURITY_DAT));
#  if FEATURE_STORE_CREDENTIALS_SEPARATE_FILE

        // TODO TD-er: Must add separate flag for this
        //        tarStream->addFileIfExists(getFileName(FileType::DEV_SECURITY_DAT));
#  endif // if FEATURE_STORE_CREDENTIALS_SEPARATE_FILE
      }

      // rules<n>.txt files
      for (unsigned int rf = 0; rf < RULESETS_MAX; ++rf) {
        tarStream->addFileIfExists(getRulesFileName(rf));
      }
    }
  }

  if (nullptr != tarStream) {
    if (noCreds) {
      blankControllerKeys(*tarStream);
    }
    #  ifndef BUILD_NO_DEBUG
    addLog(LOG_LEVEL_INFO, strformat(F("Download: %d file(s) added to .tar. Size: %d bytes, filebytes: %d"),
                                     tarStream->getFileCount(), tarStream->size(), tarStream->getFilesSizes()));
    #  endif // ifndef BUILD_NO_DEBUG

    // We should at least have config.dat, so ignore that, unless the credentials have to be left out of it
    useTarFile = noCreds || (tarStream->getFileCount() > 1);
  }

  if (useTarFile) {
    str += F(".tar");
  } else

  # endif // if FEATURE_TARSTREAM_SUPPORT
  {
    str += F(".dat"); // This is in the 'else' part of the 'if' above!
  }

  sendHeader(F("Content-Disposition"), str);

  # if FEATURE_TARSTREAM_SUPPORT

  if (useTarFile) {
    web_server.streamFile(*tarStream, F("application/octet-stream"));
  } else {
    web_server.streamFile(dataFile, F("application/octet-stream"));
  }

  if (nullptr != tarStream) {
    delete tarStream;
  }

  # else // if FEATURE_TARSTREAM_SUPPORT
  web_server.streamFile(dataFile, F("application/octet-stream"));
  # endif // if FEATURE_TARSTREAM_SUPPORT
  dataFile.close();
}

void handle_download() { handle_config_download(false, false); }

# if FEATURE_TARSTREAM_SUPPORT

void handle_full_backup()            { handle_config_download(true, false); }

void handle_full_backup_no_usr_pwd() { handle_config_download(true, true); }

# endif // if FEATURE_TARSTREAM_SUPPORT


#endif // ifdef WEBSERVER_DOWNLOAD
