#ifndef DATASTRUCTS_NOTIFICATIONSETTINGSSTRUCT_H
#define DATASTRUCTS_NOTIFICATIONSETTINGSSTRUCT_H

#include "../../ESPEasy_common.h"

#if FEATURE_NOTIFIER

#include <memory> // For std::unique_ptr

# define NPLUGIN_001_DEF_TM     8000  // Email Server Default Response Time, in mS.
# define NPLUGIN_001_MIN_TM     5000
# define NPLUGIN_001_MAX_TM     20000

/*********************************************************************************************\
 * NotificationSettingsStruct
\*********************************************************************************************/
struct NotificationSettingsStruct
{
# if FEATURE_EMAIL_TLS
  // Will be stored
  enum class EncryptionType {
    Auto = 0,
    NoEncryption = 1,
//    SSL = 2,
//    TLS = 3,

    MAX_ENCRYPTION_TYPE // Keep as last
  };

  static const __FlashStringHelper* toString(EncryptionType encType);
#endif



  NotificationSettingsStruct();

  void validate();

  char          Server[65];
  uint8_t       EncryptionSelector;
  uint8_t       unused1[2];
  unsigned int  Port;
  char          Domain[65];
  char          Sender[65];
  char          Receiver[65];
  char          Subject[129];
  char          Body[513];
  int8_t        Pin1;
  int8_t        Pin2;
  char          User[49];
  char          Pass[33];
  uint8_t       unused2[3];
  unsigned int  Timeout_ms;
  //its safe to extend this struct, up to 4096 bytes, default values in config are 0
};

DEF_UP(NotificationSettingsStruct);

#if defined(USE_SECOND_HEAP) || defined(ESP32)
#define MakeNotificationSettings(T) void * calloc_ptr = special_calloc(1,sizeof(NotificationSettingsStruct)); UP_NotificationSettingsStruct T(calloc_ptr ? new (calloc_ptr)  NotificationSettingsStruct() : nullptr);
#else
#define MakeNotificationSettings(T) UP_NotificationSettingsStruct T(new (std::nothrow)  NotificationSettingsStruct());
#endif

// Check to see if MakeNotificationSettings was successful
#define AllocatedNotificationSettings() (NotificationSettings.get() != nullptr)


// Need to make sure every byte between the members is also zero
// Otherwise the checksum will fail and settings will be saved too often.
// The memset above is just for this.


#endif
#endif // DATASTRUCTS_NOTIFICATIONSETTINGSSTRUCT_H