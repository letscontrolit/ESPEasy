#ifndef PLUGINSTRUCTS_P071_DATA_STRUCT_H
#define PLUGINSTRUCTS_P071_DATA_STRUCT_H

#include "../../_Plugin_Helper.h"
#ifdef USES_P071

# include <ESPeasySerial.h>

# define P071_MESSAGE_LENGTH  79   // Number of characters to receive
# define P071_READ_TIMEOUT    2500 // msec, a complete message takes ca. 660 msec at 1200 baud

struct P071_data_struct : public PluginTaskData_base {
public:

  P071_data_struct() = default;
  virtual ~P071_data_struct();

  // Send the request to the meter, the reply is received in loop()
  bool startRead(ESPEasySerialPort port,
                 int8_t            rxPin,
                 int8_t            txPin);

  // Process the received data, to be called from PLUGIN_FIFTY_PER_SECOND
  // @retval true once, when reading is finished, either successful or failed.
  bool loop();

  bool isReading() const {
    return _serial != nullptr;
  }

  // Reading is finished, but not yet handled by PLUGIN_READ
  bool isFinished() const {
    return _finished;
  }

  // Get the values of the last read, and be ready for the next read
  // @retval false when there are no new values, energy and volume are not changed then.
  bool getValues(float& energy,
                 float& volume);

  uint32_t getReadStart() const {
    return _readStart;
  }

private:

  void        endRead();
  void        parseMessage();
  static bool parityError(uint8_t input);

  ESPeasySerial *_serial       = nullptr;
  uint32_t       _readStart    = 0; // Start of the request
  uint32_t       _receiveStart = 0; // Start of waiting for the reply
  float          _energy       = 0.0f;
  float          _volume       = 0.0f;
  uint8_t        _length       = 0;
  bool           _parityError  = false;
  bool           _finished     = false;
  bool           _newValues    = false;
  char           _message[P071_MESSAGE_LENGTH + 1]{};
};

#endif // ifdef USES_P071
#endif // ifndef PLUGINSTRUCTS_P071_DATA_STRUCT_H
