#include "../PluginStructs/P111_data_struct.h"

#ifdef USES_P111

# include "../ESPEasyCore/ESPEasyRules.h"
# include "../PluginStructs/P111_data_struct.h"
# include "../Helpers/PrintToString.h"
# include "../Helpers/Hardware_SPI.h"

// Needed also here for PlatformIO's library finder as the .h file
// is in a directory which is excluded in the src_filter

# include <MFRC522.h>

P111_data_struct::P111_data_struct(taskIndex_t taskIndex,
                                   int8_t  csPin,
                                   int8_t  rstPin,
                                   int8_t  irqPin)
  : mfrc522(nullptr), _csPin(csPin), _rstPin(rstPin), _irqPin(irqPin), _taskIndex(taskIndex)
{}

P111_data_struct::~P111_data_struct() {
  if (validGpio(_irqPin)) {
    detachInterrupt(digitalPinToInterrupt(_irqPin));
  }

  delete mfrc522;
  mfrc522 = nullptr;
}

bool P111_data_struct::init() {
  delete mfrc522;
  mfrc522 = nullptr;

  # ifdef ESP32
  auto spi_ptr = getSPIBusForTask(_taskIndex);
  if (!spi_ptr) { return false; }
  #endif

  // Instantiate a MFRC522
  mfrc522 = new (std::nothrow) MFRC522(_csPin, _rstPin
                                       # ifdef ESP32
                                       , *spi_ptr
                                       # endif // ifdef ESP32
                                       );

  if (mfrc522 != nullptr) {
    mfrc522->PCD_Init();                                        // Initialize MFRC522 reader
    mfrc522->PCD_WriteRegister(MFRC522::ComIEnReg, 0b10100000); // enable receiver interrupt
    mfrc522->PCD_WriteRegister(MFRC522::DivIEnReg, 0x80);       // Set as CMOS output pin
    initPhase = P111_initPhases::Ready;

    if (validGpio(_irqPin)) {
      pinMode(_irqPin, INPUT);

      attachInterruptArg(
        digitalPinToInterrupt(_irqPin),
        reinterpret_cast<void (*)(void *)>(mfrc522_interrupt),
        this, FALLING);
    }
  }
  return mfrc522 != nullptr;
}

/**
 * read status and tag
 */
uint8_t P111_data_struct::readCardStatus(uint64_t *key,
                                         bool     *removedTag) {
  if (initPhase != P111_initPhases::Ready) { // No read during reset
    return P111_ERROR_RESET_BUSY;
  }

  uint8_t error = P111_NO_ERROR;
  uint8_t uid[] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
  uint8_t uidLength;

  error = readPassiveTargetID(uid, &uidLength);

  switch (error)
  {
    case P111_ERROR_READ: // Read error
    {
      errorCount++;
      removedState = false;

      if (loglevelActiveFor(LOG_LEVEL_ERROR)) {
        String log = F("MFRC522: Read error: ");
        log += errorCount;
        addLogMove(LOG_LEVEL_ERROR, log);
      }
      break;
    }
    case P111_ERROR_NO_TAG: // No tag found

      if (!removedState) {
        removedState = true;
        *removedTag  = true;
        error        = 0; // pass through that removal just once
      }
      errorCount = 0;
      break;
    default:                // Read a tag correctly
      errorCount   = 0;
      removedState = false; // No longer removed
      break;
  }

  if (errorCount > 2) { // if three consecutive read errors, reset MFRC522
    if (!reset(_csPin, _rstPin)) {
      return P111_ERROR_RESET_BUSY;
    }
  }
  uint64_t tmpKey = uid[0];

  for (uint8_t i = 1; i < uidLength && i < sizeof(uid); i++) {
    // FIXME TD-er: 10-byte UID will not fit in an uint64_t
    tmpKey <<= 8;
    tmpKey  += uid[i];
  }
  *key = tmpKey;

  return error;
}

/**
 * Returns last read card (type) name
 */
