.. _Rules:

.. |br| raw:: html

    <br>

#####
Rules
#####

Introduction
============

Along with ESP Easy R108, a new feature was enabled, named Rules.
Rules can be used to create very simple flows to control devices on your ESP.

.. note::
   To assist writing rules, one may prefer to use an editor like Notepad++ which supports user defined languages to colorize the text.
   See the ``Misc/Notepad++`` folder for a Notepad++ language definition which can be used to colorize rules. |br|
   Another option is the `ESPeasy Code Editor <https://raw.githack.com/chromoxdor/EasyColorCode/main/colorcode.html>`_ , an online editor with rules highlighting and hinting. |br|
   Additionally, in many builds, EasyColorCode has been integrated, making the syntax highlighting and auto-completion available, directly in the Rules editor of the ESPEasy UI.

Enable Rules
------------

To enable rules, :menuselection:`Tools --> Advanced` and check the Rules checkbox.

After clicking Submit, you will find the Rules tab added. Here you can start experimenting with Rules:

.. image:: Advanced_RulesOptions.png
  :alt: Rules options

* **Rules**: Enable the use of rules. If disabled, also (most) events will no longer be generated, as they won't be processed, though data will still be sent to Controllers.
* **Enable Rules Cache**: For faster processing of rules they can be (partially) cached in memory. If memory is really low this option can be disabled.
* **Tolerant last parameter**: A few commands can use, for backward compatibility, a more tolerant handling of the last parameter, as suggested in the note. This feature should be enabled if it is needed.

