.. include:: ../Plugin/_plugin_substitutions.repl
.. include:: _plugin_categories.repl

############
Devices Page
############

ESPEasy supports lots of sensors and displays via "Plugins".
A plugin is a piece of code tailored specifically to communicate with some hardware like a sensor.

There are several builds made of ESPEasy which mainly differ in the plugins included during build.
See below to check which build is needed to support specific sensors.

In ESPEasy, one can setup a number of "Tasks".
A task is an instance of a plugin and may yield upto 4 "task values". (typically measurements taken from the connected sensor)
These task values can be sent to connected controllers to send the data to some other system, like a MQTT broker.

There can be multiple instances of the same plugin, however this might not be implemented for all plugins yet.
For example, it makes perfect sense to have multiple temperature sensors on a single ESPEasy node.


The Devices page shows a list of all tasks, including the last task values.
These task values may be updated live. The update interval depends on the lowest set task interval of any (enabled) task.

.. _Task Config Page:

Task Config Page
================

Via the "Edit" button on the "Devices Page", one can see and edit the configuration of a task.

A typical layout of a task setup page.

.. image:: Task_config_page_layout.png

Each task needs to have an unique name and has to be enabled in order to actually start collecting task values.
The reason to have unique task names is to make sure task values can be used elsewhere in the ESPEasy system. (e.g. showing a task value on a display)

Sensor
------

Next section is about how to communicate with the device.
Typically:

* For I2C sensors: I2C address, I2C speed
* For UART/Serial sensors: Serial port, type of serial port (hardware/software serial), baudrate, GPIO pins used.
* GPIO pins for other sensor types, whether pull-up resistors should be enabled etc.


Device Settings
---------------

Some other plugins support several variants of the same sensor. (e.g. PMSx003 plugin)
This can then be configured here.

A lot of sensors allow for some options to operate.
For example in the shown screenshot above, one can set the voltage range.

Output
------

Some sensors can collect more than 4 types of data.
GPS is one of those, which can collect values like:

* Longitude
* Latitude
* Altitude
* Speed
* Satellites tracked
* HDOP
* etc.

These can then be selected to be output as task value.


Statistics
----------

.. _Task Value Statistics:

(Added: 2022/07/11)

A chart is shown with the recorded task values for all task values which have 
the "Stats" option is checked in the "Values" section at the bottom of the page.

.. image:: Task_config_page_Statistics.png

As can be seen in the screenshot taken from a "sysinfo" task, a dataset can be disabled in the chart by clicking on the item in the legend.
This will scale the chart to fit the other data sets.
For example the amount of free memory on an ESP32 is several orders of magnitude larger than the typical system load.

Enabling "Stats" on a task value also extends how task values can be addressed within ESPEasy.

For example using just like normal task value data:

