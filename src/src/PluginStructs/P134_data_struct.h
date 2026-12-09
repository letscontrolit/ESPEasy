#ifndef PLUGINSTRUCTS_P134_DATA_STRUCT_H
#define PLUGINSTRUCTS_P134_DATA_STRUCT_H

#include "../../_Plugin_Helper.h"
#ifdef USES_P134

# define P134_MIN_DISTANCE                   30
# define P134_MAX_DISTANCE                   4500
# define P134_SERIAL_BAUD_RATE               9600
# define P134_SERIAL_HEAD_DATA               0xFF
# define P134_MAX_FRAME_AGE                  1000 // A frame older than this is not used, in msec
# define P134_DISTANCE_DATA_SIZE             4

enum class A02YYUW_status_e : int8_t {
  STATUS_OK              = 0,
  STATUS_ERROR_CHECK_SUM = -1,
  STATUS_ERROR_MAX_LIMIT = -2,
  STATUS_ERROR_MIN_LIMIT = -3,
  STATUS_ERROR_SERIAL    = -4
};

# include <ESPeasySerial.h>

// # define PLUGIN_134_DEBUG true // Set to true to enable extra log output (info)

# ifndef LIMIT_BUILD_SIZE
const __FlashStringHelper* toString(A02YYUW_status_e status);
# endif // ifndef LIMIT_BUILD_SIZE


struct P134_data_struct : public PluginTaskData_base {
public:

  P134_data_struct(uint8_t config_port,
                   int8_t  config_pin1,
                   int8_t  config_pin2);

  P134_data_struct() = delete;
  virtual ~P134_data_struct();

  // Parse the bytes received so far, without waiting. Call often (PLUGIN_TEN_PER_SECOND),
  // so the receive buffer never fills up. Returns true when a complete frame was received.
  bool loop();

  bool plugin_read(struct EventStruct *event);
  bool isInitialized() const {
    return P134_Serial != nullptr;
  }

private:

  // Add one received byte to the frame. Returns true when it completes a valid frame.
  bool processByte(uint8_t c);

  ESPeasySerial *P134_Serial = nullptr;

  uint8_t          _data[P134_DISTANCE_DATA_SIZE] = { 0 };
  uint8_t          _pos                           = 0;
  uint16_t         _distance                      = 0;
  A02YYUW_status_e _status                        = A02YYUW_status_e::STATUS_ERROR_SERIAL;
  uint32_t         _lastFrameTime                 = 0;
  bool             _frameReceived                 = false;

  const uint8_t _config_port;
  const int8_t  _config_pin1;
  const int8_t  _config_pin2;
};

#endif // ifdef USES_P134
#endif // ifndef PLUGINSTRUCTS_P134_DATA_STRUCT_H