.. code:: none

  on System#Boot do
    GPIO,12,0
    LoopTimerSet,1,10
  endon

  on Rules#Timer=1 do
    if [E1SW1#State]=1
      GPIO,12,0
    else
      GPIO,12,1
    endif
  endon


The example above shows an experiment with a LED, connected via a resistor of
1k to GPIO12 and to ground.

A virtual switch needs to be created in the "Devices" section to allow the
reading the state of the LED (on or off). The Device needs to be "Switch Input"
with the following settings:

* Device Name - E1SW1
* Enabled - Ticked
* Internal Pull-Up - Ticked
* 1st GPIO - GPIO-12(D6)
* Switch Type - Switch
* Switch Button Type - Normal Switch

After rebooting the ESP, the LED will start blinking 10 seconds on then 10 seconds off.

Enjoy.

Device name special considerations
----------------------------------

To make events work as expected during rules processing, these characters can't be used in any device name:

* Operators: ``-``, ``+``, ``/``, ``*``, ``^`` and ``%``
* Unary operator: ``!``
* Equals sign: ``=``
* Delimiters: ``,``, ``[``, ``]``, ``{``, ``}``, ``(``, ``)`` and ``<space>``
* Devicename - Value separator: ``#``

An errormessage will be shown if any of these characters is used.

Special Notations
-----------------

* ``[...#...]`` Referring to task variable
* ``%...%`` Referring to system variable or standard conversions.
* ``{...:...}`` Referring to String conversions
* Quotes (single, double or back quotes) Marking begin and end of a command parameter

.. note::
 Formulas used in tasks (thus not using the rules) may refer to ``%value%`` for the new current value and ``%pvalue%`` for the previous value before ``PLUGIN_READ`` was called.
 These notations cannot be used in the rules.
 If a previous value in rules is needed, one has to use variables for it.


Dot Notation
^^^^^^^^^^^^

The dot (``.``) can be used to refer to something "belonging" to something else.
For example calling a command on a specific task (``pulsecounter.resetpulsecounter``) to reset the pulse counter on a specific Pulse Counter task.

(Added: 2022/07/11)
For task values with "Stats" enabled, one can also access statistical properties of the data or call commands on this statistical data.

For example using just like normal task value data:

* ``[bme#temp.avg]`` Compute the average over the last N samples in the historic buffer (typically: 64 samples on ESP32, 16 on ESP8266)

See :ref:`Task Value Statistics:  <Task Value Statistics>` for more examples.



Syntax
------

The syntax of a rule can be single line:

.. code-block:: none

   on <trigger> do <action> endon

or multi-line (need to be closed with an "endon"):

.. code-block:: none

   on <trigger> do
    <action>
    <action>
    <action>
   endon

IF/ELSE - IF/ELSEIF/ELSE
------------------------

Also simple if ... else ... statements are possible:

.. code-block:: none

   on <trigger> do
    if <test>
      <action>
      <action>
    else
     <action>
    endif
   endon

If the "else" part is not needed it can be removed:

.. code-block:: none

   on <trigger> do
    if <test>
      <action>
      <action>
    endif
   endon

Also more complex if ... elseif ... else statements are possible (multiple elseif's can be used)

.. code-block:: none

   on <trigger> do
    if <test1>
      <action>
      <action>
    elseif <test2>
      <action>
      <action>
    else
     <action>
    endif
   endon

Again, if the "else" part is not needed it can be removed:

.. code-block:: none

   on <trigger> do
    if <test1>
      <action>
      <action>
    elseif <test2>
      <action>
      <action>
    elseif <test3>
      <action>
      <action>
    endif
   endon

AND/OR
------

Only simple if/else was possible in older versions, there was this workaround
for the limitation of not being able to nest. An "event" can be called from a
"trigger". This possibility of nesting events is also limited , due to its
consumption of stack space (IRAM). Depending on plug-ins in use this might
lead to unpredictable, unreliable behavior, advice is not to exceed 3 levels
of nesting.

To avoid nesting of events, ``AsyncEvent`` can be used, using the same syntax as ``Event``, that will add the event to the end of the current event queue, for processing after other events are completed.

.. code-block:: none

   on <trigger> do
    if <test1>
      event,<EventName1>
    endif
   endon
   
   on <EventName1> do
    if <test2>
      <action>
    endif
   endon

As of mega-201803.. we have the possibility to use AND/OR:

.. code-block:: none

   on test do
     if [test#a]=0 or [test#b]=0 or [test#c]=0
      event,ok
     else
      event,not_ok
     endif
   endon
   
   on test2 do
     if [test#a]=1 and [test#b]=1 and [test#c]=1
      event,ok
     else
      event,not_ok
     endif
   endon
   
   on test3 do
     if [test#a]=1 and [test#b]=1 or [test#c]=0 // (NB: This should have a pair of round braces in the condition...)
      event,ok
     else
      event,not_ok
     endif
   endon
   
   on test4 do
     if [test#a]=0
      event,ok
     else
      event,not_ok
     endif
   endon

Up to two AND/OR can be used per if statement, that means that you can test
three float values and if the statement is true/false corresponding action will take place.

String comparisons
------------------

Added: 2025-05-25

Support for string variables also supports the use of string comparisons with the ``if`` statement. String comparisons are **case-sensitive**, so if non-case-sensitive comparisons are needed, using ``[str#<var>#V#l]`` will output the content in lower-case (without changing the stored content).

.. code-block:: none

  on zigbee2mqtt/eria_dimswitch_1#action do
    LetStr,onoff,[zigbee2mqtt/eria_dimswitch_1#action]
    if [str#onoff#V#l]=on
      gpio,12,1 // on
    else
      gpio,12,0 // off
    endif
  endon

(Example adapted from :ref:`P037_page`)

Trigger
-------

.. code-block:: none

  <trigger>

The trigger can be an device value being changed:

.. code-block:: none

  DeviceName#ValueName

Operator (inequality function)
------------------------------

Or an inequality function:

.. code-block:: none

 DeviceName#ValueName<inequality function><value>

Where the "inequality function" is a simple check:

.. code-block:: none

  equal (=) to
  less (<) than
  greater (>) than
  less or equal (<=) to
  greater or equal (>=) to
  not equal (!= or <>) to

   DeviceName#ValueName<<value>
   DeviceName#ValueName=<value>
   DeviceName#ValueName><value>
   DeviceName#ValueName>=<value>
   DeviceName#ValueName<=<value>
   DeviceName#ValueName!=<value>
   DeviceName#ValueName<><value>

(System) events
---------------

Some special cases are these system triggers which is triggered upon
boot/reboot/time/sleep etc. of the unit:

.. include:: ../Plugin/P000_events.repl


Matching events
---------------

In rules, one can act on any event generated by ESPEasy.

Typical notation of such a rules block is:

.. code-block:: none

 on ... do
   // Code in the event handling rules block
 endon

An event always has an event name, with optional event values.
The event name and values are separated by an ``=`` sign and the event values themselves are separated by a comma (``,``).

Example events:

* ``System#Boot`` Generated at boot, does not have any eventvalues
* ``Rules#Timer=1`` Generated when a rules timer expires. Only one event value indicating which timer expired.
* ``Clock#Time=Sun,16:29`` Clock event generated every minute.
* ``bme#Temperature=21.12`` Event from the task called ``bme`` signalling its value ``Temperature`` was updated. Event value shows the new measured value.
* ``bme#All=21.12,49.23,1010.34`` Event from the task called ``bme``, which is configured to send all values in a single event. The event values show the new measured values in the order of the parameters of that task.

In the rules, such events can be handled by matching these events.

.. note:: When trying to match different versions of the same event, special care must be taken to make sure the correct event block is matched.
          For example ``on bme* do`` may be matched on the event ``bme#All=...`` even when a block for ``on bme#All do`` exists.

Matching events using wildcard
------------------------------

Added: 2022/04/17

ESPEasy does generate events which may be very similar, like when monitoring GPIO pins.

.. code-block:: none
  
 EVENT: PCF#1=0
 EVENT: PCF#2=0
 ...

To match such events in a single rules block, use: ``on PCF* do``

See ``%eventname%`` for how to know which pin is then used.


Test
----

.. code-block:: none

  <test>

As described in the trigger section the test is a check done by checking
if the DeviceName#ValueName is meeting a criteria:

.. code-block:: none

  [DeviceName#ValueName]<inequality function><value>

Where the value must be a float value with a dot as decimal sign. The
DeviceName#ValueName is closed by (square) brackets "[" and "]".

Action
------

.. code-block:: none

 <action>

The action can be any system command found in the [ADD_LINK].
Also plugin specific command are available as long as the plugin is in use.
In the case mentioned earlier we use a action to trigger multiple logics
tests (the "event" command).

Comment
-------

If you want you can add comments to any row in your rules code. Just
remember to add them after the code and always begin with "//":

.. code-block:: none

 on <trigger> do //If this happens then do that...
  if <test>
    <action>
    <action>
  else
   <action>
  endif //this is another comment
 endon

Referring values
----------------

Rules and some plugins can use references to other (dynamic) values within ESPeasy.

The syntax for referring other values is: ``[...#...]``
Sometimes it can be useful to have some extra options, each separated using a '#' like this: ``[...#...#...]``

Reference to a value of a specific task: ``[TaskName#ValueName]``

Referring a value using some pre-defined format: ``[TaskName#ValueName#transformation#justification]``


For example, there is a task named "bme280" which has a value named "temperature".

Its value can be referenced like this: ``[bme280#temperature]``.
This can be used in some plugins like the "OLED Framed" plugin to populate some lines on the display.
It can also be used in rules. Every occurrence of this text will then be replaced by its value.

When having a rule to handle the value of a task, like this:

.. code-block:: none

  on bme#temperature do
    // do something
  endon

it is strongly advised to use ``%eventvalue1%`` instead of ``[bme#temperature]``, as the exact value at *the moment that the event was generated* is used, instead of the, possibly already changed value in the task (that *will* be handled in a next generated event).

Similarly, when enabling the **Single event with all values:** option, there are all values available for the task provided to the event as ``%eventvalue1%`` to ``%eventvalue4%`` (actual number of values depending on the Values available at the plugin).

.. code-block:: none

  on bme#all do
    // Use %eventvalue1% .. %eventvalue3% for Temperature, Humidity and Pressure
  endon

N.B. these references to task values only yield a value when the task is enabled and its value is valid.

TaskValue Attributes
--------------------

Added: 2025/06/12

When included in the build, a few attributes per TaskValue can be retrieved. The syntax uses the familiar dot-notation, as shown above: ``[<taskname>#<valuename>.<attribute>]``.

The available attributes are:

* ``decimals``: The number of decimals set.

* ``hasFormula``: If a formula is set, will result in a ``1``, or a ``0`` when the Formula field is empty.

* ``statsEnabled``: If the Stats checkbox is checked returns ``1`` and ``0`` when not checked. Only available if the Plugin Statistics feature is available in the build.

* ``uom``: The Unit of Measure that's configured. Only available when Unit of Measure feature is included in the build.

These values are available independent of the Enabled state of the task.

|

Event name (%eventname% or %eventpar%)
--------------------------------------

Added: 2022/04/17

``%eventname%`` Substitutes the event name (everything before the '=' sign, 
or the complete event if there is no '=' in the event)

This can be useful for shortening the rules by matching events using a wildcard and then by using ``substring`` one may deduct the event origin.

For example, trying to match events triggered by monitoring a number of pins on a GPIO extender.

Typical events generated by the GPIO extenders look like this:

.. code-block:: none
  
 EVENT: PCF#1=0
 EVENT: PCF#2=0
 ...

Using ``%eventname%`` :

.. code-block:: none

 on PCF* do
   logentry,"PCF pin: {substring:4:6:%eventname%} State: %eventvalue1%"
 endon

``%eventpar%`` is the part of ``%eventname%`` after the first ``#`` character.

This allows to simplify the rules block described above:

Using ``%eventpar%`` :

.. code-block:: none

 on PCF* do
   logentry,"PCF pin: %eventpar% State: %eventvalue1%"
 endon



Event value (%eventvalue%)
--------------------------

Rules engine specific:

``%eventvalueN%`` - substitutes the N-th event value (everything that comes after
the '=' sign).

.. note:: 

  Whenever an event is generated that includes values, these are kept with the event until it is executed. This ensures that when the event is processed, the values *at the moment the event happened* are passed for processing.

  To avoid using 'unexpected' values, especially on for sensors with fast-changing values, it is **strongly advised** to use the ``%eventvalueN%`` variables over the ``[<taskname>#<value>]`` notation that will retrieve the *current* value from the task. A next event will handle the later, updated, values.

For historic reasons, ``%eventvalue%`` without a number, can also be used to access the first event value.
Thus it will be the same when using ``%eventvalue1%``.

There is one exception; When the event starts with an ``!``,  ``%eventvalue%`` does refer to the literal event, an with ``%eventname%`` and ``%eventpar%`` the part left and right of the ``#`` character can be used (processing ``%eventname%`` and ``%eventpar%`` was added 2025-03-30).
This was introduced for the Serial Server plugin (P020) which sends events like ``!Serial#`` followed by the received string.


Changed/Added: 2022/04/20:

* Removed the limit of upto 4 event values and using wildcard one may even use string eventvalues.
* ``%eventvalue0%`` - will be substituted with all event values.
* ``%eventvalueX%`` - will be substituted by ``0`` if there is no X-th event value.
* ``%eventvalueX|Y%`` X = event value nr > 0, Y = default value when eventvalue does not exist. N.B. default value can be a string, thus ``%eventvalue3|[int#3]%`` should be possible as long as the default value not contains neither ``|`` nor ``%``.
* Empty event values are now also possible. e.g. this event call with 6 event values: ``event,MyEvent=1,,3,4,,6``
* Event values can now also be strings, just make sure to use the wildcard when matching the event name in the rules.
* Add option to restrict which commands can be executed using the ``restrict`` command prefix, to safely execute commands handed via eventvalues.

Using Event Values as command
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

Added: 2022/04/20

With the possibility to use strings as event values, one can also use it to send complete commands via events.

To execute an event value as a command, it is best to also set an empty string as default value, for when the event is called without event values.
If no empty default value is given, it will be replaced by ``0`` , which is not a valid command in ESPEasy.

e.g. This event: ``event,eventvalues='logentry,test'``

.. code-block:: none

 on eventvalues* do
   %eventvalue1|%
 endon

Log output:

.. code-block:: none

 11233271 : Info   : EVENT: eventvalues='logentry,test'
 11233280 : Error  : Rules : Prefix command with 'restrict': restrict,logentry,test
 11233283 : Info   : ACT  : (restricted) restrict,logentry,test
 11233285 : Info   : test

As can be seen, the rules parser will try to prefix lines starting with ``eventvalue`` 
with the ``restrict`` attribute, and log an error to warn the user about this.

This ``restrict`` attribute will not allow all commands to be executed.
By default, there are no restrictions on which commands can be executed via rules.
However, when handling events, the intentions of the sender may not always be honest.

For example, ``event,myevent=%eventvalue100|factoryreset%`` might be considered tricky.

As there is very likely no 100-th eventvalue, so this example will evaluate to ``factoryreset`` and that's not a command you want to execute.

.. note::

  Be careful when using event values as a command. Always use the ``restrict`` attribute.
  

Examples
^^^^^^^^

Matching event named ``eventvalues`` to use more than 4 eventvalues:

.. code-block:: none

 on eventvalues* do
  logentry,"test eventvalues: 0:%eventvalue% 1:%eventvalue1% 2:%eventvalue2% 3:%eventvalue3% 4:%eventvalue4% 5:%eventvalue5% 6:%eventvalue6%"
  logentry,"All eventvalues: %eventvalue0%"
 endon

Log output of a test event:

.. code-block:: none

 572832 : Info   : EVENT: eventvalues=1,2,3,4,5,6
 572840 : Info   : ACT  : logentry,"test eventvalues: 0:1 1:1 2:2 3:3 4:4 5:5 6:6"
 572843 : Info   : test eventvalues: 0:1 1:1 2:2 3:3 4:4 5:5 6:6
 572845 : Info   : ACT  : logentry,"All eventvalues: 1,2,3,4,5,6"
 572847 : Info   : All eventvalues: 1,2,3,4,5,6

.. note::
  This can use strings as well as numericals.  To match events with string values, one must include the wildcard (``*``) as it will otherwise not be matched since there is a check for numerical values.


Using default value for non-existing event values:

.. code-block:: none

 on eventvalues* do
   logentry,"Not existing eventvalue: %eventvalue10|NaN%"
 endon

Log output for ``event,eventvalues=1,2, ,4,5,6`` :

.. code-block:: none

 1086458 : Info   : EVENT: eventvalues=1,2, ,4,5,6
 1086484 : Info   : ACT  : logentry,"Not existing eventvalue: NaN"
 1086485 : Info   : Not existing eventvalue: NaN


Sample rules section:

.. code-block:: none

 on remoteTimerControl do
   timerSet,1,%eventvalue1%
 endon

Now send this command to the ESP:

.. code-block:: none

 http://<espeasyip>/control?cmd=event,remoteTimerControl=5

and it will set rules timer no 1 to 5 seconds. Using this technique you can
parse a value from an event to the rule engine.

It is possible to use multiple event values. Some system events generate multiple event values.

For example, the ``Rules#Timer`` event has 2 event values (since build 2020/08/12):

* ``%eventvalue1%`` has the timer number (1 ... max timer ID)
* ``%eventvalue2%`` has the loop count for loop timers (since build 2020/08/12)

.. note::
 'timerSet' is a rule command and cannot be run directly from a remote command.

If you want to check the transferred value within rules on the receiving ESP
(condition in if-statement), you will need to write the transferred value into
a Dummy device using the TaskValueSet command. It is then possible to check
the value of the Dummy device as condition in if-statement within rules.

Multiple event values:

.. code-block:: none

 on ToggleGPIO do
   GPIO,%eventvalue1%,%eventvalue2%
 endon

You could then use the command "ToggleGPIO" with dynamic GPIO numbers and state.

.. code-block:: none

 http://<espeasyip>/control?cmd=event,ToggleGPIO=12,1

Task value events
-----------------

Tasks also send out events when a read was successful.

There is a number of triggers for a task to perform a read:

* Periodical read. A task calls its own read function every <interval> number of seconds. (Setting per task)
* ``TaskRun`` command. A task can be forced to take a reading via a command. This can be sent from rules, HTTP calls, etc.
* Some task reschedule their own read calls right after the sensor is done collecting data. (e.g. the BME280)

Event per task value
^^^^^^^^^^^^^^^^^^^^

By default, an event is created per read task value.
For example a task called "bme" (using BMx280 plugin) may output upto 3 values:

* Temperature
* Humidity
* Pressure

This would then generate upto 3 events:

* ``bme#Temperature=21.12``
* ``bme#Humidity=49.23``
* ``bme#Pressure=1010.34``

Single event with all values
^^^^^^^^^^^^^^^^^^^^^^^^^^^^

(Added: 2021-01-11)

Each task may be configured to combine all task values in a single event, by checking "Single event with all values".

This will create a single event with variable name "All" like this:

* ``bme#All=21.12,49.23,1010.34``

To access all event values in the rules:

.. code-block:: none

 on bme#All do
   LogEntry,"temp: %eventvalue1% hum: %eventvalue2% press: %eventvalue3%"
 endon

There is a number of reasons to combine all task values in a single event:

* Less events to process, as the rules have to be parsed for each event.
* All task values of the same read are present at the same time.

Especially the last reason, to have all values present when handling an event, is very useful.
When you need to take an action based on 2 values of the same sensor, you must make sure they both belong to the same sample.

A typical example is to compute the dew point, which is a relation between temperature and (relative) humidity.

.. code-block:: none

 on bme#All do
   LogEntry,"Dew point: %c_dew_th%(%eventvalue1%,%eventvalue2%)"
 endon




Internal variables
------------------

A really great feature to use is the internal variables. You set them like this:

.. code-block:: none

 Let,<n>,<value>

 Let,1,15

 Let,border,3

 Let,angle,0.436

Where n can be a positive integer (type ``uint32_t``), or a name (identifier), and the value a floating point value. To use the values in strings you can
either use the ``%v7%`` syntax or ``[var#7]``, or when using named variables: ``%v_border%`` or ``[var#border]``.

Added: 2025-03-31: Support for named variables.

.. note:: The number for ``n`` used to be limited to 1 ... 16, but this limit has been removed in builds made after 2021-01-09.

.. note:: Variables used to be limited to numbers, but named variables can now also be used in builds made after 2025-03-31.

When using named variables, these names should consist of only alphanumeric characters and underscores, a name using spaces, punctuation characters, braces, etc., will be rejected.

If you need to make sure the stored value is an integer value, use the ``[int#n]`` syntax. (i.e. ``[int#12]``)
The index ``n``, or named variable, is shared among ``[var#n]`` and ``[int#n]``, as well as when using the ``%vN%`` or ``%v_N%`` syntax, that will return the same value as when using the ``[var#N]`` notation.

When using a named variable with the short-hand notation, an underscore must be used after the ``%v`` lead-in, so ``%v_border%``, ``%v1%`` and ``%v_1%`` are valid, but ``%vborder%`` is **invalid**.

The short-hand notation (e.g. ``%v7%``) will be processed first.
Meaning this can be used to switch sets of variables by nesting like this: ``[int#%v7%]``.

On the "System Variables" page of the web interface all set values can be inspected including their values. Named variables will be listed in lowercase, and the variable names are not case-sensitive, just like task- and value-names.
If none is set, "No variables set" will be shown.

If a specific system variable was never set (using the ``Let``, ``Inc`` or ``Dec`` commands), its value will be considered to be ``0.0``.

.. note:: Internal variables are lost after a reboot. If you need to keep values that will survive a reboot or crash (without losing power), please use a dummy task for this.


Added: 2023-12-01

Short-hand notation can be nested like this: ``[int#%v%v7%%]`` or use simple calculations like this: ``[int#%v=7+%v100%%]``
This allows to simply switch a number of variable offsets in rules by only changing 1 variable.

String variables
----------------

Added: 2025-05-25: Support for String variables. (ESP32 builds only, because of memory restrictions on ESP8266 platform)

To store string/text data in internal variables, a new command ``LetStr,<varname>,<value>`` has been introduced. These variables are stored independent from the numeric values that are stored with the ``Let`` command.

For using the content of a string variable, ``[str#<var>]`` should be used. This form also supports formatting and justification options, described below.

If the value contains spaces or commas, the ``<value>`` must be wrapped in quotes to store all data. String concatenation can be achieved by assigning the value to the same variable, like ``LetStr,test,"[str#test] extra text containing spaces appended to variable 'test'"``. The space before ``extra`` is *also* included in the new content.

A string variable that was not set to any value is assumed to hold the pseudo-value of an empty string.

For determining the length of the current content of a string variable, ``[length#<varname>]`` can be used. Formatting and justification can be applied if desired.



Task-specific settings
----------------------

(Added 2022-12-17)

For retrieving some generic task-specific settings, below variables have been added. They can be formatted using the :ref:`Formatting referred values <Formatting values>` options.

``[<TaskName>#settings.enabled]`` to get the enabled/disabled state (1/0) for a specific task (by name only)

``[<TaskName>#settings.interval]`` to get the Interval setting for the named task. Possible range = 0..65535.

``[<TaskName>#settings.valuecount]`` to get the number of values, available in the named task. Range: 0..4. For tasks with a configurable number of values, like the SysInfo plugin, it will return the *currently* set number of values.

``[<TaskName>#settings.controllerN.enabled]`` to get the enabled/disabled state (1/0) for controller N (1..3) of the named task. The controller has to be enabled too, to return an enabled state!

``[<TaskName>#settings.controllerN.idx]`` to get the Idx value for controller N (1..3) of the named task, when supported by that Controller. The controller has to be enabled too, to return an idx!

These settings will be returned independent of the task being enabled or disabled, as that state can be retrieved separately.


Special task names
------------------

You must not use the task names ``Plugin``, ``var`` or ``int`` as these have special meaning.

``Plugin`` can be used in a so called ``PLUGIN_REQUEST``, for example: 

``[Plugin#GPIO#Pinstate#N]`` to get the pin state of a GPIO pin.

``[Plugin#MCP#Pinstate#N]`` to get the pin state of a MCP pin.

``[Plugin#SMCP#Pinstate#N]`` to get the pin state of a MCP23S17 (SPI) pin.

``[Plugin#PCF#Pinstate#N]`` to get the pin state of a PCF pin.

Since 2022-12-27: (Enabled for all builds with flash size > 1MB)

- For GPIO, MCP or PCF pins set to PWM or SERVO output, the last set duty-cycle is returned instead of the current pin state (as the state was of no use).

- For any plugin that registers the used pin(s), the last set pin state can be retrieved, either regular pin state or PWM state, by using this syntax: ``[Plugin#<pluginId>#Pinstate#N]``. Some plugins that use pin registration are 59 (:ref:`p059_page`), 22 (:ref:`p022_page`), 11 (:ref:`p011_page`) and 63 (:ref:`p063_page`)


For expanders you can use also the following:

``[Plugin#MCP#PinRange#x-y]`` to get the pin state of a range of MCP pins from x to y.

``[Plugin#SMCP#PinRange#x-y]`` to get the pin state of a range of MCP23S17 (SPI) pins from x to y.

``[Plugin#PCF#PinRange#x-y]`` to get the pin state of a range of PCF pins from x to y.

``Var`` and ``int`` are used for internal variables. 
The variables set with the ``Let`` command will be available in rules
as ``var#N`` or ``int#N`` where ``N`` is alphanumeric.
For example: ``Let,10,[var#9]`` or ``Let,bottom,[var#top]-25``

Variables also can be retrieved by using the short-hand notation ``%vN%`` for numeric variable names, or ``%v_varname%`` for alphanumeric and numeric variable names. The short-hand variables are processed before the ``[var#N]`` etc. variable references, to enable dynamic/indirect handling of variables, like lookup tables. These can be addressed like: ``[var#%v_index%]``.

N.B. ``int`` and ``var`` use the same variable, only ``int`` does round them to 0 decimals.

N.B.2  ``int`` is added in build 20190916.

``Clock``, ``Rules`` and ``System`` etc. are not recommended either since they are used in
event names.

Please observe that task names are case insensitive, meaning that VAR, var, and Var etc.
are all treated the same.


Parameter parsing
-----------------

A command used in rules can have several parameters.
A parameter is typically separated by a comma, but for convenience the separator can also 
be accompanied by a space or be a single space.

So these can be used to separate a parameter:

* comma
* comma space
* space comma
* space
* space space

This does impose some restrictions on the use of a comma or a space in a parameter.
Especially sending JSON to a MQTT controller can become next to impossible with these limitations.

In order to allow the comma or space in a parameter, you can wrap the parameter in quotes.

* Single quote (')
* Double quote (")
* Back quote (\`) (added to builds after 2019/11/10)

There are multiple quotes available for this, to be able to use "the other quote" in your parameter.
For example in JSON, you need the double quote for string like values or keys.

.. code-block:: none
 
 Publish domoticz/in,{"idx":26,"nvalue":0,"svalue":"[AQ#TVOC]"}

This can be fixed by wrapping the last parameter with single quotes like this:

.. code-block:: none
 
 Publish domoticz/in,'{"idx":26,"nvalue":0,"svalue":"[AQ#TVOC]"}'

Just make sure to use the same quote as start and end of your parameter and don't use that character in the parameter itself.
N.B. these extra quotes are removed from the parameter when used, as well as trailing or leading spaces.

The reason this behavior was changed from before 2019/11 was that the old implementation could lead to unpredictable results.


.. _Formatting values:

Formatting referred values
--------------------------

When referring another value, some basic formatting can be used.

Referring a value using some pre-defined format: ``[TaskName#ValueName#transformation#justification]``

Transformation
^^^^^^^^^^^^^^

* Transformations are case sensitive. (``M`` differs from ``m``, capital is more verbose).
* Transformations can not be used on "Plugin" calls, like ``[Plugin#GPIO#Pinstate#N]``, since these already use multiple occurences of ``#``.
* Most transformations work on "binary" values (logic values 0 or 1).
* A "binary" transformation can be "inverted" by adding a leading ``!``.
* A "binary" value is considered 0 when its string value is "0" or empty, otherwise it is an 1. (float values are rounded).
* A "binary" value can also be used to detect presence of a string, as it is 0 on an empty string or 1 otherwise.
* If the transformation contains ``R``, under certain circumstances, the value will be right-aligned.

Binary transformations:

* ``C``: 0 => "CLOSE" 1 => " OPEN"
* ``c``: 0 => "CLOSED" 1 => "  OPEN"
* ``H``: 0 => "COLD" 1 => " HOT"
* ``I``: 0 => "OUT" 1 => " IN"
* ``L``: 0 => " LEFT" 1 => "RIGHT"
* ``l``: 0 => "L" 1 => "R"
* ``M``: 0 => "AUTO" 1 => " MAN"
* ``m``: 0 => "A" 1 => "M"
* ``O``: 0 => "OFF" 1 => " ON"
* ``U``: 0 => "DOWN" 1 => "  UP"
* ``u``: 0 => "D" 1 => "U"
* ``V``: value => value without transformations.
* ``X``: 0 => "O" 1 => "X"
* ``Y``: 0 => " NO" 1 => "YES"
* ``y``: 0 => "N" 1 => "Y"
* ``Z``: 0 => "0" 1 => "1"

Floating point transformations:

* ``Dx.y``: Minimal 'x' digits zero filled & 'y' decimal fixed digits. E.g. ``[bme#T#D2.1]`` -> value 5.2 will be output as ``05.2``
* ``Dx``: Minimal 'x' digits zero filled in front of the decimal point, no decimal digits. Same as ``Dx.0``.
* ``D.y``: Same as ``D0.y``.
* ``d``: Same as ``D`` transformation but using spaces instead of zeroes.
* ``F``: Floor (round down).
* ``E``: cEiling (round up).

Other transformations:

* ``p``: Password display, replacing all value characters by asterisks ``*``. If the value is "0", nothing will be displayed.
* ``pc``: Password display with custom character ``c``. For example p- will display value "123" as "---". If the value is "0", nothing will be displayed.

Justification
^^^^^^^^^^^^^

To apply a justification, a transformation must also be used. If no transformation is needed, use the ``V`` (value) transformation.

* ``Pn``: Prefix Fill with n spaces.
* ``Sn``: Suffix Fill with n spaces.
* ``Ln``: Left part of the string, n characters.
* ``Rn``: Right part of the string, n characters.
* ``Ux.y``: Substring Ux.y where x=firstChar and y=number of characters.
* ``C``: Capitalize first character of each word (space/period separated).
* ``u``: Uppercase entire value.
* ``l``: Lowercase entire value.

NB. The numeric arguments for formatting and justification can also be provided via a short-hand variable, like ``[bme#temperature#d%v_dig%.1]`` where the number of digits is set in variable ``dig`` via ``let,dig,3``.


String Formatting and Interpreting
----------------------------------

(added 2020/02/24)

String operator commands described here can be recognized by their wrapping curly braces.

This helps recognize task values (``[taskname#varname]``) in these commands.


Substring
^^^^^^^^^

It is possible to process sub strings, for example when working with ``%eventvalue1%`` in rules.

Usage: ``{substring:<startpos>:<endpos>:<string>}``

The position arguments are the same as in Arduino ``String::substring`` , meaning the endpos is 1 position further than the last character you need.

Added: 2025-03-31

If ``<endpos>`` is not provided or invalid (the colon has to stay included!), the remainder of ``<string>`` beginning at ``<startpos>`` is returned (like Arduino behavior).

For example:

.. code-block:: none
 
 on DS_1#Temperature do
   logentry,{substring:0:1:%eventvalue1%}
   logentry,{substring:1:2:%eventvalue1%}
   logentry,{substring:2:3:%eventvalue1%}
 endon

The ``%eventvalue1%`` may contain the value "23.06"
The output in the log will then be:

.. code-block:: none

 1512372 : Info  : EVENT: DS_1#Temperature=23.06
 1512404 : Info  : ACT  : logentry,2
 1512405 : Info  : Command: logentry
 1512406 : Info  : 2
 1512409 : Info  : ACT  : logentry,3
 1512410 : Info  : Command: logentry
 1512410 : Info  : 3
 1512413 : Info  : ACT  : logentry,.
 1512414 : Info  : Command: logentry
 1512415 : Info  : .


For example (bit useless though, just for illustrative purposes):

.. code-block:: none

 on DS_1#Temperature do
   logentry,{substring:0:2:{strtol:16:{substring:0:2:%eventvalue1%}{substring:3:5:%eventvalue1%}}}
 endon

.. code-block:: none

 221313 : Info  : EVENT: DS_1#Temperature=22.13
 221346 : Info  : parse_string_commands cmd: substring:0:2:22.13 -> 22
 221347 : Info  : parse_string_commands cmd: substring:3:5:22.13 -> 13
 221348 : Info  : parse_string_commands cmd: strtol:16:2213 -> 8723
 221349 : Info  : parse_string_commands cmd: substring:0:2:8723 -> 87
 221350 : Info  : ACT  : logentry,87
 221351 : Info  : Command: logentry
 221353 : Info  : 87

Translate the current day to a localized (German) 3 character abbreviation: (using named variables)

.. code-block:: none

  Let,idx,(%sysweekday%-1)*3 // 3 characters per value
  Let,idx3,%v_idx%+3         // 3 characters to display
  [DSPLeft].7dtext,{substring:%v_idx%:%v_idx3%:SONMONDIEMITDONFRESAM}~%syshour_0%.%sysmin_0%

Or using 2-character Dutch abbreviations:

.. code-block:: none

  Let,idx,(%sysweekday%-1)*2 // 2 characters per value
  Let,idx2,%v_idx%+2         // 2 characters to display
  [DSPLeft].7dtext,{substring:%v_idx%:%v_idx2%:"ZOMADIWODOVRZA"}~%syshour_0%.%sysmin_0%

Translate the current month to a Polish 3 character abbreviation, format DD MMM YY :

.. code-block:: none

  Let,idx,(%sysmonth%-1)*3 // 3 characters per value
  Let,idx3,%v_idx%+3       // 3 characters to display
  [DSPLeft].7dtext,%sysday_0%~{substring:%v_idx%:%v_idx3%:STYLUTMARKWIMAJCZELIPSIEWRZPAZLISGRU}~%sysyears%

NB: Using all uppercase here as that shows most readable on a 7-segment display, for other purposes, CamelCase/lowercase can of course be used.

Lookup
^^^^^^

(Added: 2025/05/29, only available when String Variables feature is included in the build)

With ``lookup`` you can look up a substring value, based on an index and a length, from a longer string, somewhat similar to ``substring``.

Usage: ``{lookup:<index>:<length>:<string_with_lookup_values>}``

``<index>``: The positive 0-based index value. If the index indicates a value out of range, the entire calculation is returned unaltered.

``<length>``: The length of the value to retrieve. This implies that all values to lookup are required to have the same length. Shorter lookup values should be padded with spaces or another character to that length.

``<string_with_lookup_values>``: The combined string with all lookup values padded to have the same length, f.e. ``"Off.Fan HeatCool"``, where all lookup values are of length 4. The index to retrieve the word ``Off.`` is 0, ``Fan`` (including a space) is index 1, etc. This string should be wrapped in quotes if it contains space or colon ``:`` character(s).

UnEscape and Escape
^^^^^^^^^^^^^^^^^^^

(Added: 2026/08/01, only available when String Variables feature is included in the build)

With ``UnEscape`` any ``\`` escape characters added before ``%``, ``[``, ``]``, ``{``, ``}``, ``(``, ``)`` and/or ``:`` is removed so the intended string value is made available, f.e. when sending to an external destination.

Usage: ``{unescape:<string-to-unescape>}``

As P037, and possibly other plugins, can generate events that include escaped JSON content, this helps to pass that on to other destinations.

With ``Escape`` in a string containing ``%``, ``[``, ``]``, ``{``, ``}``, ``(``, ``)`` and/or ``:``, any of these characters is prefixed with a ``\``, so it isn't interpreted as possible rules variables or functions.

Usage: ``{escape:<string-to-escape>}``

For passing received JSON or similar data as an argument to an event function.

Example:

.. code-block:: none

  On testEscape Do
    LetStr,j1,'\{"method"\:"setDo0","params"\:true\}'
    LetStr,j2,`{unescape:[str#j1]}`
    LogEntry,'j1=[str#j1], unescape=[str#j2], escape={escape:[str#j2]}'
  Endon

Output:

.. code-block:: none

  00:04:25.248 : (86376) Info       | ACT  : LetStr,j1,'\{"method"\:"setDo0","params"\:true\}'
  00:04:25.257 : (86380) Info       | ACT  : LetStr,j2,`{"method":"setDo0","params":true}`
  00:04:25.267 : (86216) Info       | ACT  : LogEntry,'j1=\{"method"\:"setDo0","params"\:true\}, unescape={"method":"setDo0","params":true}, escape=\{"method"\:"setDo0","params"\:true\}'
  00:04:25.272 : >  LogEntry,'j1=\{"method"\:"setDo0","params"\:true\}, unescape={"method":"setDo0","params":true}, escape=\{"method"\:"setDo0","params"\:true\}'
  00:04:25.274 : (85772) Info       | j1=\{"method"\:"setDo0","params"\:true\}, unescape={"method":"setDo0","params":true}, escape=\{"method"\:"setDo0","params"\:true\}
  00:04:25.276 : >  j1=\{"method"\:"setDo0","params"\:true\}, unescape={"method":"setDo0","params":true}, escape=\{"method"\:"setDo0","params"\:true\}
  00:04:25.280 : >  OK


Parse
^^^^^

(Added: 2026/08/02, only available when String Variables feature is included in the build)

Helps to 'parse out' parts of a string, based on a provided separator, based on the internal ``parseString()`` function. All input for the string processing functions is un-escaped before processing.

Usage: ``{parse:<param>:[<separator>]:<string-to-parse>}``

``param``: the nth option in the ``string-to-parse`` provided. n = 1-based

``separator``: choose the desired separator for parsing out the desired value. Defaults to ``,`` (comma) when left empty.

Example:

.. code-block:: none

  On testParse Do
    LetStr,p1,"!RFLink#AcuriteV2;ID=feb1;TEMP=80d5;HUM=65;BAT=OK;^^" // an input like received from RFlink
    LetStr,RFDevice,{parse:2:#:{parse:1:;:[str#p1]}}  // Split on ';', 1st element, then split on '#' > AcuriteV2
    LetStr,RFID,{parse:2:=:{parse:2:;:[str#p1]}}      // Split on ';', 2nd element, then split on '=' > feb1
    LetStr,p2,{parse:2:=:{parse:3:;:'[str#p1]'}}      // Split on ';', 3rd element, then split on '=' > 80d5
    Let,temp,{and:0x[str#p2]:0x3ff}/10                // Calculate (nb. partially correct)
    LetStr,p3,{parse:2:=:{parse:4:;:'[str#p1]'}}      // Split on ';', 4th element, then split on '=' > 65
    Let,hum,[str#p3]
    LetStr,bat,{parse:2:=:{parse:5:;:'[str#p1]'}}     // Split on ';', 5th element, then split on '=' > OK
    LogEntry,'p2=[str#p2], p3=[str#p3]' // Check values
    LogEntry,'[str#RFDevice]-[str#RFID],{"temp":[var#temp],"hum":%v_hum%,"bat":"[str#bat]"}'
  Endon

Output:

.. code-block:: none

  00:09:21.204 : (89356) Info       | ACT  : LetStr,p1,"!RFLink#AcuriteV2;ID=feb1;TEMP=80d5;HUM=65;BAT=OK;^^"
  00:09:21.212 : (89392) Info       | ACT  : LetStr,RFDevice,{parse:2:#:!RFLink#AcuriteV2}
  00:09:21.221 : (89436) Info       | ACT  : LetStr,RFID,{parse:2:=:ID=feb1}
  00:09:21.229 : (89436) Info       | ACT  : LetStr,p2,{parse:2:=:TEMP=80d5}
  00:09:21.236 : (89444) Info       | ACT  : Let,temp,213/10
  00:09:21.244 : (89436) Info       | ACT  : LetStr,p3,{parse:2:=:HUM=65}
  00:09:21.251 : (89524) Info       | ACT  : Let,hum,65
  00:09:21.258 : (89436) Info       | ACT  : LetStr,bat,{parse:2:=:BAT=OK}
  00:09:21.265 : (89436) Info       | ACT  : LogEntry,'p2=80d5, p3=65'
  00:09:21.268 : >  LogEntry,'p2=80d5, p3=65'
  00:09:21.269 : (89324) Info       | p2=80d5, p3=65
  00:09:21.270 : >  p2=80d5, p3=65
  00:09:21.278 : (89308) Info       | ACT  : LogEntry,'AcuriteV2-feb1,{"temp":21.3,"hum":65,"bat":"OK"}'
  00:09:21.283 : >  LogEntry,'AcuriteV2-feb1,{"temp":21.3,"hum":65,"bat":"OK"}'
  00:09:21.284 : (89092) Info       | AcuriteV2-feb1,{"temp":21.3,"hum":65,"bat":"OK"}
  00:09:21.286 : >  AcuriteV2-feb1,{"temp":21.3,"hum":65,"bat":"OK"}
  00:09:21.288 : >  OK


Json
^^^^

(Added: 2026/08/02, only available when JSON Parse feature is included in the build)

Extract a value (numeric, text, bool) from a (valid) JSON object (string). All input for the string processing functions is un-escaped before processing.

Usage: ``{json:<attribute-to-retrieve>:[<asJson>]:<json-string>}``

``attribute-to-retrieve`` can use this format: ``level.attr[n].subattr``, multi-level supported, arrays[] are 0-based

``asJson``: Set to 1 (true) to return the value in JSON format (quoted strings, bool = true/false), default: 0 (false), some examples included below.

Returns 0/1 for a false/true ``bool`` value.

Returns a comma-separated list for array values without an index, see example. Returns ``unknown`` for unsupported value types, and a comma-separated name/value list for objects.

Example:

.. code-block:: none

  On testJson Do
    LetStr,j1,'\{"method"\:"setDo0","params"\:true,"values":\[1,2,3\],"args":\{"bla"\:"that","blip"\:false\},"array"\:\[\{"a":1,"b":2\},\{"a":10,"b":20\}\],"sub":\{"array":\[\{"c":1,"d":2\},\{"c":10,"d":20\}\]\}\}'
    LetStr,j2,'{json:params::`[str#j1]`}'
    LetStr,j3,'{json:values::[str#j1]}'
    LetStr,j4,'{json:values[1]::[str#j1]}'
    LogEntry,'json: {unescape:[str#j1]}'
    LogEntry,'attributes: params=[str#j2], values=[str#j3], values[1]=[str#j4], bla={json:args.bla::[str#j1]},{json:args.bla:1:[str#j1]}, blip={json:args.blip::[str#j1]},{json:args.blip:1:[str#j1]}, array[1].b={json:array[1].b::[str#j1]}, sub.array[0].c={json:sub.array[0].c::[str#j1]}'
    LogEntry,'array={json:array::[str#j1]}, sub={json:sub::[str#j1]}, (JSON)sub={json:sub:1:[str#j1]}'
  Endon

The input, as assigned to ``j1``, is like it can be received from MQTT Import plugin. You can also use an incoming JSON payload, ``escape`` that (see above), and parse it. As JSON contains at least some ``{``, ``}`` and ``:`` characters, escaping is *required*, as these string functions use ``:`` as the parameter separator, and ``}`` as the function terminator.

Formatted JSON as used in the above example: (values marked with ``//`` are retrieved in the example)

.. code-block:: json

  {
    "method": "setDo0",
    "params": true, //
    "values": [ //
      1,
      2, //
      3
    ],
    "args": {
      "bla": "that", //
      "blip": false //
    },
    "array": [ //
      {
        "a": 1,
        "b": 2
      },
      {
        "a": 10, //
        "b": 20
      }
    ],
    "sub": { //
      "array": [
        {
          "c": 1, //
          "d": 2
        },
        {
          "c": 10,
          "d": 20
        }
      ]
    }
  }


Output:

.. code-block:: none

  00:01:22.983 : (87572) Info       | ACT  : LetStr,j1,'\{"method"\:"setDo0","params"\:true,"values":\[1,2,3\],"args":\{"bla"\:"that","blip"\:false\},"array"\:\[\{"a":1,"b":2\},\{"a":10,"b":20\}\],"sub":\{"array":\[\{"c":1,"d":2\},\{"c":10,"d":20\}\]\}\}'
  00:01:22.996 : (87712) Info       | ACT  : LetStr,j2,'1'
  00:01:23.005 : (87572) Info       | ACT  : LetStr,j3,'1,2,3'
  00:01:23.014 : (87600) Info       | ACT  : LetStr,j4,'2'
  00:01:23.023 : (87116) Info       | ACT  : LogEntry,'json: {"method":"setDo0","params":true,"values":[1,2,3],"args":{"bla":"that","blip":false},"array":[{"a":1,"b":2},{"a":10,"b":20}],"sub":{"array":[{"c":1,"d":2},{"c":10,"d":20}]}}'
  00:01:23.034 : >  LogEntry,'json: {"method":"setDo0","params":true,"values":[1,2,3],"args":{"bla":"that","blip":false},"array":[{"a":1,"b":2},{"a":10,"b":20}],"sub":{"array":[{"c":1,"d":2},{"c":10,"d":20}]}}'
  00:01:23.036 : (86528) Info       | json: {"method":"setDo0","params":true,"values":[1,2,3],"args":{"bla":"that","blip":false},"array":[{"a":1,"b":2},{"a":10,"b":20}],"sub":{"array":[{"c":1,"d":2},{"c":10,"d":20}]}}
  00:01:23.038 : >  json: {"method":"setDo0","params":true,"values":[1,2,3],"args":{"bla":"that","blip":false},"array":[{"a":1,"b":2},{"a":10,"b":20}],"sub":{"array":[{"c":1,"d":2},{"c":10,"d":20}]}}
  00:01:23.063 : (87132) Info       | ACT  : LogEntry,'attributes: params=1, values=1,2,3, values[1]=2, bla=that,"that", blip=0,false, array[1].b=20, sub.array[0].c=1'
  00:01:23.067 : >  LogEntry,'attributes: params=1, values=1,2,3, values[1]=2, bla=that,"that", blip=0,false, array[1].b=20, sub.array[0].c=1'
  00:01:23.077 : (86724) Info       | attributes: params=1, values=1,2,3, values[1]=2, bla=that,"that", blip=0,false, array[1].b=20, sub.array[0].c=1
  00:01:23.096 : >  attributes: params=1, values=1,2,3, values[1]=2, bla=that,"that", blip=0,false, array[1].b=20, sub.array[0].c=1
  00:01:23.110 : (86748) Info       | ACT  : LogEntry,'array=a,1,b,2,a,10,b,20, sub=array,c,1,d,2,c,10,d,20, (JSON)sub={"array",[{"c",1},{"d",2},{"c",10},{"d",20}]}'
  00:01:23.116 : >  LogEntry,'array=a,1,b,2,a,10,b,20, sub=array,c,1,d,2,c,10,d,20, (JSON)sub={"array",[{"c",1},{"d",2},{"c",10},{"d",20}]}'
  00:01:23.124 : (86356) Info       | array=a,1,b,2,a,10,b,20, sub=array,c,1,d,2,c,10,d,20, (JSON)sub={"array",[{"c",1},{"d",2},{"c",10},{"d",20}]}
  00:01:23.135 : >  array=a,1,b,2,a,10,b,20, sub=array,c,1,d,2,c,10,d,20, (JSON)sub={"array",[{"c",1},{"d",2},{"c",10},{"d",20}]}
  00:01:23.139 : >  OK


IndexOf and IndexOf_ci
^^^^^^^^^^^^^^^^^^^^^^

Determining the position of a substring in a string, using the Arduino ``indexOf()`` function.

Usage:

* ``{indexof:<substring>:<string_to_search_in>[:<offset>]}``  Determine the position of ``substring`` within ``string_to_search_in``, starting from the optional 0-based ``offset``, 0-based result, -1 if not found.
* ``{indexof_ci:<substring>:<string_to_search_in>[:<offset>]}``  Determine the position of ``substring`` within ``string_to_search_in``, starting from the optional 0-based ``offset``, 0-based result, -1 if not found. This command ignores the character case.

String values containing spaces or commas have to be wrapped in quotes.

Example:

.. code-block:: none

  on HandleCommands#* do // syntax: event,handleCommands#run=parameters
    if {indexof_ci:run:%eventpar%}=0 // command starts with 'run'
      LogEntry,'Running command: %eventpar% with arguments: %eventvalue0%'
      if {indexof:Admin:%eventpar%:3}=3 // command is 'runAdmin', demonstrating the use of an offset, and case-sensitive
        LogEntry,'Run command as Admin: %eventpar% with arguments: %eventvalue0%'
      endif
    endif
  endon

Equals and Equals_ci
^^^^^^^^^^^^^^^^^^^^

Compare 2 string values to determine equality, optionally case-insensitive.

Usage:

* ``{equals:<string1>:<string2>``  Compare ``string1`` and ``string2`` for equality, returns 1 for equal and 0 for inequal.
* ``{equals_ci:<string1>:<string2>``  Compare ``string1`` and ``string2`` for equality, returns 1 for equal and 0 for inequal. Ignore character case.

String values containing spaces or commas have to be wrapped in quotes.

Example:

.. code-block:: none

  on HandleCommands#* do // syntax: event,handleCommands#start=parameters or event,handleCommands#stop=parameters
    if {equals_ci:start:%eventpar%}=1 and {equals:GO:`%eventvalue1%`} // command is 'start=GO' (eventvalue1 can contain spaces or commas, so quoted using back-ticks)
      LogEntry,'Starting with arguments: %eventvalue0%'
    elseif {equals_ci:stop:%eventpar%}=1 // command is 'stop', not case-sensitive
      LogEntry,'Stopping with arguments: %eventvalue0%'
    endif
  endon


strtol
^^^^^^

Strings or substrings can be converted from just about any base value (binary, octal, hexadecimal) into an integer value.

Usage:

* ``{strtol:16:<string>}``  to convert HEX (base 16) into an integer value.
* ``{strtol:2:<string>}``  to convert BIN (base 2) into an integer value.

Example of extracting sub strings from a value and interpreting as if they were HEX values:

.. code-block:: none

 on DS_1#Temperature do
   logentry,{strtol:16:%eventvalue1%}
   logentry,{strtol:16:{substring:3:5:%eventvalue1%}}
 endon

.. code-block:: none

 1987550 : Info  : EVENT: DS_1#Temperature=24.12
 1987586 : Info  : ACT  : logentry,36
 1987587 : Info  : Command: logentry
 1987588 : Info  : 36
 1987591 : Info  : ACT  : logentry,18
 1987592 : Info  : Command: logentry
 1987593 : Info  : 18

What we see here is the interpretation of "24.12":

* 0x24 = 36
* 0x12 = 18

Example use case:


As a use case, imagine the output of ser2net (P020) from an OpenTherm gateway.

* Message coming from the serial interface: **T101813C0**

  * The B denotes that the message is from the

  * The next 4 characters (actually 2bytes hex encoded) denote the status and type of the message.

  * the last 4 characters (actually 2bytes hex encoded) denote the payload.

* Message that ends up in rules when using ser2net (P020) and Generic handling: ``!Serial#BT101813C0``

The room temperature in this sample is 19.75 C

Get the last four bytes in packs of two bytes:

* ``{substring:13:15:%eventvalue%}``
* ``{substring:15:17:%eventvalue%}``

Parsing them to decimal representation each (using a base 16 call to strtol):

* ``{strtol:16:{substring:13:15:%eventvalue%}}``
* ``{strtol:16:{substring:15:17:%eventvalue%}}``

Last but not least the fraction is not correct, it needs to be divided by 256 (and multiplied by 100)

* ``{strtol:16:{substring:15:17:%eventvalue%}}*100/255``

Complete rule used to parse this and set a variable in a dummy device:

.. code-block:: none

 // Room temperature
 on !Serial#T1018* do
   TaskValueSet 2,1,{strtol:16:{substring:13:15:%eventvalue%}}.{strtol:16:{substring:15:17:%eventvalue%}}*100/255
 endon


timeToMin/timeToSec
^^^^^^^^^^^^^^^^^^^

(Added: 2022-08-09)

Convert a time-string to minutes/seconds.

Usage:

* ``{timeToMin:<startpos>:<endpos>:<string>}`` to convert a string, with hh:mm format, to minutes (0..1439)
* ``{timeToSec:<startpos>:<endpos>:<string>}`` to convert a string, with hh:mm:ss format, to seconds (0..86399)

The hour (hh), minute (mm) or seconds (ss) values *can* be provided in single-digit values, if applicable.

The position arguments are the same as in Arduino ``String::substring`` , meaning the endpos is 1 position further than the last character you need.

For example:

.. code-block:: none
 
 on Clock#Time=All,**:** do
   logentry,"Minutes since midnight: {timeToMin:0:5:'%eventvalue2%'}"
   logentry,"Seconds since midnight: {timeToSec:0:8:'%eventvalue2%:00'}" // Clock#Time doesn't include seconds, so we fake them
 endon


toBin / toHex
^^^^^^^^^^^^^

(Added: 2020-12-28)

Convert an integer value into a binary or hexadecimal representation.

Usage: 

* ``{toBin:<value>}`` Convert the number into binary representation.
* ``{toHex:<value>[:<minHexDigits>]}`` Convert the number into hexadecimal representation.

* ``<value>`` The number to convert, if it is representing a valid unsigned integer value.
* ``<minHexDigits>`` Optional. The minimal number to digits to output the hex value in


For example:

.. code-block:: none

 on myevent do
   let,1,%eventvalue1%
   let,2,{bitset:9:%eventvalue1%}
   LogEntry,'Values {tobin:[int#1]} {tohex:[int#1]}'
   LogEntry,'Values {tobin:[int#2]} {tohex:[int#2]:4}'
 endon


.. code-block:: none

 320528: HTTP: Event,eventname=123
 320586: EVENT: eventname=123
 320594: ACT : let,1,123
 320603: ACT : let,2,635
 320612: ACT : LogEntry,'Values 1111011 7b'
 320618: Values 1111011 7b
 320631: ACT : LogEntry,'Values 1001111011 027b'
 320635: Values 1001111011 027b

.. code-block:: none

 // The same example, but using alphanumeric variable names (and slightly different LogEntry formatting):
 on myevent do
   let,first,%eventvalue1%
   let,bit9on,{bitset:9:%eventvalue1%}
   LogEntry,'Values 0b{tobin:[int#first]} 0x{tohex:[int#first]}'
   LogEntry,'Values 0b{tobin:[int#bit9on]} 0x{tohex:[int#bit9on]:4}'
 endon

.. code-block:: none

 320528: HTTP: Event,eventname=123
 320586: EVENT: eventname=123
 320594: ACT : let,first,123
 320603: ACT : let,bit9on,635
 320612: ACT : LogEntry,'Values 0b1111011 0x7b'
 320618: Values 1111011 7b
 320631: ACT : LogEntry,'Values 0b1001111011 0x027b'
 320635: Values 1001111011 027b

ord
^^^

Give the ordinal/integer value of the first character of a string.  (e.g. ASCII integer value)

Usage: ``{ord:<string>}``

For example:

.. code-block:: none

 on DS_1#Temperature do
   logentry,{ord:A}   // ASCII value of 'A'
   logentry,{ord:{substring:2:3:%eventvalue1%}}  // ASCII value of 3rd character of %eventvalue1%
 endon


.. code-block:: none

 2982455 : Info  : EVENT: DS_1#Temperature=23.12
 2982487 : Info  : ACT  : logentry,65
 2982488 : Info  : Command: logentry
 2982489 : Info  : 65
 2982492 : Info  : ACT  : logentry,46
 2982493 : Info  : Command: logentry
 2982494 : Info  : 46


bitread
^^^^^^^

(Added: 2020-12-28)

Read a specific bit of a number.

Usage: ``{bitRead:<bitpos>:<string>}``

* ``<bitpos>`` Which bit to read, starting at 0 for the least-significant (rightmost) bit.
* ``<string>`` The number from which to read, if it is representing a valid unsigned integer value.

.. note::

  Bitwise operators act on ``unsigned integer`` types, thus negative numbers will be ignored.

.. note::

  The order of parameters differs from the "Arduino" command ``bitRead()``

For example:

.. code-block:: none

 on myevent do
   logentry,{bitread:0:123}   // Get least significant bit of the given nr '123' => '1'
   logentry,{bitread:%eventvalue1%:%eventvalue1%}  // Get bit nr given by 1st eventvalue from 2nd eventvalue => Either '0' or '1'
 endon

bitset / bitclear
^^^^^^^^^^^^^^^^^

(Added: 2020-12-28)

To set or clear a specific bit of a number to resp. '1' or '0'.

Usage:

* ``{bitSet:<bitpos>:<string>}``  Set a specific bit of a number to '1'.
* ``{bitClear:<bitpos>:<string>}``  Set a specific bit of a number to '0'.

With:

* ``<bitpos>`` Which bit to set, starting at 0 for the least-significant (rightmost) bit.
* ``<string>`` The number from which to read, if it is representing a valid unsigned integer value.

.. note::

  Bitwise operators act on ``unsigned integer`` types, thus negative numbers will be ignored.

.. note::

  The order of parameters differs from the "Arduino" commands ``bitSet()`` and ``bitClear()``

For example:

.. code-block:: none

 on myevent do
   logentry,{bitset:0:122}     // Set least significant bit of the given nr '122' to '1' => '123'
   logentry,{bitclear:0:123}   // Set least significant bit of the given nr '123' to '0' => '122'
   logentry,{bitset:%eventvalue1%:%eventvalue1%}  // Set bit nr given by 1st eventvalue to '1' from 2nd eventvalue
 endon

bitwrite
^^^^^^^^

(Added: 2020-12-28)

To set a specific bit of a number to a given value.

Usage: ``{bitWrite:<bitpos>:<string>:<bitval>}``

* ``<bitpos>`` Which bit to set, starting at 0 for the least-significant (rightmost) bit.
* ``<string>`` The number from which to read, if it is representing a valid unsigned integer value.
* ``<bitval>`` The value to set in the given number. N.B. only the last bit of this integer parameter is used. (Thus '0' and '2' as parameter will give the same result)

.. note::

  Bitwise operators act on ``unsigned integer`` types, thus negative numbers will be ignored.

.. note::

  The order of parameters differs from the "Arduino" command bitSet()

For example:

.. code-block:: none

 on myevent do
   logentry,{bitwrite:0:122:1}   // Set least significant bit of the given nr '122' to '1' => '123'
 endon

urlencode
^^^^^^^^^^

(Added: 2021-07-22)

Replace any not-allowed characters in an url with their hex replacement (%-notation).

Usage: ``{urlencode:"string to/encode"}`` will result in ``string%20to%2fencode``

XOR / AND / OR
^^^^^^^^^^^^^^

(Added: 2020-12-28)

Perform bitwise logic operations XOR/AND/OR

.. note::

  Bitwise operators act on ``unsigned integer`` types, thus negative numbers will be ignored.


Usage: 

* ``{XOR:<uintA>:<uintB>}``
* ``{AND:<uintA>:<uintB>}``
* ``{OR:<uintA>:<uintB>}``

With:

* ``<uintA>`` The first number, if it is representing a valid unsigned integer value.
* ``<uintB>`` The second number, if it is representing a valid unsigned integer value.

For example:

* ``{xor:127:15}`` to XOR the binary values ``1111111`` and ``1111`` => ``1110000``
* ``{and:254:15}`` to AND the binary values ``11111110`` and ``1111`` => ``1110``
* ``{or:254:15}`` to OR the binary values ``11111110`` and ``1111`` => ``11111111``

.. code-block:: none

 on eventname do
   let,1,%eventvalue1%
   let,2,{abs:%eventvalue2%}
   let,3,{and:[int#1]:[int#2]}
   LogEntry,'Values {tobin:[int#1]} AND {tobin:[int#2]} -> {tobin:[int#3]}'
 endon

 
 1021591: EVENT: eventname=127,15
 1021601: ACT : let,1,127
 1021611: ACT : let,2,15.00
 1021622: ACT : let,3,15
 1021639: ACT : LogEntry,'Values 1111111 AND 1111 -> 1111'
 1021643: Values 1111111 AND 1111 -> 1111


Abs
^^^

(Added: 2020-12-28)

Perform ABS on integer values.

Usage:  ``abs(<value>)``

With:

* ``<value>`` The number to convert into an absolute value, if it is representing a valid numerical value.

For example:

* ``abs(-1)`` Return the absolute value => 1

.. note::

  Bitwise operators act on ``unsigned integer`` types, thus negative numbers will be ignored.
  This makes the use of ''abs'' necessary for using bitwise operators if the value may become negative. 

.. code-block:: none

 on eventname do
   let,1,%eventvalue1%                   // Don't change the value
   let,2,{bitset:9:abs(%eventvalue1%)}   // Convert to positive and set bit '9'
   LogEntry,'Values {tobin:[int#1]} {tohex:[int#1]}'
   LogEntry,'Values {tobin:[int#2]} {tohex:[int#2]}'
 endon

Called with ``Event,eventname=-123`` :

.. code-block:: none  

 110443: EVENT: eventname=-123
 110452: ACT : let,1,-123
 110462: ACT : let,2,635
 110475: ACT : LogEntry,'Values {tobin:-123} {tohex:-123}'
 110484: Values {tobin:-123} {tohex:-123}
 110496: ACT : LogEntry,'Values 1001111011 27b'
 110500: Values 1001111011 27b

As can be seen in the logs, when calling bitwise operators with negative numbers, the value is ignored and thus the expression is still visible in the output.
Therefore make sure to use the ``abs`` function before handing the value over to binary logical operators.

Constrain
^^^^^^^^^

(Added: 2020-12-28)

Constrains a number to be within a range.

Usage:  ``{constrain:<value>:<low>:<high>}``

With:

* ``<value>`` The number to constrain, if it is representing a valid numerical value.
* ``<low>`` Lower end of range, if it is representing a valid numerical value.
* ``<high>`` Higher end of range, if it is representing a valid numerical value.

crc8/crc32
^^^^^^^^^^

(Added: 2025-04-15)

Calculates the crc8 / crc32 for a range of bytes provided in hex format, and optionally compares it to an expected checksum.

Usage: ``{crc8:<hex_bytes_range>[:<expected_crc>]}`` or ``{crc32:<hex_bytes_range>[:<expected_crc>]}``

With:

* ``<hex_bytes_range>`` Text and/or hex byte(s) (having 0x prefix) that will be converted to bytes and a crc calculated from. If spaces, commas, colons etc. are to be used, the bytes range should be quoted.
* ``<expected_crc>`` An optional expected-crc value. When provided, it is compared with the calculated crc, and the function will return ``1`` if the values are equal, else ``0`` is returned.

Result:

* ``crc8``: 8-bit checksum or 1 if the calculated crc equals the expected crc, 0 when it doesn't match.
* ``crc32``: 32-bit checksum or 1 if the calculated crc equals the expected crc, 0 when it doesn't match.

Math Functions
--------------

(Added: 2021-01-10)

ESPEasy also supports some math functions, like trigonometric functions, but also some more basic functions.

Basic Math Functions
^^^^^^^^^^^^^^^^^^^^

* ``log(x)`` Logarithm of x to base 10.
* ``ln(x)`` Natural logarithm of x.
* ``abs(x)`` Absolute value of x.
* ``exp(x)`` Exponential value, e^x.
* ``sqrt(x)`` Square root of x. (x^0.5)
* ``sq(x)`` Square of x, x^2.
* ``round(x)`` Rounds to the nearest integer, but rounds halfway cases away from zero (instead of to the nearest even integer). 
* ``^`` The caret is used as the exponentiation operator for calculating the value of x to the power of y (x\ :sup:`y`). 

* ``map(value:fromLow:fromHigh:toLow:toHigh)`` Maps ``value`` in the fromLow/fromHigh range to toLow/toHigh values. Similar to the Arduino map() function. See examples below. (Using a colon as an argument separator to not interfere with regular argument processing)
* ``mapc(value:fromLow:fromHigh:toLow:toHigh)`` same as map, but constrains the result to the fromLow/fromHigh range.

* ``fmod(x:y)`` Like the modulo operator ``%`` that returns an integer remainder, ``fmod`` returns the floating-point remainder of the division ``x / y``. Added: 2025-12-13 (Not available in limited builds)


Rules example:

.. code-block:: none  

 on eventname2 do
   let,1,sq(%eventvalue1%)
   let,2,sqrt([var#1])
   let,3,=log(%eventvalue2%)
   let,4,ln(%eventvalue2%)
   let,5,%eventvalue1%^%eventvalue2%
   LogEntry,'sqrt of [var#1] = [var#2]'
   LogEntry,'log of %eventvalue2% = [var#3]'
   LogEntry,'ln of %eventvalue2% = [var#4]'   
   LogEntry,'pow of %eventvalue1%^%eventvalue2% = [var#5]' 
 endon

Called with event ``eventname2=1.234,100``

.. code-block:: none  

 213293 : Info   : EVENT: eventname2=1.234,100
 213307 : Info   : ACT  : let,1,sq(1.234)
 213316 : Info   : ACT  : let,2,sqrt(1.522756)
 213328 : Info   : ACT  : let,3,=log(100)
 213337 : Info   : ACT  : let,4,ln(100)
 213346 : Info   : ACT  : LogEntry,'sqrt of 1.522756 = 1.234'
 213351 : Info   : sqrt of 1.522756 = 1.234
 213357 : Info   : ACT  : LogEntry,'log of 100 = 2'
 213361 : Info   : log of 100 = 2
 213369 : Info   : ACT  : LogEntry,'ln of 100 = 4.60517018598809'
 213374 : Info   : ln of 100 = 4.60517018598809
 213379 : Info   : ACT : LogEntry,'pow of 1.234^100 = 1353679866.79107'
 213382 : Info   : pow of 1.234^100 = 1353679866.79107

Examples using the ``map()`` & ``mapc()`` function. ``map()`` without the "c" does not constrain the values within the given range, but uses extrapolation when the input value goes outside the ``fromLow`` / ``fromHigh`` range.

Missing values for the map function default to 0.

.. code-block:: none

 on ds1#temp do
   let,1,%eventvalue1|20% // use default of 20 degrees
   let,2,map(%v2%:-10:40:1:60) // Convert a temperature range -10..40 to a 60 pixel LED stripe
   NeoPixelLine,1,%v2%,255,255,255 // Draw a white line on the LED strip
 endon

.. code-block:: none

 on eventname3 do
   let,1,map(%eventvalue1|10%:0:100:100:0) // Reverse mapping of a value, 0..100 will output 100..0
   let,2,mapc(%eventvalue1|10%:0:100:100:0)
   LogEntry,'Input value %eventvalue1|10% mapped to: %v1%'
   LogEntry,'Input value %eventvalue1|10% mapped to: %v2% and constrained'
 endon


Trigonometric Functions
^^^^^^^^^^^^^^^^^^^^^^^

Since the trigonometric functions add quite a bit to the compiled binary, these functions are not included in builds which have a flag defined to limit their build size.

All trigonometric functions are present in 2 versions, for angles in radian and with the ``_d`` suffix for angles in degree.

Radian Angle:

* ``sin(x)`` Sine of x (radian)
* ``cos(x)`` Cosine of x (radian)
* ``tan(x)`` Tangent of x (radian)
* ``aSin(x)`` Arc Sine of x (radian)
* ``aCos(x)`` Arc Cosine of x (radian)
* ``aTan(x)`` Arc Tangent of x (radian)
* ``aTan2(x:y)`` Arc Tangent of x / y (radian) Added: 2025-12-13

Degree Angle:

* ``sin_d(x)`` Sine of x (degree)
* ``cos_d(x)`` Cosine of x (degree)
* ``tan_d(x)`` Tangent of x (degree)
* ``aSin_d(x)`` Arc Sine of x (degree)
* ``aCos_d(x)`` Arc Cosine of x (degree)
* ``aTan_d(x)`` Arc Tangent of x (degree)
* ``aTan2_d(x:y)`` Arc Tangent of x / y (degree) Added: 2025-12-13




System variables
----------------

There is a large number of system variables.
These do not refer to task values, but to typical system variables like system uptime, current time and date, etc.

These can all be seen on the ``<ip-address>/sysvars`` page. (Tools/System Variables)

N.B. These values cannot be formatted like the task value references.


Best practice
-------------

It is possible to use CAPITAL letters and lower case as you please but best
practice is to use the same types of letters that are found in the
[ADD_LINK], and plugin specific commands. For the logics (on, if, else ... )
the general idea is to use lower case.

Regarding spaces in names it is recommended to NOT use them as it makes bug
testing rules a lot harder. Spaces between chunks of code is possible to make
the code more readable:

.. code-block:: none

 [DeviceName#ValueName]<<value> //These work...
 [DeviceName#ValueName] < <value> //the same...


Sometimes there is limited space to use a reference, like in some plugins 
or when the maximum size of a rule file has been reached.

In such cases it is advised to use short names for tasks and values.
For example: ``[bme#T]`` instead of ``[bme280#temperature]`` 

Some working examples
=====================

TaskValueSet
------------

Dummy Device is a single way to store and read value on variable.
Just create Generic - Dummy Device and variables inside it.

.. code-block:: none

 TaskValueSet,TASKnr,VARnr,Value

Alternatively, TASKname and/or VARname can be used instead of TASKnr and VARnr:

.. code-block:: none

 TaskValueSet,TASKname,VARname,Value
 TaskValueSet,TASKnr,VARname,Value
 TaskValueSet,TASKname,VARnr,Value

This example for two switches that toggle one device (LED and Relay on GPIO 13 and 16).


.. code-block:: none

 on sw1#state do
  if [dummy#var1]=0
    TaskValueSet 12,1,0
  else
    TaskValueSet 12,1,1
  endif
  gpio,16,[dummy#var1]
  gpio,13,[dummy#var1]
 endon

 on sw1a#state do
  if [dummy#var1]=0
    TaskValueSet 12,1,1
  else
    TaskValueSet 12,1,0
  endif
  gpio,16,[dummy#var1]
  gpio,13,[dummy#var1]
 endon

 // Alternative for above example using TASKname/VARname
 on sw1#state do
  if [dummy#var1]=0
    TaskValueSet dummy,var1,0
  else
    TaskValueSet dummy,var1,1
  endif
  gpio,16,[dummy#var1]
  gpio,13,[dummy#var1]
 endon

 on sw1a#state do
  if [dummy#var1]=0
    TaskValueSet dummy,var1,1
  else
    TaskValueSet dummy,var1,0
  endif
  gpio,16,[dummy#var1]
  gpio,13,[dummy#var1]
 endon

Please note that the values stored in a Dummy Value are of type float.
This does mean you only have about 20 bits of resolution for the value.

Storing large numbers like the unix time (31 bits of resolution needed) do need some tricks to be stored.
For the Unix time there are now 2 variables included:

- %unixday%
- %unixday_sec%

Here some example used to store the Unix time in the dummy plugin to keep track of actions.
The values stored in the Dummy variables will be kept and restored on a crash/reboot as long as the ESP remains powered.

.. code-block:: none

 if [DT#YMD]=0 and %unixday%>0
  taskvalueset,7,1,%unixday%-1
 endif
 if %unixday%>0
  let,5,%unixday%-[DT#YMD]
  let,4,%v5%*86400-[DT#HMS]+%unixday_sec%
 else
  let,4,0
 endif
 if %v4%>[Config#MinWateringDelay] 
  event,Irrigate
 endif


Averaging filters
-----------------

You may want to clear peaks in otherwise jumpy measurements and if you cannot
remove the jumpiness with hardware you might want to add a filter in the software.

A **10 value average**:

.. code-block:: none

  On Temp#Value Do
   Let,10,[VAR#9]
   Let,9,[VAR#8]
   Let,8,[VAR#7]
   Let,7,[VAR#6]
   Let,6,[VAR#5]
   Let,5,[VAR#4]
   Let,4,[VAR#3]
   Let,3,[VAR#2]
   Let,2,[VAR#1]
   Let,1,%eventvalue1%
   TaskValueSet,12,1,([VAR#1]+[VAR#2]+[VAR#3]+[VAR#4]+[VAR#5]+[VAR#6]+[VAR#7]+[VAR#8]+[VAR#9]+[VAR#10])/10
  EndOn

In the above example we use the sensor value of ``Temp#Value`` (available via ``%eventvalue1%``) to get the trigger event,
we then add all the previous 9 values to the internal variables and the newly acquired
value to the first variable. We then summarize them and divide them by 10 and store it
as a dummy variable (example is on task 12, value 1) which we use to publish the sliding
value instead of the sensor value.

Another filter could be to just use the previous value and **dilute** the new value with that one:

.. code-block:: none

  On Temp#Value Do
    Let,2,[VAR#1]
    Let,1,%eventvalue1%
    TaskValueSet,12,1,(3*[VAR#1]+[VAR#2])/4
  EndOn


Yet another filter could be to add the new value to a **summarized average**:

.. code-block:: none

  On Temp#Value Do
    Let,1,%eventvalue1%
    TaskValueSet,12,1,([VAR#1]+3*[VAR#2])/4
    Let,2,[Dummy#Value]
  EndOn

What you should use? That is a case by case question. Try them all and see which
one suits your actual scenario the best.

PIR and LDR
-----------

.. code-block:: none 

 On PIR#State do
   if [LDR#Light]<500
     gpio,16,%eventvalue1%
   endif
 endon

.. note::

  In other words: If the PIR switch is set (to either 1 or 0) and if
  the light value < 500, then set GPIO pin 16 of the ESP.

.. code-block:: none

 on PIR#State=1 do
   if [LDR#Light]<500
     gpio,16,%eventvalue1%
   endif
 endon

Now the event is only triggered when the PIR switches on.

SR04 and LDR
------------

.. code-block:: none

 on SR04#range<100 do
   if [ldr#lux]<500
     gpio,2,0
     gpio,16,1
   else
     gpio,2,1
     gpio,16,0
   endif
 endon


Timer
-----

Until 2020/08/12, there were 8 timers.  (1-8)
Builds made after this date support 256 timers.  (1-256)

.. code-block:: none

 On System#Boot do    //When the ESP boots, do
   servo,1,12,0
   timerSet,1,10      //Set Timer 1 for the next event in 10 seconds
 endon

 On Rules#Timer=1 do  //When Timer1 expires, do
   servo,1,12,30
   timerSet,2,1       //Set Timer 2 for the next event in 1 second
 endon

 On Rules#Timer=2 do  //When Timer2 expires, do
   servo,1,12,0
   timerSet,1,30      //Set Timer1 for the next event in 30 seconds
 endon


Timers can also be paused and resumed using resp. ``timerPause`` and ``timerResume``.


Sub-second resolution and loop timers
-------------------------------------

Added on 2020/08/12:

* ``timerSet_ms``  To set the timer with msec resolution.
* ``loopTimerSet``  To create a repeating timer with constant interval (seconds).
* ``loopTimerSet_ms``  Same as ``loopTimerSet``, with msec interval.

Added on 2024/12/23:

* ``loopTimerSetAndRun``  Same as ``loopTimerSet``, and immediately starts the 1st iteration.
* ``loopTimerSetAndRun_ms``  Same as ``loopTimerSetAndRun``, with msec interval.

Here a small example to show how to start/stop and pause loop timers.
This can be used to create quite complex timing schemas, especially when
using multiple timers which are set to a relative prime interval.

N.B. the 2nd eventvalue of ``Rules#Timer`` has the number of loops.

.. code-block:: html

 On System#Boot do    //When the ESP boots, do
   looptimerset_ms,1,2000,10  // Start loop timer 1, 2000 msec interval, 10 loops
   looptimerset_ms,2,2500     // Start loop timer 2, 2500 msec interval
 endon
 
 On Rules#Timer=1 do
   if %eventvalue2% >= 5
     timerSet,1,0     // Stop timer 1
   endif
   //pulse some led on pin 2 shortly
   Pulse,2,0,50
   logentry,%eventvalue2%  // log the loop count
 endon
 
 On Rules#Timer=2 do
   if %eventvalue2% = 2
     loopTimerSet_ms,2,2500  // Restart loop timer 2 (thus clearing loop count)
     timerResume,1
   else
     timerPause,1
   endif
 endon






Starting/stopping repeating timers with events
----------------------------------------------

To disable an existing timer, set it to 0. This is useful to make repeating
timers for things like alarms or warnings:

.. code-block:: none

 //start the warning signal when we receive a start_warning event:
 On start_warning do
   timerSet,1,2
 endon

 //stop the warning signal when we receive a stop_warning event:
 On stop_warning do
   timerSet,1,0
 endon

 //create an actual warning signal, every time timer 1 expires:
 On Rules#Timer=1 do
   //repeat after 2 seconds
   timerSet,1,2
   //pulse some led on pin 4 shortly
   Pulse,4,1,100
   //produce a short 1000hz beep via a piezo element on pin 14
   tone,14,1000,100
 endon

To start or stop the warning signal use http:

.. code-block:: none

 http://<espeasyip>/control?cmd=event,start_warning
 http://<espeasyip>/control?cmd=event,stop_warning

HTTP call
---------

When you enter this first command with the correct IP address in the URL of your browser:

.. code-block:: none

 http://<espeasyip>/control?cmd=event,startwatering
 http://<espeasyip>/control?cmd=event,stopwatering

And have this rule in the addressed ESP:

.. code-block:: none

 On startwatering do
  gpio,12,1 //start watering (open valve)
  timerSet,1,600 //timer 1 set for 10 minutes
 endon

 On stopwatering do
  timerSet,1,0 //timer 1 set to halt, used to stop watering before the timer ends!
  gpio,12,0 //stop watering (close valve)
 endon

 On Rules#Timer=1 do
   gpio,12,0 //stop watering (close valve)
 endOn


Provided that you also have the valve etc., the plants will be happy.

SendTo and Publish
------------------

With SendTo you can add a Rule to your ESP Easy, capable of sending a command to another unit.
This can be useful in cases where you want to take immediate action.
There are two flavors:
- SendTo to send remote unit control commands using the internal peer to peer UDP messaging
- Publish to send remote commands to (other ESP using) MQTT broker

SendTo:  ``SendTo <unit>,<command>``

(Command must be quoted if it contains commas or spaces.)

Imagine you have two ESP Easy modules, ESP#1 and ESP#2
In the Rules section of ESP#1 you have this:

.. code-block:: none

 on demoEvent do
   sendTo,2,'event,startwatering' //(to use the previous example.)
 endon

(Command must be quoted because it contains commas or spaces.)

And ESP#2 has the rules according to the previous example (givemesomewater)

If you then enter this with the correct IP address in the URL of your browser:

.. code-block:: none

 http://<ESP#1-ip >/control?cmd=event,demoEvent

Then ESP#1 shall send the event 'startwatering ' to ESP#2.

It is also possible to directly order GPIO changes, like:

.. code-block:: none

 on demoEvent do
   sendTo,2,'GPIO,2,1'
 endon

(Command must be quoted because it contains commas or spaces.)


Publish

.. code-block:: none

 Publish,<topic>,<value>

To be created.

Time
----

With Rules you can also start or stop actions on a given day and time, or even on every day.

.. code-block:: none

 On Clock#Time=All,18:25 do // every day at 18:25 hours do ...
  gpio,14,0
 endon

Or for a specific day:

.. code-block:: none

 On Clock#Time=Sun,18:25 do  // for Sunday, but All, Sun, Mon, Tue, Wed, Thu, Fri, Sat will do.
  gpio,14,0
 endon

It is also possible to use the system value %systime% in rules conditions
to make things happen during certain hours of the day:

.. code-block:: none

  On Pir#State=1 do
   If %systime% < 07:00:00
    Gpio,16,0
   Endif
   If %systime% > 19:00:00
    Gpio,16,1
   Endif
  Endon

This will set GPIO 16 to 1 when the PIR is triggered, if the time is
before 7 in the morning or after 19:00 in the evening
(useful if you don't have a light sensor).

SendToHTTP
----------

To send a message to another device, like a command to switch on a light to Domoticz

.. code-block:: none

 On System#Boot do    //When the ESP boots, do
   timerSet,1,10      //Set Timer 1 for the next event in 10 seconds
 endon

 On Rules#Timer=1 do  //When Timer1 expires, do
   SendToHTTP 192.168.0.243,8080,/json.htm?type=command&param=switchlight&idx=174&switchcmd=On
 endon

Many users have reported problems with commands being truncated, particularly
when trying to send commands to Domoticz. It seems to be a parsing error.
There is the following workaround:

.. code-block:: none

   SendToHTTP 192.168.0.243,8080,/json.htm?type=param=switchlight&command&idx=174&switchcmd=On

Added: 2022/07/23

* ``SendToHTTP`` can now also be called with a full URL starting with ``http://``, so no longer the host, port and uri have to be separated. (it is still possible of course)
* HTTP return value will be made available as **event** to be evaluated in the rules. Example event: ``http#hostname=404``
* Calls made to a HTTP server can now also follow redirects. (GET and HEAD calls only) This has to be enabled in Tools->Advanced page.
* Host name can contain user credentials. For example: ``http://username:pass@hostname:portnr/foo.html``
* HTTP user credentials now can handle Basic Auth and Digest Auth.

Added: 2025/01/15

* **HTTPResponseParser:** A Set of special parser for the response of a HTTP request.
  
  See :ref:`HTTPResponseParser`




Convert curl POST command to PostToHTTP
---------------------------------------

Source: The Letscontrolit Forum.

Like the ``SendToHTTP`` command, there are similar ``PostToHTTP`` and ``PutToHTTP`` commands, using the corresponding ``POST`` and ``PUT`` HTTP verbs to transmit data to a remote host.

When translating a known ``curl`` command-line to ``PostToHTTP`` we have this example:

Curl command sending data to Home assistant:

.. code-block:: none

  curl -X POST -H "Authorization: Bearer VERY_LONG_HOME_ASSISTANT_TOKEN_TO_VALORIZE" -H "Content-Type: application/json" -d '{"state": "off"}' http://192.168.1.25:8123/api/states/light.shellyplus1pm_123456abc123_switch_0

Corresponding PostToHTTP command from rules using the 'Format 1' syntax: (formatting Switch State value to on/off in all lowercase)

.. code-block:: none

  PostToHTTP,192.168.1.25,8123,/api/states/light.shellyplus1pm_123456abc123_switch_0,'Authorization: Bearer VERY_LONG_HOME_ASSISTANT_TOKEN_TO_VALORIZE%LF%Content-Type: application/json',`{"state": "[Switch#State#O#l]"}`

Corresponding PostToHTTP command from rules using the 'Format 2' syntax:

.. code-block:: none

  PostToHTTP,http://192.168.1.25:8123/api/states/light.shellyplus1pm_123456abc123_switch_0,'Authorization: Bearer VERY_LONG_HOME_ASSISTANT_TOKEN_TO_VALORIZE%LF%Content-Type: application/json',`{"state": "[Switch#State#O#l]"}`


Remarks:

- Multiple headers have to be combined into 1 (quoted) string argument, using ``%LF%`` as a separator.
- Authorization can, instead of including a ``Authorization`` header, be included in the 'Format 2' syntax like ``http://username:password@url``, this will be transformed to the proper header value.
- Similarly, a ``PUT`` request can be converted to ``PutToHTTP``.


Dew Point for temp/humidity sensors (BME280 for example)
--------------------------------------------------------

If you have a sensor that is monitoring the air temperature and the relative
humidity you may calculate the dew point with rules. This example use MQTT to
publish the values but you may change this to whatever you want. We also make
use of a 'dummy device' to dump values, this example use two BME280 with
different i2c addresses.

For dew point on the 'outside':

.. code-block:: none

 on TempHumidityPressure_OUTSIDE#%RH do
  TaskValueSet,7,1,[TempHumidityPressure_OUTSIDE#°C]-(100-[TempHumidityPressure_OUTSIDE#%RH])/5  // "7" is the number of the task that the dummy device is on, "1" is its first value where we dump our result
  if [TempHumidityPressure_OUTSIDE#%RH]>49
   Publish,%sysname%/DewPoint_OUTSIDE/°C,[Dew_point#°C1]
  else
   Publish,%sysname%/DewPoint_OUTSIDE/°C,[Dew_point#°C1]*  //This asterix shows that the calculation is not correct due to the humidity being below 50%!
  endif
 endon

For dew point on the 'inside':

.. code-block:: none

 on TempHumidityPressure_INSIDE#%RH do
  TaskValueSet,7,2,[TempHumidityPressure_INSIDE#°C]-(100-%eventvalue1%)/5  // "7" is the number of the task that the dummy device is on, "2" is its second value where we dump our result
  if %eventvalue1%>49
   Publish,%sysname%/DewPoint_INSIDE/°C,[Dew_point#°C2]
  else
   Publish,%sysname%/DewPoint_INSIDE/°C,[Dew_point#°C2]*  //This asterisk shows that the calculation is not correct due to the humidity being below 50%!
  endif
 endon


Report IP every 30 seconds using MQTT
-------------------------------------

This rule also work as a ping or heart beat of the unit. If it has not
published an IP number for 30+ seconds the unit is probably experiencing problems.

.. code-block:: none

 On System#Boot do    //When the ESP boots, do
  Publish,%sysname%/IP,%ip%
  loopTimerSet,1,30   //Set Timer 1 for the next event in 30 seconds, repeating
 endon

 On Rules#Timer=1 do  //When Timer1 expires, do
  Publish,%sysname%/IP,%ip%
 endon

Custom reports to Domoticz with own IDX
---------------------------------------

This rule was presented as a workaround for a problem where a sensor had
three different values but only one IDX value. You could publish your own
Domoticz messages (MQTT or HTTP) using this method. Below we use the INA219
plugin that have 3 values which of the two second ones are Amps and Watts,
just as an example we want to publish these as custom messages with a unique IDX value.

*MQTT*

.. code-block:: none

 on INA219#Amps do
  Publish domoticz/in,'{"idx":123456,"nvalue":0,"svalue":"%eventvalue1%"}' //Own made up IDX 123456
 endon

 on INA219#Watts do
  Publish domoticz/in,'{"idx":654321,"nvalue":0,"svalue":"%eventvalue1%"}' //Own made up IDX 654321
 endon


*HTTP*

.. code-block:: none

 on INA219#Amps do
  SendToHTTP 192.168.1.2,8080,/json.htm?type=command&param=udevice&idx=123456&nvalue=0&svalue=[INA219#Amps] //Own made up IDX 123456
 endon

 on INA219#Watts do
  SendToHTTP 192.168.1.2,8080,/json.htm?type=command&param=udevice&idx=654321&nvalue=0&svalue=[INA219#Watts] //Own made up IDX 654321
 endon

(Given that your Domoticz server is on "192.168.1.2:8080", you should change
to your server IP and PORT number. If the HTTP publishing is not working,
please refer to this [ADD_LINK] for a workaround.)

Authentication to Domoticz via SendToHTTP
-----------------------------------------

It is possible to use authentication in Domoticz and use it via SendToHTTP.

* MkE= is the base64 encoded username ('2A' in this example)
* OVM= is the base64 encoded password ('9S' in this example)

``SendToHTTP xx.xx.xx.xx,8080,/json.htm?username=MkE=&password=OVM=&type=command&param=switchlight&idx=36&switchcmd=On``

See also `Domoticz Wiki <https://www.domoticz.com/wiki/Domoticz_API/JSON_URL%27s#Authorization>`_

One button, multiple actions using long press
---------------------------------------------

Using a "normal switch" device which is in this example normally set to low
(0) you can make one of two actions  when pressed. If you either release the
button in less than a second or press it for more than a second:

.. code-block:: none

 on Button#State=1 do
  timerSet,1,1
 endon

 on rules#timer=1 do
  if [Button#State]=0
   //Action if button is short pressed
  else
   //Action if button is still pressed
  endif
 endon

Calculating water consumption
-----------------------------

Using the pulse counter you can calculate and act on waterflow and changes like this:

.. code-block:: none

 On System#Boot do // When the ESP boots, do
  TaskValueSet,3,1,0 // TaskValueSet TASKnr,VARnr,Value, Reset the Liters counter to 0
  TaskValueSet,3,2,0 // TaskValueSet TASKnr,VARnr,Value, Reset the PreviousLiters counter to 0
  TaskValueSet,3,3,0 // TaskValueSet TASKnr,VARnr,Value, Reset the Flow counter to 0
  TaskValueSet,3,4,0 // TaskValueSet TASKnr,VARnr,Value, Reset the PreviousFlow counter to 0
  LoopTimerSet,1,30 // Set Timer 1 repeating for an event every 30 seconds
 EndOn

 On Watermeter#Count do // When Pulse is detected
  if %eventvalue1% > 0
    SendToHTTP,192.168.1.50,8084,/json.htm?type=command&param=udevice&idx=337&nvalue=0&svalue=1
    TaskValueSet,3,3,60000/[Watermeter#Time]
    SendToHTTP,192.168.1.50,8084,/json.htm?type=command&param=udevice&idx=338&nvalue=0&svalue=[Liters#Flow]
  endif
 EndOn

 On Rules#Timer=1 do // When Timer 1 expires, do
  if [Liters#Flow] > 0 or [Liters#PreviousFlow] > 0 // Only send value if amount of Liters > 0
    SendToHTTP,192.168.1.50,8084,/json.htm?type=command&param=udevice&idx=338&nvalue=0&svalue=[Liters#Flow]
    TaskValueSet,3,4,[Liters#Flow] // set flow to previous counter
    TaskValueSet,3,3,0
  endif
 Endon


Iterate over lookup table
-------------------------

Sometimes you need to perform actions in a sequence.
For example turn on a few LEDs in some specific order.
This means you need to keep track of the current step, but also know what specific pin to turn on or off.

Here an example just showing a number of GPIO pins that could be turned on and off.
For the example, the GPIO pin numbers are just sent to a log, but it is easy to convert them to a GPIO command.

.. code-block:: none

 on init do
   // Set the pin lookup sequence
   let,1,1
   let,2,2
   let,3,3
   let,4,-1
   let,15,0  // Used for keeping the position in the sequence
   asyncevent,loop // Trigger the loop
 endon
 
 on run do
   // Use %eventvalue1% as the index for the variable
   if [int#%eventvalue1%] >= 0
     LogEntry,'Off: [int#%eventvalue1%]'
   endif
   if [int#%eventvalue2%] >= 0
     LogEntry,'On : [int#%eventvalue2%]'
   endif
 endon
 
 on loop do
   if [int#15]<4
     let,14,[int#15]   // Store the previous value
     let,15,[int#15]+1 // Increment
     asyncevent,run=[int#14],[int#15]
     asyncevent,loop
   endif
 endon

This can be started by sending the event ``init`` like this: ``event,init``

N.B. the events ``run`` and ``loop`` are not executed immediately, as that will cause a recursion and thus using a lot of memory to process the rules.
Therefore the ``asyncevent`` is used to append the events to a queue.

This can be made much more dynamic as you may trigger a ``taskrun``, which will send an event when new values are read.
Like this it is possible to automate a complex sequence of steps as not only GPIO pins can be stored, but also task indices.

Validate a RFID tag against a sorted list
-----------------------------------------

For validating the Tag value, scanned using a RFID reader, it is quite time-consuming to check all, possibly hundreds, values.

To speed up the search process, a b-tree search is much more efficient to find a match.

The pre-requisites are:

* A *sorted* list of accepted tag numbers
* Enough memory to store the list
* Configure "Serial Log Level" to ``Error`` (Tools/Advanced page) (logging is quite time-consuming, the script will log minimally on Error level)

Storing a larger number of variables requires quite some memory so the use of an ESP32 is advised for larger tag-lists, 300 tags will need over 5 kB of RAM, and that could be problematic on an ESP8266, up to 100 tags should be achievable on an ESP8266 though.

The list can be initialized calling the ``loadData`` event from ``On System#Boot Do``. This ``loadData`` event should be placed separately in the ``Rules Set 2`` file (or Rules Set 3 or Rules Set 4 if the other file is already used).

.. code-block:: text

  On loadData Do // Sorted by value
    Let,1000,12345678
    Let,1001,12345679
    ....
    Let,1300,34567890

    Let,999,1300 // The last index used for storing a key (the upper limit for searching)
  Endon

This will initialize the list. A script can best be used to generate this list, as the values **must** be in sorted order from lowest to highest. Variables numbering is started at 1000, to leave lower numbers available for other script parts. Variable 999 is set to the highest variable number used, and variables 997 and 998 are used internally.

NB: Despite a possible complaint that the filesize exceeds the web editor limit, this will work without problems, assuming a stable WiFi connection.

The next script should be placed at the top of ``Rules Set 1`` as they are called quite often, rules processing starts from Rules Set 1, and stops when the first instance of a rule is handled.

.. code-block:: text

  On checkID Do
    // %eventvalue1% = key
    // %eventvalue2% = lower limit index
    // %eventvalue3% = upper limit index
  
    // [int#%v997%] is the key in the middle of our search range
    Let,997,(%eventvalue2%+%eventvalue3%)/2 // Compute "middle" index
    Let,998,[int#997]
    if [int#998] < %eventvalue3%
      Let,998,[int#998]+1
    endif
    
    // Compute the distance between upper and lower limit
    let,996,%eventvalue3%-%eventvalue2%
  
    If %eventvalue1% = [int#%v997%] or %eventvalue1% = [int#%v998%]
      // Found it
      Event,OkTag=%eventvalue1%
    Else
      If %eventvalue2%=%eventvalue3% or [int#996]=1
        // Upper and lower limit are the same
        // So we have not found the key
        // No need to continue searching
      Else
        // When referring to an index, make sure to use the [int#<n>] notation, not the floating point version.
        If %eventvalue1% > [int#%v997%]
          // Check upper half
          if [int#998] < %eventvalue3%
            // We already checked #998, so increase its index
            Let,998,[int#998]+1
          endif
          Asyncevent,checkID=%eventvalue1%,[int#998],%eventvalue3%
        Else
          // Check lower half
          if [int#997] > %eventvalue2%
            // We already checked #997, so decrease its index
            Let,997,[int#997]-1
          endif
          Asyncevent,checkID=%eventvalue1%,%eventvalue2%,[int#997]
        Endif
      Endif
    Endif
  Endon
  
  On Turnstile_out#Tag Do // Out-going reader
    If %eventvalue1%>0
      Event,readet=%eventvalue1%
    Endif
  Endon

  On Turnstile_in#Tag Do // Incoming reader
    If %eventvalue1%>0
      Event,readet=%eventvalue1%
    Endif
  Endon

  On readet Do // Valid tag value, now check if accepted
    // %eventvalue1% = key
    // 1000  = Lower limit
    // [int#999] = upper limit
    Asyncevent,checkID=%eventvalue1%,1000,[int#999]
  Endon

  On OkTag Do // Matching tag found
    LogEntry,'Tag %eventvalue1% OK',1 // ERROR log
    LongPulse,25,0,2 // Activate door-opener on GPIO-25, active low, for 2 seconds
  Endon

  On System#Boot Do
    Asyncevent,loadData // Load the sorted tag data
  Endon

Processing a single tag takes ca. 300 to 500 msec on an ESP32 on a list of ca. 256 tags. For for every *duplication* of the number of tags, an extra 20 to 25 msec is needed for processing.

To find a match, on a list of ca. 256 tags, at most 10 asyncevent calls to checkID will be needed, max. 11 calls when having 512 tags, 12 calls for 1024 tags, etc. But then, the used amount of memory could become somewhat problematic...

To process a list of tags into an ``On loadData Do`` event rule, this small python script can be used.

It will read from file ``tags.txt`` and write to file ``loaddata.txt``:

.. code-block:: python

  # Process file tags.txt to an ESPEasy On loadData Do event

  t = open('tags.txt','r')
  tags = t.readlines()
  tags.sort()

  let = 1000

  with open('loaddata.txt','w') as r:
    r.write('On loadData Do // Sorted by value. Should be loaded from System#Boot event or reloaded manually using command: Asyncevent,loadData\n')

    for rtag in tags:
      tag = rtag.strip()
      if tag.isnumeric() and int(tag) > 0: # Ignore non-numeric values, f.e. comments
        r.write('  Let,')
        r.write(str(let))
        r.write(',')
        r.write(tag)
        r.write('\n')
        let = let + 1
    r.write('\n  Let,999,')
    r.write(str(let - 1))
    r.write(' // Last index used\n')
    r.write('Endon\n')



Moving average of many values
-----------------------------

To calculate the moving average of a value over many (several dozens up to 200) measurements, this script has been developed:

.. code-block:: none

  on MovingAverage do
    // %v201% = max elements
    // %v202% = last element
    // %v203% = nr Elements
    // %v204% = sum
    // %v205% = average

    if %v201%=0 // Not yet set?
      let,201,200 // Set max number of elements, don't set > 200!!!
    endif

    if %v203% < %v201%
      let,202,%v202%+1  // Update index of "last element"
      let,203,%v203%+1  // Update nr Elements
    else
      if %v202% = %v201% // “The last will be first, and the first last” (Matthew 20:16)
        let,202,1      // Index of "last element" should be modulo max elements
        let,204,%v204%-[var#1]  // Subtract oldest element from the sum
      else // new sequential write cycle
        let,202,%v202%+1
        let,204,%v204%-[var#%v202%]  // Subtract oldest element from the sum
      endif
    endif
    let,%v202%,%eventvalue1%    // Store the new value in the array
    let,204,%v204%+[var#%v202%] // Add new value to the sum
    
    let,205,%v204%/%v203% // Average
    // Optionally, it can be stored in a Dummy Device plugin instead
    TaskValueSet,Dummy,Average,%v204%/%v203% // Average
  endon

This rule can be used to calculate the moving average for, f.e., a temperature sensor like this:

.. code-block:: none

  on bme#temperature do
    event,MovingAverage=%eventvalue1%   // Calculate the moving avg.
    TaskRun,Dummy   // Send the value(s) to the configured Controller
  endon

This assumes that a Controller has been configured, and the Dummy task is configured to send out its values via the controller.

Added: 2025-03-18

The above example, adapted for using named variables (and %v1% .. %v200% for storing the values)

.. code-block:: none

  on MovingAverage do
    // %v_max% = max elements
    // %v_last% = last element
    // %v_cnt% = nr Elements
    // %v_sum% = sum
    // %v_avg% = average
    // %v_strt% = start-index for 'array'

    if %v_max%=0 // Not yet set?
      let,strt,1  // Start-index, can be changed if [var#1] .. [var#200] already in use
      let,max,%v_strt%-1+200 // Set max number of elements (200).
    endif

    if %v_cnt% < %v_max%
      inc,last  // Update index of "last element"
      inc,cnt   // Update nr Elements
    else
      if %v_last% = %v_max% // “The last will be first, and the first last” (Matthew 20:16)
        let,last,%v_strt%   // Index of "last element" should be modulo max elements
      else // new sequential write cycle
        inc,last
      endif
      dec,sum,[var#%v_last%]  // Subtract oldest element from the sum
    endif
    let,%v_last%,%eventvalue1%     // Store the new value in the array
    inc,sum,[var#%v_last%] // Add new value to the sum
    
    let,avg,%v_sum%/%v_cnt% // Average
    // Optionally, it can be stored in a Dummy Device plugin instead
    TaskValueSet,Dummy,Average,%v_avg% // Average
  endon


2nd-order Butterworth low-pass filter
-------------------------------------

Suggested by thalesmaoa in `this GH Comment <https://github.com/letscontrolit/ESPEasy/issues/2304#issuecomment-2991103427>`_

This is a simple but effective 2nd-order Butterworth low-pass filter (`Wiki page <https://en.wikipedia.org/wiki/Butterworth_filter>`_), more accurate than a moving average.

It runs entirely in ESPEasy Rules, using internal variables (``Let``).

Two cutoff frequencies are available:

``fc = 0.2 Hz when v8 = 0``

``fc = 0.1 Hz when v8 = 1``

All parameters were calculated assuming a 1-second sampling interval (i.e., one event per second).

If you can trigger events at a faster rate, new filter coefficients must be calculated.

.. code-block:: none

  On input1#ai1 Do
    Let,8,1       // Set filter mode: 1 = 0.1 Hz, 0 = 0.2 Hz
    Event,filt=%eventvalue1%
  EndOn

  On filt Do
    // Shift input history
    Let,4,[VAR#3]       // x2 ← x1
    Let,3,[VAR#2]       // x1 ← x0
    Let,2,%eventvalue1% // x0 ← new input

    // Shift output history
    Let,7,[VAR#6]       // y2 ← y1
    Let,6,[VAR#5]       // y1 ← y0

    // Compute filtered value, made available in %v5% / [var#5]
    If %v8%=1
      Let,5,0.067455*%v2%+0.134911*%v3%+0.067455*%v4%+1.14298*%v6%-0.412802*%v7%
    Else
      Let,5,0.2066*%v2%+0.4132*%v3%+0.2066*%v4%+0.3695*%v6%-0.1958*%v7%
    EndIf
  EndOn



Register daily working time
---------------------------

To register the daily time in seconds that a device is active, these rules have been developed (from the forum).

Required device tasks:

* Sensor (temperature in the example)
* Dummy device (named ``Dummy`` in this example, minimal 2 values, ``LoggingON`` and ``LoggingOFF``), Interval can be set to 0

Changed: 2025-03-21 Use named variables, instead of numbered variables.

.. code-block:: none

  On System#Boot Do
    TaskValueSet,Dummy,LoggingON,1 // Make sure timer is started and Heater ON message is sent
  Endon

  On DS1#Temperature Do // Check tmeperature
    If %eventvalue1% < 40
      GPIO,5,0
      AsyncEvent,HeaterON=%eventvalue1%
    Endif
    If %eventvalue1% > 55
      GPIO,5,1
      AsyncEvent,HeaterOFF=%eventvalue1%
    Endif
  Endon

  On HeaterON Do // Optional 1st argument is the temperature, defaults to the value of DS1#Temperature if not provided
    If [Dummy#LoggingON] = 1
      Let,secs,%syssec_d% // Store current nr of seconds of today in var#secs
      PostToHTTP,192.168.1.20,8080,/receiver.php,'','%lcltime% !!! Temp = %eventvalue1|[DS1#Temperature]% -> Heater ON'
      TaskValueSet,Dummy,LoggingON,0
      TaskValueSetAndRun,Dummy,LoggingOFF,1
    Endif
  Endon

  On HeaterOFF Do // Optional 1st argument is the temperature, defaults to the value of DS1#Temperature if not provided
    If [Dummy#LoggingOFF] = 1
      Inc,total,%syssec_d%-[int#secs] // Add run time to var#total
      PostToHTTP,192.168.1.20,8080,/receiver.php,'','%lcltime% !!! Temp = %eventvalue1|[DS1#Temperature]% -> Heater OFF'
      TaskValueSet,Dummy,LoggingON,1
      TaskValueSetAndRun,Dummy,LoggingOFF,0
    Endif
  Endon

  On Clock#Time=All,00:00 Do // At midnight
    // Send value of [int#total] to wherever you need it
    PostToHTTP,192.168.1.20,8080,/receiver.php,'','%lcltime% !!! Total RunningTime = [int#total] Seconds'
    Let,secs,0 // Reset start time
    Let,total,0 // Reset total counter 
  Endon


Register power used for a heater
--------------------------------

As a variation on the running time, we can also measure the time and calculate the total power used, as long as the used device-power is known. Parts from the above example have been re-used.

This example uses a ``Generic - Dummy Device``, so the values can also be viewed on the Devices page. This has name: Power, output data type: Dual (or Triple or Quad, must be able to store decimals!), value names: Seconds (0 decimmals) and PowerUsed (4 decimals).

The time is counted while GPIO-14 (D5 on a Wemos or NodeMCU ESP8266) has a low state, and power is calculated once the power goes off. The not-On state will need a pull-up resistor to pull the level to 3V3!

After loading this code, either reboot the ESP, or run the command ``event,system#boot`` to set up the GPIO monitoring and wattage of the device.

.. code-block:: none

  // Used variables: 1,3,4,5

  On GPIO#14 Do // GPIO-14 = D5 on Wemos/NodeMCU ESP8266 boards
    If %eventvalue1%=0 // On state
      Let,1,%syssec_d% // Store current nr of seconds of today in var#1
    Else // Off state
      Event,CalcPower // Don't queue
      Event,TransmitPower // Send out to receiver
    Endif
    Let,5,!%eventvalue1% // 0 = On, to invert on/off state change to: Let,5,%eventvalue1%
    LogEntry,"Power [int#5#O#C], measured: [Power#Seconds] sec. [Power#PowerUsed#d.4] kWh"
  Endon

  On CalcPower Do
    TaskValueSet,Power,Seconds,[Power#Seconds]+%syssec_d%-[int#1] // Add run time to Power#Seconds
    Let,4,[Power#Seconds]*[var#3] // Wattseconds
    If [var#4]>0
      TaskValueSet,Power,PowerUsed,[var#4]/3600000 // Wattseconds to kWh
    Endif
    TaskRun,Power
  Endon

  On TransmitPower Do
    // Send value of [Power#Seconds] and [Power#PowerUsed] to wherever you need it, adjust as needed
    PostToHTTP,192.168.1.20,8080,/receiver.php,'','%lcltime% !!! Total RunningTime = [Power#Seconds] Seconds, PowerUsed = [Power#PowerUsed] kWh'
  Endon

  On Clock#Time=All,00:00 Do // At midnight
    // Include power used until midnight
    If [Plugin#GPIO#PinState#14]=0 // Still on?
      Event,CalcPower // Don't queue
    Endif
    Let,1,0 // Reset start time
    Event,TransmitPower // Send out remainder of the day
    TaskValueSet,Power,Seconds,0 // Reset total counter
    TaskValueSet,Power,PowerUsed,0 // Reset total power
  Endon

  On System#Boot Do
    Monitor,gpio,14 // Generate an event when the GPIO state changes
    Let,3,250 // Wattage of the load, adjust as needed
  Endon
