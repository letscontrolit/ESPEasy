#ifndef PLUGINSTRUCTS_P054_DATA_STRUCT_H
#define PLUGINSTRUCTS_P054_DATA_STRUCT_H

#include "../../_Plugin_Helper.h"
#ifdef USES_P054

# include <ESPeasySerial.h>

# define P054_CHANNELS          PCONFIG(0)

# define P054_DEFAULT_CHANNELS  32
# define P054_MAX_CHANNELS      512

struct P054_data_struct : public PluginTaskData_base {
public:

  P054_data_struct(ESPEasySerialPort port,
                   int               rxPin,
                   int               txPin,
                   int               channels);

  P054_data_struct() = delete;
  virtual ~P054_data_struct();

  bool isInitialized() const {
    return nullptr != _buffer && nullptr != _serial;
  }

  bool plugin_write(const String& string);
  void sendData(int sendPin);

private:

  void beginSerial();

  ESPeasySerial *_serial = nullptr;
  uint8_t       *_buffer = nullptr;
  int            _size   = 0;
};

#endif // ifdef USES_P054
#endif // ifndef PLUGINSTRUCTS_P054_DATA_STRUCT_H
