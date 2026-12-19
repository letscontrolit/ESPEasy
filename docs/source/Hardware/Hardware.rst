.. _Hardware_page:

Hardware page
*************


ESPEasy has some centralized hardware configuration settings, shown in this page, and divided in sections.


---------------
Wifi Status LED
---------------

To display the Wifi acitivity, a pin can be configured to light up a LED when data is transferred via Wifi. Optionally, the LED signal can be 'inverted'.

As many ESP boards have an onboard LED connected to GPIO-2 and inverted, it is shown as a note how to configure that.

.. image:: Hardware_Wifistatusled.png


---------
Reset pin
---------

To provide a possible escape from a malfunctioning ESP module, a factory-reset button/feature can be configured by setting up a GPIO-pin for this.

.. warning::
    **When connecting this pin to ground for ca. 10 seconds the unit will be completely reset, and all settings/configuration irretrievably deleted!**

This feature can be useful in a development/laboratory environment, for when the configuration gets corrupted in some way.


.. image:: Hardware_Resetpin.png



--------------------
PCF & MCP Direct I/O
--------------------

Added: 2025-02-02

For interacting with the PCF8574 or MCP23017 GPIO Extenders no Device Task is required, so no I2C Bus configuration is available.

When multiple I2C Buses are configured (ESP32 only), we need some configuration to overcome that situation, to avoid having to connect these I/O extenders on the first I2C Bus.

.. image:: Hardware_PCFMCP_I2CSelector.png

When using multiple PCF and/or MCP GPIO extenders, they must all be connected to this I2C Bus, and any Device Tasks should also use the same I2C Bus.

NB: If only 1 I2C Bus is configured, this section isn't shown.

--------------------
External I2C EEPROM
--------------------

Added: 2026-08-19

For persistently storing (numeric) values, an I2C EEPROM (AT24Cxx) or FRAM (MB85RCxx) module can be connected to the ESP, ranging in size from 4kB up to 256kB. This storage is made available as 'slots', where a single numeric value, of type ``double``, can be stored, and of course retrieved. Of each unit there is 128 bytes reserved for future (internal/housekeeping) use, and the remaining space is available for user-values.

The used module, I2C address (also used as 'enable' setting) and the I2C bus where the module is connected (when multiple I2C buses are available & configured), can be configured.

.. image:: Hardware_EEPROM.png

Once setup, a reboot is required to validate the connection to the module, and also a write-protected check is done, as some units come with a write-protect pin, to inhibit writing to the device.

When the module is enabled, the number of available slots is shown, and a warning if the module is write-protected.

.. image:: Hardware_EEPROM_WP.png

