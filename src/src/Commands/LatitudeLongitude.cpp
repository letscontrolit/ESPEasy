#include "../Commands/Common.h"
#include "../Commands/LatitudeLongitude.h"
#include "../Globals/Settings.h"

String Command_Latitude(command_case_data& data) {
  return Command_GetORSetFloatMinMax(data, F("Latitude:"), &Settings.Latitude, 1, -90.0001f, 90.0001f);
}

String Command_Longitude(command_case_data& data) {
  return Command_GetORSetFloatMinMax(data, F("Longitude:"), &Settings.Longitude, 1, -180.0001f, 180.0001f);
}
