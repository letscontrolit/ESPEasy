#ifndef COMMANDS_INTERNALCOMMANDS_H
#define COMMANDS_INTERNALCOMMANDS_H

#include "../../ESPEasy_common.h"

#include "../Commands/Common.h"
#include "../Commands/InternalCommands_decoder.h"
#include "../DataStructs/ESPEasy_EventStruct.h"
#include "../Globals/Plugins.h"



class InternalCommands {
public:

  InternalCommands(const char         *cmd,
                   struct EventStruct *event,
                   const char         *line);

private:

  // Typedef for function pointer to be called for handling an internal command.
  typedef String (*command_function)(struct EventStruct *,
                                     const char *);
  typedef const __FlashStringHelper * (*command_function_fs)(struct EventStruct *,
                                                             const char *);

  typedef String (*command_function_data)(command_case_data& data);
  typedef const __FlashStringHelper * (*command_function_data_fs)(command_case_data& data);


  bool        do_command_case(command_function_fs pFunc,
                                  int                 nrArguments);

  bool        do_command_case(command_function pFunc,
                                  int              nrArguments);

  bool        do_command_case(command_function_data_fs pFunc,
                                  int                 nrArguments);

  bool        do_command_case(command_function_data pFunc,
                                  int              nrArguments);

public:

  /*********************************************************************************************\
  * Wrapper to call all commands
  \*********************************************************************************************/
  bool                     executeInternalCommand();

  const command_case_data& getData() const {
    return _data;
  }

private:

  command_case_data _data;
};

#endif // COMMANDS_INTERNALCOMMANDS_H
