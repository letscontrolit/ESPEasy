WiFi Closed Source Binary Blobs
*******************************

Espressif has not released the source code for WiFi.
Meaning there are some pre compiled binary black boxes you can link in and use.
However it is mostly unclear what the differences are per release.  Especially for ESP8266.

Which blobs are in which ESP8266 SDK version
============================================

Version 2.8.0 is not an official version, it is a stripped down version used by ESPEasy only.
This is based on the stripped down version made by Tasmota.

 ============================== ========= ========= ========= ====================== ================ 
  **Blob**                      **2.7.4** **2.8.0** **3.1.2** **Reports itself as**  **PHY version**
 ============================== ========= ========= ========= ====================== ================ 
  SDK221                            ✓         ✓         ✓       2.2.1(cfd48f3)         1136           
  SDK3 (pre-3.0, June 2018)         ✓         ✓         X       3.0.0-dev(c0f7b44)     1136           
  SDK22x_190313                     ✓         ✓         ✓       2.2.2-dev(c0eb301)     1136           
  **SDK22x_190703** (default)       ✓         ✓         ✓       2.2.2-dev(38a443e)     1145           
  SDK22x_191024                     ✓         ✓         ✓       2.2.2-dev(5ab15d1)     1152           
  SDK22x_191105                     ✓         ✓         ✓       2.2.2-dev(bb83b9b)     1152           
  SDK22x_191122                     ✓         ✓         ✓       2.2.2-dev(a58da79)     1155           
  SDK305                            X         X         ✓       3.0.5(b29dcd3)         1156           
 ============================== ========= ========= ========= ====================== ================ 

.. note:: **3.1.2:** the shared blobs differ only in ``libmain`` and ``libwpa2``. The patch script there adds a symbol, and fixes a double free and a memory leak in WPA2-Enterprise.


Functional differences
======================

Size is the library code total compared with 190703. 
The effect on a real build will be smaller.

 ================= ======================= ============================================================================================================================== ============ 
  **Blob**         **Radio (PHY) library** **What changes**                                                                                                                 **Size**  
 ================= ======================= ============================================================================================================================== ============ 
  SDK221             Old                     Oldest baseline; no EAPOL (WPA handshake) resend in AP mode                                                                    -1.6 kB    
  SDK3 (pre-3.0)     Same as 221             Adds sleep level and listen interval; Arduino labels it "known issues"                                                         -0.2 kB    
  190313             Same as 221             EAPOL resend; fixes for 11b-only APs, hidden SSIDs and CCMP; receiving AMPDU disabled; ESP-NOW broadcast                       -0.4 kB    
  **190703**         1145                    Fixes a crash on fake beacons and a scan memory leak in AP+STA; random auth sequence number; LDPC AP support; WME info off     0          
  191024             Oct 2019 build          Greenfield off; `system_restore` keeps the MAC; fixes a flash-cache crash                                                      +1.6 kB    
  191105             Same as 191024          Only fixes a crash on corrupt flash parameters                                                                                 +1.7 kB    
  191122             1155                    New radio library; SmartConfig broadcast                                                                                       +3.1 kB    
  SDK305             1156 or later           See below                                                                                                                      +8 kB      
 ================= ======================= ============================================================================================================================== ============ 

.. note:: From 190313 to 191122, the ``pp``, ``wpa``, ``wpa2``, ``wps``, ``espnow`` and ``crypto`` libraries are identical. After 190703, the differences are therefore mainly the radio library, plus small `libmain` and `libnet80211` fixes.


SDK305 adds
-----------

- Working ``listenInterval`` in ``setSleepMode()``; the 2.2.x blobs ignore it.
- Fast connect, and WME info switched back on for some APs.
- A fix for hanging WiFi transmissions, plus 11b-only AP and AP-mode memory leak fixes.
- WPA2-Enterprise vulnerability fixes.
- Flash parameters that are better protected against power loss.

Arduino 3.1.2 labels it "experimental".


What changed
============

1136 → 1145 (190703)
--------------------

* Channel changes start the radio PLL from the last working setting instead of a fixed one.
* Many read-modify-write register updates became single writes, so radio setup and wake-up take fewer steps.
* It adds a channel 14 filter and power mode, but none of the main SDK libraries I checked in 190703, 191122 and 305 turn it on.

1145 → 1152 (191024/191105)
---------------------------

* **Wake-up was redesigned.** In sleep modes 1 and 2, 190703 only switches the radio back on. 1152 runs a new `phy_wakeup_rf()`, which restarts the radio and recalibrates the PLL.
* **PLL lock check:** if low and high channels end up with the same tuning value, it goes back to a fixed starting point.

1152 → 1155 (191122)
--------------------

* **Wake-up now also restores** the PLL tuning, the exact channel frequency and two receiver tuning values (`vga_lna_dcap`). 1152 restores none of these.
* Transmit power limits are tracked more precisely. Arduino limits the setting to 0–20.5 dBm, so you probably won't notice.
* Otherwise it is very close to 190703: 160 of the 195 shared functions are identical.

1155 → 1156 (SDK305)
--------------------

* Receiver calibration adjusts its test signal if it is too strong or too weak, instead of using one fixed level.
* Changing channel while the radio sleeps is refused with an error message.
* Supply voltage and ADC readings switch on the required radio clocks first.
* It uses about 120 bytes less static RAM.


Field experience
================

* **191024 and 191105:** a `Tasmota tester <https://github.com/esp8266/Arduino/pull/6724>`_ found them really bad at weak signal, across several routers and boards, while 190703 stayed connected. Arduino then made 190703 the default in `2.6.2 <https://github.com/esp8266/Arduino/releases/tag/2.6.2>`_.
* **191122:** Used in ESPEasy several times
* **190313:** this was ESPEasy's "Alt. WiFi" blob from November 2022, but no current `.ini` file uses it.


Likely cause of the weak-signal reports
---------------------------------------

The missing restore step in 1152 fits the Tasmota reports about 191024/191105. 
After waking, the receiver could be slightly mistuned, which would show up first at weak signal. 
Espressif added exactly those restores in the next version.

.. note:: This is **a hypothesis, not proof**. 

Conclusing, based on all of the above:

- **190703:** still a sound default, with the simplest wake-up.
- **191122:** strong alternative, since it fixes the incomplete wake-up and adds the PLL check.
- **191024/191105:** avoid; there is now a plausible technical reason too.
- **SDK305:** the best receiver calibration on paper, so might be worth testing on boards with poor reception.

Sources
=======

* `Arduino PR #6724 <https://github.com/esp8266/Arduino/pull/6724>`_
* `issue #6866 <https://github.com/esp8266/Arduino/issues/6866>`_
* `PR #8736 <https://github.com/esp8266/Arduino/pull/8736>`_
* `Arduino 2.6.2 release <https://github.com/esp8266/Arduino/releases/tag/2.6.2>`_
* `Espressif NONOS SDK releases <https://github.com/espressif/ESP8266_NONOS_SDK/releases>`_

