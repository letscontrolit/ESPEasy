#ifndef PLUGINSTRUCTS_P192_DATA_STRUCT_H
#define PLUGINSTRUCTS_P192_DATA_STRUCT_H

#include "../../_Plugin_Helper.h"

#ifdef USES_P192

# include "../Helpers/_Plugin_Helper_GPIO.h"
# include "../PluginStructs/P009_data_struct.h" // Uses the same (P009_*) settings as P009

struct P192_data_struct : public PluginTaskData_base {
  P192_data_struct() = delete;

  P192_data_struct(struct EventStruct *event);

  void tenPerSecond(struct EventStruct *event);

private:

  GPIO_plugin_helper_data_t _data;
};

#endif // ifdef USES_P192
#endif // ifndef PLUGINSTRUCTS_P192_DATA_STRUCT_H