String P111_data_struct::getCardName() { return mfrc522->PICC_GetTypeName(mfrc522->PICC_GetType(mfrc522->uid.sak)); }

/*********************************************************************************************\
* MFRC522 init
* Procedure when resetPin != -1:
* - pull reset pin low
* - set timer for 100 msec, phase = ResetTimer1
* - exit false
* - plugin_fifty_per_second counts down the timer, when done calls reset() again
* - pull reset pin high
* - set timer for 10 msec, phase = ResetTimer2
* - exit false
* - plugin_fifty_per_second counts down the timer, when done calls reset() again
* - reset initializes the cardreader and checks status
* - phase = Ready
* - exit true, assuming initialization succeeds
\*********************************************************************************************/
bool   P111_data_struct::reset(int8_t csPin,
                               int8_t resetPin) {
  if ((resetPin != -1) &&
      (initPhase == P111_initPhases::Ready)) {
    #ifndef BUILD_NO_DEBUG
    if (loglevelActiveFor(LOG_LEVEL_INFO)) {
      addLogMove(
        LOG_LEVEL_INFO,
        concat(F("MFRC522: Reset on pin: "), resetPin));
    }
    #endif // ifndef BUILD_NO_DEBUG

    return init();

    // FIXME TD-er: Remove the rest of this function.
    pinMode(resetPin, OUTPUT);
    digitalWrite(resetPin, LOW);
    timeToWait = 100;
    initPhase  = P111_initPhases::ResetDelay1; // Start 1st timer
    return false;
  }

  if ((resetPin != -1) &&
      (initPhase == P111_initPhases::ResetDelay1)) {
    digitalWrite(resetPin, HIGH);
    pinMode(resetPin, INPUT_PULLUP);
    timeToWait = 10;                           // Effectively 20 msec
    initPhase  = P111_initPhases::ResetDelay2; // Start 2nd timer
    return false;
  }

  pinMode(csPin, OUTPUT);
  digitalWrite(csPin, LOW);

  mfrc522->PCD_Init(csPin, resetPin);                         // Init MFRC522 module
  mfrc522->PCD_WriteRegister(MFRC522::ComIEnReg, 0b10100000); // enable receiver interrupt
  mfrc522->PCD_WriteRegister(MFRC522::DivIEnReg, 0x80);       // Set as CMOS output pin

  // If you set Antenna Gain to Max it will increase reading distance
  mfrc522->PCD_SetAntennaGain(mfrc522->RxGain_max);

  bool result = mfrc522->PCD_PerformSelfTest(); // perform the test

  if (result) {
    // String log = F("RC522: Found");
    // Get the MFRC522 software version
    uint8_t v = mfrc522->PCD_ReadRegister(mfrc522->VersionReg);

    // When 0x00 or 0xFF is returned, communication probably failed
    if ((v == 0x00) || (v == 0xFF)) {
      addLog(LOG_LEVEL_ERROR, F("MFRC522: Communication failure, is the MFRC522 properly connected?"));
      result = false;
    } else {
      if (loglevelActiveFor(LOG_LEVEL_INFO)) {
        String log = F("MFRC522: Software Version: ");

        if (v == 0x91) {
          log += F(" = v1.0");
        }
        else if (v == 0x92) {
          log += F(" = v2.0");
        }
        else {
          log += F(" (unknown),probably a chinese clone?");
        }

        addLogMove(LOG_LEVEL_INFO, log);
      }
    }
  }

  if ((resetPin != -1) &&
      (initPhase == P111_initPhases::ResetDelay1)) { // Last phase, done
    initPhase = P111_initPhases::Ready;              // Reading can commence again
  }

  return result;
}