* ``[bme#temp.avg]`` Compute the average over the last N samples in the historic buffer (typically: 250 samples on ESP32, 16 on ESP8266)
* ``[bme#temp.avgX]`` Compute the average over the last X samples (or less if there are less samples available)
* ``[bme#temp.stddev]`` Compute the standard deviation over the last N samples in the historic buffer (typically: 250 samples on ESP32, 16 on ESP8266)
* ``[bme#temp.stddevX]`` Compute the standard deviation over the last X samples (or less if there are less samples available)
* ``[bme#temp.max]`` Refer to the maximum recorded sample in available samples (rolling maximum)
* ``[bme#temp.maxX]`` Refer to the maximum recorded sample in the last X samples (or less if there are less samples available)
* ``[bme#temp.maxp]`` (max-peak) Refer to the maximum recorded sample since the last ``resetpeaks``. N.B. Not all tasks log the min and max peaks.
* ``[bme#temp.min]`` Refer to the minimum recorded sample in available samples (rolling minimum)
* ``[bme#temp.minX]`` Refer to the minimum recorded sample in the last X samples (or less if there are less samples available)
* ``[bme#temp.minp]`` (min-peak) See ``[bme#temp.maxp]``.
* ``[bme#temp.size]`` Return the number of samples in memory.
* ``[bme#temp.sample]`` Return the number of samples in memory. (Doc. reflects the actual code!)
* ``[bme#temp.sampleN]`` Access the N-th last sample in memory, negative value accesses N-th value from the *oldest* available sample.


Commands on "Stats" data:

* ``bme.resetpeaks`` Reset the recorded "max" and "min" value of all task values of that task.
* ``bme.clearsamples`` Clear the recorded historic samples of all task values of that task.





Data Acquisition
----------------

Each time a task is "run", it may collect some data.
When successful, other parts of the ESPEasy system should be notified.

If rules are enabled, a task may generate several events.
Each event consists of the task name, value name and the new sample.

For a task named "bme" with a task value "temperature", the events looks like this: ``bme#temperature=23.45``

Please note the number of decimals as this will be discussed below.

Such events will be generated for all task values of this task.

To limit the number of events, one may also check the "Single event with all values" checkbox.
This will then generate only a single event like this: ``bme#All=23.45,78.90,1001.23`` (the assumed order of task values: Temp/Humidity/Pressure)

Below this checkbox is a number of options to send this data to a controller.
This only shows controllers which are configured.
Some controllers, like Domoticz MQTT and Domoticz HTTP, also require some IDX value to identify the sample origin.


This Interval is the number of seconds between repeated calls to ``TaskRun``, which will perform a read of the sensor.

Some plugins allow this to be set to ``0``, which then effectively disables repetitive calls to run this task.
However, most plugins consider ``0`` to be the default of 60 seconds.

A task can also be called to run via the command ``TaskRun`` from the rules.
This can be useful to trigger a read based on an event.

A nice use case can be to take samples on a number of sensors as soon as the GPS task sends new coordinates.
Since a GPS task can be configured to send updates each N meters travelled, this allows for collecting samples at an equal distance spaced, regardless the driving speed.

Values
------

At the bottom of the task config page, one can configure the task values.

.. image:: Task_config_page_Values_section.png

Task Value Name
^^^^^^^^^^^^^^^

Each task value has to have an unique name within that task.
It does not have to be unique on the entire ESPEasy system, as long as the combination of task name and task value name is unique.

For example ``bme#temp`` and ``bme2#temp`` are perfectly fine as each can be addressed.

Formula
^^^^^^^

ESP Easy can use a simple formula to change the task value before it is processed further.

A few samples will be provided here. Remember that this is just a simple build-in 'calculator' with only the basic stuff like add, substract, multiply, devide.

On a successful "task run", the new task values will be processed by the formula.
To refer to the new task value, use ``%value%`` in the formula.

For example to convert a temperature from Celsius to Fahrenheit, one may use:

.. code-block:: none

  (%value%*9/5)+32

For some very common conversions, see also the "Standard Conversions" section on the ``sysvars`` page in ESPEasy.
This conversion from Celsius to Fahrenheit is so common, one may also use this in the formula field:

.. code-block:: none

  %c_c2f%(%value%)

To use the previous task value in a formula, use ``%pvalue%``.

It is also possible to refer to other task values and system variables. (added: 2021/08/06)

.. note:: The syntax in the formula field is nearly the same as in the rules. Only the ``%value%`` and ``%pvalue%`` cannot be used in rules.

For builds that have String Variables enabled (ESP32 only), there's a secondary use of the Formula field. Where a formula is used to re-calculate the data into a different value to be presented and sent to Controllers and in the regular events, this field can also be used to change the presentation on the Devices page (only) of the value.

This Presentation format is enabled by placing a ``$`` sign as the first character in the field. The rest of the formula field is then handled like a formula, or rules, but the resulting output will *only* be used instead of the normal display on the Devices page. The presentation output can also be used in Rules and on Displays by using the Formatting option ``$``, like this: ``[bme#temperature#$]``, and is included in the JSON output per taskvalue from the ``/json`` endpoint as ``Presentation``, when it is set.

Examples:

Show the temperature both in Celcius and Fahrenheit:

.. code-block:: none

  $%value% {D}C %c_c2f%(%value%) {D}F

This presentation feature is a limited version (in length) of what's available via the ``TaskValueSetPresentation`` command, that doesn't need adding commands to Rules that are set during startup.


Decimals
^^^^^^^^

The number of decimals set here will be used throughout ESPEasy whenever a task value has to be formatted.
For example, when referring to a task value on a display via ``[bme#temperature]``, the value formatting will include the set number of decimals.

See :ref:`Rules: Formatting referred values <Formatting values>` on how this can be customized.
Just remember such formatting cannot "make up" more decimals than what was set here in the task setup.


Stats
^^^^^

(Added: 2022/07/11)

This checkbox allows to collect some historic data of this task value.
On ESP32 it will collect upto 255 samples. On ESP8266 this is limited to 16 samples due to memory.

When checked, the last N samples of each checked task value will be shown in a chart in the "Statistics" section.


Hide
^^^^

When Hide is checked, the value will be hidden from the graph by default, but can be enabled by clicking the colored tag above the graph.

Axis
^^^^

Per Value you can select on what axis (Left or Right, 1..4) the value should be shown. This helps keeping the graph charts usable when the value units are in different ranges/magnitudes.


Unit of Measure
^^^^^^^^^^^^^^^

(Added: 2025/06/12)

On selected builds (ESP32 only, can be enabled in ESP8266 Custom builds) per value a Unit of Measure can be selected.

If set the UoM will be space-appended to the value when displayed on the Devices page, used in the labels for the Stats display, and later used in the MQTT AutoDiscovery messages so the receiving server can use that for presentation. When set it is also included in the JSON output as ``UoM`` per taskvalue, available at the ``/json`` endpoint of the ESP, to be used by external systems like EasyFetch.

A list of 165+ Unit of Measure values is available (derived of what's supported/expected by Home Assistant):

``°C, °F, K, %, Pa, hPa, bar, mbar, inHg, psi, W, kW, V, Wh, kWh, A, VA, mm, cm, m, km,`` ``L, mL, m³, ft³, m³/h, ft³/h, lx, UV index, µg/m³, mg/m³, p/m³, ppm, ppb,``
``°, €, $, ¢, µs, ms, s, min, h, d, w, m, y, in, ft, yd, mi, Hz, GHz, gal, fl. oz, m²,`` ``g, kg, mg, µg, oz, lb, µS/cm, W/m², mm/h, mm/s, in/s, m/s, in/h, km/h, mph, dB, dBm,``
``bit, kbit, Mbit, Gbit, B, kB, MB, GB, TB, PB, EB, ZB, YB, KiB, MiB, GiB, TiB, PiB, EiB, ZiB, YiB,`` ``bit/s, kbit/s, Mbit/s, Gbit/s, B/s, kB/s, MB/s, GB/s, KiB/s, MiB/s, GiB/s,``
``ft/s, kn, mW, MW, GW, TW, BTU/(h·ft²), pH, cbar, mmHg, kPa, mA, µA, mV, µV, kV, cm², km², mm²,`` ``in², ft², yd², mi², ac, ha, kHz, MHz, mWh, MWh, GWh, TWh, cal, kcal, Mcal,``
``Gcal, J, kJ, MJ, GJ, var, kvar, varh, kvarh, st, mg/dL, mmol/L, µSv, µSv/h, m³/s, ft³/min,`` ``L/h, L/min, L/s, gal/min, mL/s, g/m³, kWh/100km, Wh/km, mi/kWh, km/kWh, in/d, mm/d, Ah``

Displaying the Unit of Measure in the Devices overview page can be disabled by unchecking the **Show Unit of Measure** checkbox on the Tools/Advanced page.

The **Unit of Measure** selector is, because of the vast number of options, divided into categories, here's a partial preview (the 'empty' value is selected):

.. image:: Task_config_page_UoM_selector_part.png

Depending on the available data, the number of options is limited as much as possible, to reduce page-load time, as filling this many option in multiple comboboxes takes quite some time.

Value Type
^^^^^^^^^^

(Added: 2025/06/21)

On selected builds and for some plugins only, the Value Type selection is available. This selection is available when either the type of value per Value field is selectable by the user, or can have too many options to determine explicitly. De selector is using categories for easier selection of the desired Value Type.

The options included here are all possible value types supported by ESPEasy that represent a *single* value, excluding options like Temp/Hum, Temp/Baro/Hum etc. ``None`` indicates no value type is selected.

Available options, grouped per category:

**Basic**: ``Single``

**Environment**: ``Temp¹, Hum¹, Baro¹, Wind speed¹, Absolute humidity¹, Atmospheric pressure¹, Precipitation¹,`` ``Precipitation intensity¹``

**Dust/Gases**: ``Dust PM2.5¹, Dust PM1.0¹, Dust PM10¹, (e)CO2¹, CO¹, TVOC¹, VOC parts¹, AQI¹, NOx¹,`` ``Gas¹, N2O¹, Ozone¹, SO2¹``

**Energy**: ``Voltage¹, Current¹, Power Usage¹, Power Factor¹, Apparent Power Usage¹,`` ``Reactive Power¹, Reactive Energy¹, Energy¹, Energy storage¹, Energy distance¹``

**Time**: ``Duration¹, Date¹, Timestamp¹``

**Size**: ``Analog, Distance¹, Direction¹, Moisture¹, GPS, Weight¹, Data rate¹, Data size¹, Sound pressure¹, Signal strength¹,`` ``Volume¹, Volume flow rate¹, Volume storage¹, Water¹``

**Light**: ``Lux¹, UV¹, UV Index¹, IR¹, Red¹, Green¹, Blue¹, Color temperature¹``

**Other**: ``Switch¹, Switch (inv.)¹, Dimmer, String, UInt32 (1x), Int32 (1x), UInt64 (1x), Int64 (1x), Double (1x), Frequency¹``

Value Types marked with ``¹`` are supported for use in MQTT AutoDiscovery.

.. note:: When available, this setting is required for the Value to be included in the MQTT AutoDiscovery process.

NB: ``Date`` and ``Timestamp`` Value Types can only be sent using Derived Values, as regular Values don't support the required formatting. Also, the Unit of Measure (when applicable) has to be provided there. The data should match ISO8601 format.

Here's a partial preview (the 'None' value is selected):

.. image:: Task_config_page_ValueType_selector_part.png

MQTT State Class
^^^^^^^^^^^^^^^^

For some Value Types a State Class can be provided in the MQTT Discovery configuration. By default this setting is empty, but for (mostly Energy related) this can be configured for:

* *Measurement*
* *Measurement-angle*
* *Total*
* *Total-increasing*

|

.. _Plugin List:

List of official plugins
========================

There are different released versions of ESP Easy:

:green:`NORMAL` is the regular set of plugins, this is the base set of plugins, and with all secondary features enabled, like I2C multiplexer, RTTTL, DEBUG logging, etc.

:yellow:`COLLECTION` (split into sets A..x) with plugins that don't all fit into the NORMAL builds, but including (nearly) everything from NORMAL. Because of space limitations, this collection is split into a number of sets. When only :yellow:`COLLECTION` is mentioned, the plugin is available in **all** :yellow:`COLLECTION` builds, though some exceptions may be applied. Also, some features are disabled to save space in the .bin files, like RTTTL, Servo, tooltips, and DEBUG-level logging.

:red:`DEVELOPMENT` is used for plugins that are still being developed and are not considered stable at all. Currently there are no DEVELOPMENT builds available.

:yellow:`ENERGY` :yellow:`DISPLAY` (split into sets A..B) :yellow:`IR` :yellow:`IRext` :yellow:`NEOPIXEL` :yellow:`CLIMATE` (split into sets A..B) are specialized builds holding all Energy-, Display-, Infra Red- (extended), NeoPixel- and Climate- related plugins.

:yellow:`MAX` is the build that has all plugins that are available in the ESPEasy repository. Available for ESP32 16MB, 8MB and 32MB Flash units (available for ESP32-Classic, ESP32-S3, ESP32-C3, ESP32-C5, ESP32-C6, ESP32-C61 and ESP32-P4).

:gray:`RETIRED` plugin has been retired and removed from ESPEasy.

2022-07-22: :yellow:`TESTING` builds renamed to :yellow:`COLLECTION`.

.. csv-table::
   :header: "Plugin name", "ESP32 Plugin status","ESP8266 Plugin status", "Plugin number"
   :widths: 9, 6, 6, 3

   ":ref:`P000_page`","|P000_status|","|P000_status_lb|","P000 (core)"
   ":ref:`P001_page`","|P001_status|","|P001_status_lb|","P001"
   ":ref:`P002_page`","|P002_status|","|P002_status_lb|","P002"
   ":ref:`P003_page`","|P003_status|","|P003_status_lb|","P003"
   ":ref:`P004_page`","|P004_status|","|P004_status_lb|","P004"
   ":ref:`P005_page`","|P005_status|","|P005_status_lb|","P005"
   ":ref:`P006_page`","|P006_status|","|P006_status_lb|","P006"
   ":ref:`P007_page`","|P007_status|","|P007_status_lb|","P007"
   ":ref:`P008_page`","|P008_status|","|P008_status_lb|","P008"
   ":ref:`P009_page`","|P009_status|","|P009_status_lb|","P009"
   ":ref:`P010_page`","|P010_status|","|P010_status_lb|","P010"
   ":ref:`P011_page`","|P011_status|","|P011_status_lb|","P011"
   ":ref:`P012_page`","|P012_status|","|P012_status_lb|","P012"
   ":ref:`P013_page`","|P013_status|","|P013_status_lb|","P013"
   ":ref:`P014_page`","|P014_status|","|P014_status_lb|","P014"
   ":ref:`P015_page`","|P015_status|","|P015_status_lb|","P015"
   ":ref:`P016_page`","|P016_status|","|P016_status_lb|","P016"
   ":ref:`P017_page`","|P017_status|","|P017_status_lb|","P017"
   ":ref:`P018_page`","|P018_status|","|P018_status_lb|","P018"
   ":ref:`P019_page`","|P019_status|","|P019_status_lb|","P019"
   ":ref:`P020_page`","|P020_status|","|P020_status_lb|","P020"
   ":ref:`P021_page`","|P021_status|","|P021_status_lb|","P021"
   ":ref:`P022_page`","|P022_status|","|P022_status_lb|","P022"
   ":ref:`P023_page`","|P023_status|","|P023_status_lb|","P023"
   ":ref:`P024_page`","|P024_status|","|P024_status_lb|","P024"
   ":ref:`P025_page`","|P025_status|","|P025_status_lb|","P025"
   ":ref:`P026_page`","|P026_status|","|P026_status_lb|","P026"
   ":ref:`P027_page`","|P027_status|","|P027_status_lb|","P027"
   ":ref:`P028_page`","|P028_status|","|P028_status_lb|","P028"
   ":ref:`P029_page`","|P029_status|","|P029_status_lb|","P029"
   ":ref:`P030_page`","|P030_status|","|P030_status_lb|","P030"
   ":ref:`P031_page`","|P031_status|","|P031_status_lb|","P031"
   ":ref:`P032_page`","|P032_status|","|P032_status_lb|","P032"
   ":ref:`P033_page`","|P033_status|","|P033_status_lb|","P033"
   ":ref:`P034_page`","|P034_status|","|P034_status_lb|","P034"
   ":ref:`P035_page`","|P035_status|","|P035_status_lb|","P035"
   ":ref:`P036_page`","|P036_status|","|P036_status_lb|","P036"
   ":ref:`P037_page`","|P037_status|","|P037_status_lb|","P037"
   ":ref:`P038_page`","|P038_status|","|P038_status_lb|","P038"
   ":ref:`P039_page`","|P039_status|","|P039_status_lb|","P039"
   ":ref:`P040_page`","|P040_status|","|P040_status_lb|","P040"
   ":ref:`P041_page`","|P041_status|","|P041_status_lb|","P041"
   ":ref:`P042_page`","|P042_status|","|P042_status_lb|","P042"
   ":ref:`P043_page`","|P043_status|","|P043_status_lb|","P043"
   ":ref:`P044_page`","|P044_status|","|P044_status_lb|","P044"
   ":ref:`P045_page`","|P045_status|","|P045_status_lb|","P045"
   ":ref:`P046_page`","|P046_status|","|P046_status_lb|","P046"
   ":ref:`P047_page`","|P047_status|","|P047_status_lb|","P047"
   ":ref:`P048_page`","|P048_status|","|P048_status_lb|","P048"
   ":ref:`P049_page`","|P049_status|","|P049_status_lb|","P049"
   ":ref:`P050_page`","|P050_status|","|P050_status_lb|","P050"
   ":ref:`P051_page`","|P051_status|","|P051_status_lb|","P051"
   ":ref:`P052_page`","|P052_status|","|P052_status_lb|","P052"
   ":ref:`P053_page`","|P053_status|","|P053_status_lb|","P053"
   ":ref:`P054_page`","|P054_status|","|P054_status_lb|","P054"
   ":ref:`P055_page`","|P055_status|","|P055_status_lb|","P055"
   ":ref:`P056_page`","|P056_status|","|P056_status_lb|","P056"
   ":ref:`P057_page`","|P057_status|","|P057_status_lb|","P057"
   ":ref:`P058_page`","|P058_status|","|P058_status_lb|","P058"
   ":ref:`P059_page`","|P059_status|","|P059_status_lb|","P059"
   ":ref:`P060_page`","|P060_status|","|P060_status_lb|","P060"
   ":ref:`P061_page`","|P061_status|","|P061_status_lb|","P061"
   ":ref:`P062_page`","|P062_status|","|P062_status_lb|","P062"
   ":ref:`P063_page`","|P063_status|","|P063_status_lb|","P063"
   ":ref:`P064_page`","|P064_status|","|P064_status_lb|","P064"
   ":ref:`P065_page`","|P065_status|","|P065_status_lb|","P065"
   ":ref:`P066_page`","|P066_status|","|P066_status_lb|","P066"
   ":ref:`P067_page`","|P067_status|","|P067_status_lb|","P067"
   ":ref:`P068_page`","|P068_status|","|P068_status_lb|","P068"
   ":ref:`P069_page`","|P069_status|","|P069_status_lb|","P069"
   ":ref:`P070_page`","|P070_status|","|P070_status_lb|","P070"
   ":ref:`P071_page`","|P071_status|","|P071_status_lb|","P071"
   ":ref:`P072_page`","|P072_status|","|P072_status_lb|","P072"
   ":ref:`P073_page`","|P073_status|","|P073_status_lb|","P073"
   ":ref:`P074_page`","|P074_status|","|P074_status_lb|","P074"
   ":ref:`P075_page`","|P075_status|","|P075_status_lb|","P075"
   ":ref:`P076_page`","|P076_status|","|P076_status_lb|","P076"
   ":ref:`P077_page`","|P077_status|","|P077_status_lb|","P077"
   ":ref:`P078_page`","|P078_status|","|P078_status_lb|","P078"
   ":ref:`P079_page`","|P079_status|","|P079_status_lb|","P079"
   ":ref:`P080_page`","|P080_status|","|P080_status_lb|","P080"
   ":ref:`P081_page`","|P081_status|","|P081_status_lb|","P081"
   ":ref:`P082_page`","|P082_status|","|P082_status_lb|","P082"
   ":ref:`P083_page`","|P083_status|","|P083_status_lb|","P083"
   ":ref:`P084_page`","|P084_status|","|P084_status_lb|","P084"
   ":ref:`P085_page`","|P085_status|","|P085_status_lb|","P085"
   ":ref:`P086_page`","|P086_status|","|P086_status_lb|","P086"
   ":ref:`P087_page`","|P087_status|","|P087_status_lb|","P087"
   ":ref:`P088_page`","|P088_status|","|P088_status_lb|","P088"
   ":ref:`P089_page`","|P089_status|","|P089_status_lb|","P089"
   ":ref:`P090_page`","|P090_status|","|P090_status_lb|","P090"
   ":ref:`P091_page`","|P091_status|","|P091_status_lb|","P091"
   ":ref:`P092_page`","|P092_status|","|P092_status_lb|","P092"
   ":ref:`P093_page`","|P093_status|","|P093_status_lb|","P093"
   ":ref:`P094_page`","|P094_status|","|P094_status_lb|","P094"
   ":ref:`P095_page`","|P095_status|","|P095_status_lb|","P095"
   ":ref:`P096_page`","|P096_status|","|P096_status_lb|","P096"
   ":ref:`P097_page`","|P097_status|","|P097_status_lb|","P097"
   ":ref:`P098_page`","|P098_status|","|P098_status_lb|","P098"
   ":ref:`P099_page`","|P099_status|","|P099_status_lb|","P099"
   ":ref:`P100_page`","|P100_status|","|P100_status_lb|","P100"
   ":ref:`P101_page`","|P101_status|","|P101_status_lb|","P101"
   ":ref:`P102_page`","|P102_status|","|P102_status_lb|","P102"
   ":ref:`P103_page`","|P103_status|","|P103_status_lb|","P103"
   ":ref:`P104_page`","|P104_status|","|P104_status_lb|","P104"
   ":ref:`P105_page`","|P105_status|","|P105_status_lb|","P105"
   ":ref:`P106_page`","|P106_status|","|P106_status_lb|","P106"
   ":ref:`P107_page`","|P107_status|","|P107_status_lb|","P107"
   ":ref:`P108_page`","|P108_status|","|P108_status_lb|","P108"
   ":ref:`P109_page`","|P109_status|","|P109_status_lb|","P109"
   ":ref:`P110_page`","|P110_status|","|P110_status_lb|","P110"
   ":ref:`P111_page`","|P111_status|","|P111_status_lb|","P111"
   ":ref:`P112_page`","|P112_status|","|P112_status_lb|","P112"
   ":ref:`P113_page`","|P113_status|","|P113_status_lb|","P113"
   ":ref:`P114_page`","|P114_status|","|P114_status_lb|","P114"
   ":ref:`P115_page`","|P115_status|","|P115_status_lb|","P115"
   ":ref:`P116_page`","|P116_status|","|P116_status_lb|","P116"
   ":ref:`P117_page`","|P117_status|","|P117_status_lb|","P117"
   ":ref:`P118_page`","|P118_status|","|P118_status_lb|","P118"
   ":ref:`P119_page`","|P119_status|","|P119_status_lb|","P119"
   ":ref:`P120_page`","|P120_status|","|P120_status_lb|","P120"
   ":ref:`P121_page`","|P121_status|","|P121_status_lb|","P121"
   ":ref:`P122_page`","|P122_status|","|P122_status_lb|","P122"
   ":ref:`P123_page`","|P123_status|","|P123_status_lb|","P123"
   ":ref:`P124_page`","|P124_status|","|P124_status_lb|","P124"
   ":ref:`P125_page`","|P125_status|","|P125_status_lb|","P125"
   ":ref:`P126_page`","|P126_status|","|P126_status_lb|","P126"
   ":ref:`P127_page`","|P127_status|","|P127_status_lb|","P127"
   ":ref:`P128_page`","|P128_status|","|P128_status_lb|","P128"
   ":ref:`P129_page`","|P129_status|","|P129_status_lb|","P129"
   ":ref:`P131_page`","|P131_status|","|P131_status_lb|","P131"
   ":ref:`P132_page`","|P132_status|","|P132_status_lb|","P132"
   ":ref:`P133_page`","|P133_status|","|P133_status_lb|","P133"
   ":ref:`P134_page`","|P134_status|","|P134_status_lb|","P134"
   ":ref:`P135_page`","|P135_status|","|P135_status_lb|","P135"
   ":ref:`P137_page`","|P137_status|","|P137_status_lb|","P137"
   ":ref:`P138_page`","|P138_status|","|P138_status_lb|","P138"
   ":ref:`P139_page`","|P139_status|","|P139_status_lb|","P139"
   ":ref:`P140_page`","|P140_status|","|P140_status_lb|","P140"
   ":ref:`P141_page`","|P141_status|","|P141_status_lb|","P141"
   ":ref:`P142_page`","|P142_status|","|P142_status_lb|","P142"
   ":ref:`P143_page`","|P143_status|","|P143_status_lb|","P143"
   ":ref:`P144_page`","|P144_status|","|P144_status_lb|","P144"
   ":ref:`P145_page`","|P145_status|","|P145_status_lb|","P145"
   ":ref:`P146_page`","|P146_status|","|P146_status_lb|","P146"
   ":ref:`P147_page`","|P147_status|","|P147_status_lb|","P147"
   ":ref:`P148_page`","|P148_status|","|P148_status_lb|","P148"
   ":ref:`P150_page`","|P150_status|","|P150_status_lb|","P150"
   ":ref:`P151_page`","|P151_status|","|P151_status_lb|","P151"
   ":ref:`P152_page`","|P152_status|","|P152_status_lb|","P152"
   ":ref:`P153_page`","|P153_status|","|P153_status_lb|","P153"
   ":ref:`P154_page`","|P154_status|","|P154_status_lb|","P154"
   ":ref:`P157_page`","|P157_status|","|P157_status_lb|","P157"
   ":ref:`P159_page`","|P159_status|","|P159_status_lb|","P159"
   ":ref:`P162_page`","|P162_status|","|P162_status_lb|","P162"
   ":ref:`P163_page`","|P163_status|","|P163_status_lb|","P163"
   ":ref:`P164_page`","|P164_status|","|P164_status_lb|","P164"
   ":ref:`P165_page`","|P165_status|","|P165_status_lb|","P165"
   ":ref:`P166_page`","|P166_status|","|P166_status_lb|","P166"
   ":ref:`P167_page`","|P167_status|","|P167_status_lb|","P167"
   ":ref:`P168_page`","|P168_status|","|P168_status_lb|","P168"
   ":ref:`P169_page`","|P169_status|","|P169_status_lb|","P169"
   ":ref:`P170_page`","|P170_status|","|P170_status_lb|","P170"
   ":ref:`P172_page`","|P172_status|","|P172_status_lb|","P172"
   ":ref:`P173_page`","|P173_status|","|P173_status_lb|","P173"
   ":ref:`P175_page`","|P175_status|","|P175_status_lb|","P175"
   ":ref:`P176_page`","|P176_status|","|P176_status_lb|","P176"
   ":ref:`P177_page`","|P177_status|","|P177_status_lb|","P177"
   ":ref:`P178_page`","|P178_status|","|P178_status_lb|","P178"
   ":ref:`P180_page`","|P180_status|","|P180_status_lb|","P180"
   ":ref:`P192_page`","|P192_status|","|P192_status_lb|","P192"


.. include:: <isonum.txt>
.. include:: _plugin_sets_overview.repl

Plugins per Category
====================

Internal GPIO handling
----------------------

Plugins: :ref:`P000_page`

Hardware: |P000_usedby_GPIO|, |P000_usedby_RTTTL|, |P000_usedby_Relay|, |P000_usedby_Servo|, |P000_usedby_LevelConverter|

Analog input
------------

Plugins: |Plugin_Analog_input|

Acceleration
------------

Plugins: |Plugin_Acceleration|

Color
-----

Plugins: |Plugin_Color|

Communication
-------------

Plugins: |Plugin_Communication|

Display
-------

Plugins: |Plugin_Display|

Distance
--------

Plugins: |Plugin_Distance|

Dust
----

Plugins: |Plugin_Dust|

Energy (AC)
-----------

Plugins: |Plugin_Energy_AC|

Energy (DC)
-----------

Plugins: |Plugin_Energy_DC|

Energy (Heat)
-------------

Plugins: |Plugin_Energy_Heat|

Environment
-----------

Plugins: |Plugin_Environment|

Hardware: |P004_usedby|, |P005_usedby|, |P006_usedby|, |P024_usedby|, |P028_usedby|, |P151_usedby|

Extra IO
--------

Plugins: |Plugin_Extra_IO|

Hardware: |P178_usedby|

Gases
-----

Plugins: |Plugin_Gases|

Hardware: |P052_usedby|

Generic
-------

Plugins: |Plugin_Generic|

Hardware: |P003_usedby|

Gesture
-------

Plugins: |Plugin_Gesture|

Gyro
----

Plugins: |Plugin_Gyro|

Hardware
--------

Plugins: |Plugin_Hardware|

Hardware: |P046_usedby|

Input
-----

Plugins: |Plugin_Input|

Keypad
------

Plugins: |Plugin_Keypad|

Light/Color
-----------

Plugins: |Plugin_Light_Color|

Light/Lux
---------

Plugins: |Plugin_Light_Lux|

Hardware: |P015_usedby|

Light/UV
-----------

Plugins: |Plugin_Light_UV|

Motor
-----

Plugins: |Plugin_Motor|

Notify
------

Plugins: |Plugin_Notify|

Output
------

Plugins: |Plugin_Output|

Position
--------

Plugins: |Plugin_Position|

Hardware: |P013_usedby|, |P082_usedby|

Power management
----------------

Plugins: |Plugin_PowerMgt|

Presence
---------

Plugins: |Plugin_Presence|

Regulator
---------

Plugins: |Plugin_Regulator|

RFID
----

Plugins: |Plugin_RFID|

Switch input
------------

Plugins: |Plugin_Switch_input|

Hardware: |P001_usedby|

Touch
-----

Plugins: |Plugin_Touch|

Weight
------

Plugins: |Plugin_Weight|