Saving a value in a slot is done with command ``WriteEE,<slot>,<value>``, and retrieving the value using the special variable ``[ReadEE#<slot>]``. The max. number of slots can be obtained via ``[ReadEE#max]`` and the write-protect status via ``[ReadEE#wp]`` (1 = write-protected).

NB: ``<slot>`` is in the range 0 .. (Max.slots - 1) !

All values can be erased from the module by using the command ``WriteEE,erase,erase``, and re-checking the write-protected status via ``WriteEE,check,wp``.

See also :ref:`Command-Reference`


-------
SD Card
-------

When the compile-time option for SD-card support is enabled, the ``CS`` pin for the SD-card interface can be configured here. For the SD-card interface to work, **Init SPI** should also be enabled.

.. image:: Hardware_SDCard.png


-------------------
GPIO boot states
-------------------

For some GPIO pins, the boot state (initial configuration after startup) can be configured.

Some differences exist between ESP8266 and ESP32:

* ESP8266 can't initialize GPIO's 6, 7, 8, 9 and 11 (used for flash-chip by ESP8266 chip).
* ESP8285 can't initialize GPIO's 6, 7, 8 and 11 (used by flash of ESP8285 chip).
* ESP32 / ESP32-S2 can't initialize all GPIO's, only GPIO pins that are actually available for use are shown.

*ESP8266 GPIO boot states:*

.. image:: Hardware_GPIObootstatesESP8266.png

*ESP32 GPIO boot states:*

.. image:: Hardware_GPIObootstatesESP32.png

(Besides the serial pins, also I2C and SPI are configured)

If the board supports PSRAM, it has these differences:

.. image:: Hardware_GPIObootstatesESP32-PSRAM.png

Overview of the GPIO pin mapping of ESP32 (link to Espressif documentation): `ESP32 DevKitC <https://docs.espressif.com/projects/esp-idf/en/latest/esp32/_images/esp32-devkitC-v4-pinout.png>`_

*ESP32-S2 GPIO boot states:*

.. image:: Hardware_GPIObootstatesESP32-S2.png

(Only the serial port logging is enabled on this unit, no SPI or I2C)

If the board supports PSRAM, it hides GPIO-26

.. image:: Hardware_GPIObootstatesESP32-S2-PSRAM.png

(GPIO-26 is missing from the range, as it can not be used if PSRAM is present)

Overview of the GPIO pin mapping of ESP32-S2 (link to Espressif documentation): `ESP32-S2 Saola1 <https://docs.espressif.com/projects/esp-idf/en/latest/esp32s2/_images/esp32-s2_saola1-pinout.jpg>`_

GPIO drive strength (ESP32 only)
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

Added: 2026/12/20

On ESP32 variants, each output-capable GPIO pin has an extra **Drive** selector next to the pin mode.
This sets the output drive capability of the pin, which may be needed for e.g. clock signals over longer wires, or to reduce EMI/ringing on fast signals.

.. image:: Hardware_GPIOBootStates_DriveOptions.png

Pins connected to the flash or PSRAM chip do not have this selector and always keep their default drive strength. This also applies to the ``GPIODrive`` command.

Available options:

* **Default**: The drive strength is not changed by ESPEasy (chip default is ``GPIO_DRIVE_CAP_2``, about 20 mA, unless set for specific purposes like USB).
* **5 mA**: ``GPIO_DRIVE_CAP_0`` (weakest)
* **10 mA**: ``GPIO_DRIVE_CAP_1``
* **20 mA**: ``GPIO_DRIVE_CAP_2``
* **40 mA**: ``GPIO_DRIVE_CAP_3`` (strongest)

The drive strength is applied at boot, regardless of the selected pin mode.
Thus it also applies to pins that are later configured as output by a plugin, as long as nothing resets the pin (e.g. ``gpio_reset_pin()``) afterwards.
A changed drive strength is applied after a reboot. To change it at runtime (not stored), use the ``GPIODrive`` command.

.. warning::
  The mA values are *nominal* values as listed by Espressif. The actual current a pin can source or sink is lower and depends on the supply voltage and the load.
  For example, when sinking current, the maximum is around 28 mA, even with the strongest setting.
  Never rely on a GPIO pin to directly drive loads beyond the absolute maximum ratings in the datasheet of your ESP32 chip.

.. note::
  Pins used by the Ethernet interface (including the RMII clock pin) are managed by the Ethernet driver and can not be configured here.

.. note::
  The drive strength is stored together with the boot state of a pin. When downgrading to a build without this feature, pins with a non-default drive strength will be treated as having the *Default* boot state, and the pin mode selector may show no selection. Re-saving the Hardware page with the older build will fix this.

Drive strength per ESP32 variant
""""""""""""""""""""""""""""""""

All ESP32 variants use the same four-level pad driver, selectable per pin (``gpio_set_drive_capability()`` in ESP-IDF):

.. csv-table::
  :header: "Level", "ESP-IDF constant", "Nominal source current", "Nominal sink current", "Approx. output impedance", "Typical use"
  :widths: 8, 22, 20, 14, 16, 30

  "0", "``GPIO_DRIVE_CAP_0``", "~5 mA", "~3.5 mA", "~84-90 Ω", "Low-EMI signals, very short traces, weak pull-downs"
  "1", "``GPIO_DRIVE_CAP_1``", "~10 mA", "~7 mA", "~75-76 Ω", "Low-speed peripherals, basic status LEDs"
  "2", "``GPIO_DRIVE_CAP_2``", "~20 mA (default for most GPIOs)", "~14 mA", "~27-30 Ω", "General-purpose IO, standard SPI/I2C/UART"
  "3", "``GPIO_DRIVE_CAP_3``", "~40 mA (maximum)", "~28 mA", "~11-12 Ω", "High-speed buses (80 MHz+ SPI, SDIO), USB, capacitive loads"

What differs between chips is the combined current budget of all IO pins, which pins default to the strongest level at reset,
and the voltage of the power domain a pin belongs to.
For all variants the maximum source current is ~40 mA and the maximum sink current is ~28 mA, at the strongest setting.

.. csv-table::
  :header: "Chip", "Combined IO budget", "Pins at 40 mA (level 3) after reset", "Notable exceptions"
  :widths: 12, 12, 30, 46

  "ESP32", "1200 mA", "Flash/PSRAM pins (GPIO6..11, 16..17, depending on variant)", "GPIO34..39 are input-only."
  "ESP32-S2", "1800 mA", "None (all default to ~20 mA)", "GPIO46 is input-only."
  "ESP32-S3", "1500 mA", "GPIO19, GPIO20 (USB D-/D+) and Flash/PSRAM pins (GPIO27..32)", "GPIO47 and GPIO48 run at 1.8 V on variants with 1.8 V PSRAM (R8V)."
  "ESP32-C2", "~730 mA", "None (all exposed GPIOs default to ~20 mA)", "No native USB. Smallest package (QFN24), lowest current budget."
  "ESP32-C3", "~800-1000 mA", "GPIO18, GPIO19 (USB D-/D+)", "Early chip revisions defaulted GPIO2, GPIO3, MTMS and MTDI to ~10 mA."
  "ESP32-C5", "~1000 mA", "GPIO13, GPIO14 (USB D-/D+)", "GPIO16..22 are connected to the flash on WROOM modules."
  "ESP32-C6", "~1000 mA", "GPIO12, GPIO13 (USB D-/D+)", "LP (low-power) GPIOs have the same ratings when powered from VDD3P3."
  "ESP32-C61", "~1000 mA", "GPIO12, GPIO13 (USB D-/D+)", "GPIO14..21 are connected to in-package/module SPI flash/PSRAM on standard variants."
  "ESP32-P4", "~1500+ mA", "GPIO24, GPIO25 (USB Serial/JTAG D-/D+)", "55 GPIOs spread over multiple VDD_IO domains. GPIO39..48 (SDIO/EMAC) can run at 1.8 V or 3.3 V. USB 2.0 HS and MIPI use dedicated PHYs, not GPIO pads. Drive strength ratings are identical on rev1 and rev3, but rev3 can hold the pin state and drive strength during Deep-sleep on all GPIOs (rev1: LP GPIOs only)."
  "ESP32-S31", "~1500+ mA", "USB D-/D+ and SPI flash pins", "QFN80, up to 60 GPIOs. In-package PSRAM has its own 1.8 V supply, so the 3.3 V GPIOs keep their full drive strength."

How to use the drive strength:

* **40 mA is a peak capability, not a continuous load.** Higher drive strength means more parallel driver transistors will be used to control the signal on the GPIO, which changes the output impedance:
  ~85-90 Ω at level 0 (soft edges, low EMI), ~27-30 Ω at level 2 (default) and ~11-12 Ω at level 3 (stiff driver, fast edges).
  The low impedance of level 3 delivers short current bursts to quickly charge or discharge capacitive loads like long traces, high-speed SPI/SDIO/RGB lines or MOSFET gates.
* **A continuous 40 mA load causes problems.** With ~11-12 Ω output impedance, 40 mA drops about 0.45-0.5 V, so a 3.3 V pin will be around 2.8 V
  (Espressif specifies 40 mA at V\ :sub:`OH` ≥ 2.64 V). It also dissipates about 20 mW in the pad itself.
* **Sourcing is stronger than sinking.** The high-side driver can source ~40 mA, but sinking is limited to ~28 mA before the low level is out of specification.
  Sinking 40 mA is not possible: the low level rises far above GND (often > 0.7 V).
  The sink current is roughly 70% of the source current at every level (see the table above), so lowering the drive strength lowers the sink limit as well.
  These are not hard current limits: the ratings are the current at which the low level reaches ~0.5 V (V\ :sub:`OL`) or the high level drops to ~2.64 V (V\ :sub:`OH`).
  A larger load still draws more current, but the voltage of the pin moves further out of specification and the pad heats up.
* **The total package current is limited.** Small chips like the ESP MCU have a lower thermal budget. Driving many pins at 40 mA at the same time will exceed the combined IO budget of the chip.
* **Use a series resistor on fast signals to avoid ringing.** A stiff driver (level 2 or 3) combined with a long wire or trace and fast edges causes overshoot and ringing,
  which can corrupt clock and data signals (SPI, SDIO, I2S etc.). Place a small resistor in series with the signal, as close to the driving pin as possible
  (for a bidirectional line: at the end that drives), to damp this. Typical values are in the range of 22-47 Ω, for a 50 Ω trace roughly the trace impedance minus the output impedance of the pin.
  Lowering the drive strength has a similar effect, and both can be combined. The best value depends on the wiring and the load, so verify with a scope at the receiving end.
  Keep wiring as short as possible; on a breadboard or dev board a resistor close to the receiver (e.g. the display) still rounds off the edges.
* **Rule of thumb:** Use level 3 for fast signals (clocks, SPI, SDIO, RGB) and capacitive loads or long cables.
  Keep continuous DC loads below 10-15 mA per pin: for LEDs, optocouplers or relay coils use a series resistor, or an external transistor/MOSFET, even when the pin is set to level 3.

Pins with a non-default drive strength or voltage:

* **USB pins default to 40 mA.** On chips with a native USB controller, the D- and D+ pins start at level 3 to meet USB signal requirements.
  When these pins are reused for slow signals, they have faster edges and cause more EMI, unless the drive strength is lowered.
* **Flash/PSRAM pins default to a high drive strength** to support clock speeds of 80 MHz and up.
* **Pins in a 1.8 V power domain** (e.g. VDD_SPI on 1.8 V PSRAM variants, or the P4 GPIO39..48 domain when set to 1.8 V) deliver clearly less current than the 3.3 V figures, even at level 3.

.. note::
  The values in these tables are compiled from Espressif datasheets and community sources, and are indicative. Always check the datasheet of the exact chip/module revision you use.