/*********************************************************************************************\
* RC522 read tag ID
\*********************************************************************************************/
uint8_t P111_data_struct::readPassiveTargetID(uint8_t *uid,
                                              uint8_t *uidLength) { // needed ? see above (not PN532)
  // Getting ready for Reading PICCs
  if (!mfrc522->PICC_IsNewCardPresent()) {                          // If a new PICC placed to RFID reader continue
    return P111_ERROR_NO_TAG;
  }
  addLog(LOG_LEVEL_INFO, F("MFRC522: New Card Detected"));

  if (!mfrc522->PICC_ReadCardSerial()) { // Since a PICC placed get Serial and continue
    return P111_ERROR_READ;
  }

  // There are Mifare PICCs which have 4 uint8_t or 7 uint8_t UID care if you use 7 uint8_t PICC
  // I think we should assume every PICC as they have 4 uint8_t UID
  // Until we support 7 uint8_t PICCs
  addLog(LOG_LEVEL_INFO, F("MFRC522: Scanned PICC's UID"));

  for (uint8_t i = 0; i < mfrc522->uid.size; i++) { //
    uid[i] = mfrc522->uid.uidByte[i];
  }
  *uidLength = mfrc522->uid.size;


  # ifndef BUILD_NO_DEBUG

  if (loglevelActiveFor(LOG_LEVEL_DEBUG))
  {
    PrintToString p2str;
    mfrc522->PICC_DumpToSerial(&(mfrc522->uid), p2str);

    if (p2str.length()) {
      addLog(LOG_LEVEL_DEBUG, concat(F("MFRC522: "), p2str.get()));
    }
  }
  # endif // ifndef BUILD_NO_DEBUG


  mfrc522->PICC_HaltA(); // Stop reading
  return P111_NO_ERROR;
}

void P111_data_struct::mfrc522_interrupt(P111_data_struct *self)
{
  self->_irq_pin_time_micros = getMicros64();
}

/*********************************************************************************************
 * Handle regular read and reset processing
 ********************************************************************************************/
bool P111_data_struct::plugin_ten_per_second(struct EventStruct *event) { return loop(event); }

bool P111_data_struct::loop(struct EventStruct *event) {
  bool success = false;

  if (mfrc522 == nullptr) { return success; }

  if (((initPhase == P111_initPhases::ResetDelay1) || // Whichever handler comes first
       (initPhase == P111_initPhases::ResetDelay2)) &&
      (timeToWait <= 0)) {
    timeToWait = 0;

    reset(_csPin, _rstPin); // Start next phase
    return success;
  }

  counter++; // This variable replaces a static variable in the original implementation
  const bool ComIrqReg_bits = (mfrc522->PCD_ReadRegister(MFRC522::ComIrqReg) & (1 << 5)) != 0;
  mfrc522->PCD_WriteRegister(MFRC522::ComIrqReg, 0x34);

  if ((counter >= 5) || ComIrqReg_bits) { // Only every 3rd 0.1 second we do a read
    counter = 0;

    uint64_t key        = P111_NO_KEY;
    bool     removedTag = false;
    const uint8_t error = readCardStatus(&key, &removedTag);

    if (error == P111_NO_ERROR) {
# if FEATURE_EXTENDED_TASK_VALUE_TYPES
      const uint64_t old_key = UserVar.getUint64(event->TaskIndex, 0);
# else
      const uint64_t old_key = UserVar.getSensorTypeLong(event->TaskIndex, 0);
# endif // if FEATURE_EXTENDED_TASK_VALUE_TYPES
      bool new_key = false;

      # ifdef P111_USE_REMOVAL

      if (removedTag && (P111_TAG_AUTOREMOVAL == 2)) { // removal detected and enabled
        key = P111_REMOVALVALUE;
      }
      # endif // P111_USE_REMOVAL

      if (old_key != key) {
        if (key != P111_NO_KEY) {
# if FEATURE_EXTENDED_TASK_VALUE_TYPES
          UserVar.setUint64(event->TaskIndex, 0, key);
# else
          UserVar.setSensorTypeLong(event->TaskIndex, 0, key);
# endif // if FEATURE_EXTENDED_TASK_VALUE_TYPES
          new_key = true;

          if (Settings.UseRules)
          {
            // Event values:
            // - Full tag UID
            // - Least significant 32 bit (byte 0 .. 3)
            // - Extra bytes of 7-byte UID (byte 4 .. 6)
            // - Extra bytes of 10-byte UID (byte 7 .. 9)

            // TODO TD-er: No support yet for 10 byte UIDs

            // TD-er: Process event of read key now.
            rulesProcessing(strformat(
                              F("%s#taguid=%s,%s,%s"),
                              getTaskDeviceName(event->TaskIndex).c_str(),
                              formatULLtoHex(key, 1).c_str(),
                              formatToHex(static_cast<uint32_t>(key & 0xFFFFFFFF),       1).c_str(),
                              formatToHex(static_cast<uint32_t>((key >> 32) & 0xFFFFFF), 1).c_str())
                            );
          }


          if (loglevelActiveFor(LOG_LEVEL_INFO) && (key != P111_NO_KEY)) {
            String log = F("MFRC522: ");

            if (new_key) {
              log += F("New Tag: ");
            } else {
              log += F("Old Tag: ");
            }
            log += formatULLtoHex_decimal(key);

            if (!removedTag) {
              log += F(" card: ");
              log += getCardName();
            }
            addLogMove(LOG_LEVEL_INFO, log);
          }

          if (new_key && !removedTag) { // Removal event sent from PLUGIN_TIMER_IN, if any
            sendData(event);
          }
          Scheduler.setPluginTaskTimer(P111_REMOVALTIMEOUT, event->TaskIndex, event->Par1);
          success = true;
        } 
        if (removedTag && Settings.UseRules) {
          // TD-er: Process event of read key now.
          rulesProcessing(concat(
                            getTaskDeviceName(event->TaskIndex),
                            F("#tagremoved")));
        }
      }
    }
  }
  return success;
}

/*********************************************************************************************
 * Handle timers instead of using delay()
 ********************************************************************************************/
bool P111_data_struct::plugin_fifty_per_second(struct EventStruct *event) {
  if ((initPhase == P111_initPhases::ResetDelay1) ||
      (initPhase == P111_initPhases::ResetDelay2)) {
    timeToWait -= 20; // milliseconds

    // String log = F("MFRC522: remaining wait: ");
    // log += timeToWait;
    // addLogMove(LOG_LEVEL_INFO, log);

    if (initPhase == P111_initPhases::ResetDelay1) { // Only handle ResetDelay1 here, as ResetDelay2 phase might be too much for 50/s
      if (timeToWait <= 0) {
        timeToWait = 0;

        reset(_csPin, _rstPin); // Start next phase
      }
    }
  }

  // TODO TD-er: We don't use the timestamp, would a simple boolean flag also be enough?
  if (_irq_pin_time_micros > _last_served_irq_pin_time_micros) {
    _last_served_irq_pin_time_micros = _irq_pin_time_micros;

    // addLog(LOG_LEVEL_INFO, F("P111: acting on interrupt"));
    loop(event);
  }

  return true;
}

String P111_data_struct::PCD_getVersion(uint8_t& v) {
  v = 0xFF;

  if (mfrc522) {
    v = mfrc522->PCD_ReadRegister(MFRC522::VersionReg);

    if ((v != 0xFF) && (v != 0)) {
      // Human readable version.
      String res = concat(formatToHex(v, 2), F(" = "));

      switch (v)
      {
        case 0xb2:
          res += F("FM17522_1");
          break;
        case 0x88:
          res += F("FM17522");
          break;
        case 0x89:
          res += F("FM17522E");
          break;
        case 0x90:
          res += F("v0.0");
          break;
        case 0x91:
          res += F("v1.0");
          break;
        case 0x92:
          res += F("v2.0");
          break;
        case 0x12:
          res += F("counterfeit chip");
          break;
        default:
          res += F("(unknown)");
          break;
      }
      return res;
    }
  }
  return EMPTY_STRING;
}

#endif // ifdef USES_P111
