/*
 * SNES Gamepad 002 for Seeed Studio XIAO nRF52840
 * Revision 0004, February 5, 2025
 *
 * The pin arrays below use Arduino indices. D10 controls sleep and wake.
 * See CHANGELOG.md for version differences.
 */

#include <bluefruit.h>

// Nordic includes for System OFF
extern "C"
{
  #include "nrf_soc.h"
  #include "nrf_gpio.h"
}

//--------------------------------------------------------------------
// BLE Services
//--------------------------------------------------------------------
BLEDis bledis;
BLEHidGamepad blegamepad; // HID Gamepad/Joystick

//--------------------------------------------------------------------
// Gamepad HID Report
//--------------------------------------------------------------------
hid_gamepad_report_t gp = { 0 };

//--------------------------------------------------------------------
// Pin Definitions
//--------------------------------------------------------------------
// 4 DPAD pins (Up, Right, Down, Left)
static const uint8_t dpadPins[4] = { 5, 1, 3, 2 };

// 8 Button pins
static const uint8_t buttonPins[8] = { 0, 4, 6, 7, 8, 9, 19, 20 };

// Sleep pin (only pin that can wake from deep sleep)
static const uint8_t SLEEP_PIN = 10;

//--------------------------------------------------------------------
// Global Variables
//--------------------------------------------------------------------
// 10-minute auto-shutoff (when connected)
const unsigned long SLEEP_TIMEOUT_MS = 10UL * 60UL * 1000UL;
unsigned long lastPressTime = 0;

// 1-minute auto-shutoff if not paired (advertising timeout)
unsigned long advertisingStartTime = 0;

//--------------------------------------------------------------------
// Forward Declarations
//--------------------------------------------------------------------
void startAdv(void);
void handleSleepCheck();
void goToDeepSleep();

//--------------------------------------------------------------------
// Fast Pin Read for nRF52840
// Using the g_ADigitalPinMap[] from the nRF52 Arduino core
//--------------------------------------------------------------------
extern "C" {
  extern const uint32_t g_ADigitalPinMap[];
}

bool fastPinRead(uint8_t pin)
{
  uint32_t nrfPin = g_ADigitalPinMap[pin];
  if (nrfPin < 32) {
    // Port 0
    return ((NRF_P0->IN & (1 << nrfPin)) == 0);
  } else {
    // Port 1
    uint32_t pinInPort1 = nrfPin - 32;
    return ((NRF_P1->IN & (1 << pinInPort1)) == 0);
  }
}

#define READ_PIN(pin) fastPinRead(pin)

//--------------------------------------------------------------------
// Setup
//--------------------------------------------------------------------
void setup()
{
  Serial.begin(115200);
  delay(200);
  Serial.println("Starting BLE HID Gamepad with DPAD & Sleep Pin 10");

  // 1) Initialize BLE stack
  Bluefruit.begin();
  Bluefruit.setTxPower(8);   // Set the transmit power (0, 4, or 8 dBm typically)
  Bluefruit.setName("SNES Gamepad 002"); // Optionally set a custom name

  // 2) Setup Device Info Service
  bledis.setManufacturer("DIY");
  bledis.setModel("SNES BLE via Seeed Studio XIAO nRF52840");
  bledis.setHardwareRev("0xC1A0:0x0C10");  // Hardware revision string
  bledis.setSerialNum("SNES-002");          // Your unique identifier here
  bledis.begin();

  // 3) Begin BLE HID Gamepad
  blegamepad.begin();

  // 4) Start advertising
  startAdv();
  advertisingStartTime = millis(); // Record the time when advertising started

  // 5) Configure DPAD & Button pins as INPUT_PULLUP
  for (uint8_t i = 0; i < 4; i++) {
    pinMode(dpadPins[i], INPUT_PULLUP);
  }
  for (uint8_t i = 0; i < 8; i++) {
    pinMode(buttonPins[i], INPUT_PULLUP);
  }

  // 6) Sleep pin as INPUT_PULLUP
  pinMode(SLEEP_PIN, INPUT_PULLUP);

  // Record initial time for button press inactivity
  lastPressTime = millis();

  // 7) Initialize the gamepad report to neutral
  gp.x       = 0;
  gp.y       = 0;
  gp.z       = 0;
  gp.rz      = 0;
  gp.rx      = 0;
  gp.ry      = 0;
  gp.hat     = GAMEPAD_HAT_CENTERED;
  gp.buttons = 0;
}

//--------------------------------------------------------------------
// Main Loop
//--------------------------------------------------------------------
void loop()
{
  // If not connected, check advertising timeout (1 minute)
  if (!Bluefruit.connected()) {
    handleSleepCheck();
    return;
  }

  // --- Read DPAD pins (Up, Right, Down, Left) ---
  bool up    = READ_PIN(dpadPins[0]);
  bool right = READ_PIN(dpadPins[1]);
  bool down  = READ_PIN(dpadPins[2]);
  bool left  = READ_PIN(dpadPins[3]);

  // Determine hat direction (including diagonals)
  uint8_t hatDir = GAMEPAD_HAT_CENTERED;
  if      (up && right)  hatDir = GAMEPAD_HAT_UP_RIGHT;
  else if (up && left)   hatDir = GAMEPAD_HAT_UP_LEFT;
  else if (down && right)hatDir = GAMEPAD_HAT_DOWN_RIGHT;
  else if (down && left) hatDir = GAMEPAD_HAT_DOWN_LEFT;
  else if (up)           hatDir = GAMEPAD_HAT_UP;
  else if (right)        hatDir = GAMEPAD_HAT_RIGHT;
  else if (down)         hatDir = GAMEPAD_HAT_DOWN;
  else if (left)         hatDir = GAMEPAD_HAT_LEFT;

  // --- Read Button pins (8 total) ---
  uint32_t buttonMask = 0;
  for (uint8_t i = 0; i < 8; i++) {
    if (READ_PIN(buttonPins[i])) {
      buttonMask |= (1 << i);
      // If pressed, update lastPressTime
      lastPressTime = millis();
    }
  }

  // Send BLE report only on change
  static uint32_t lastButtonState = 0;
  static uint8_t lastHatDir = GAMEPAD_HAT_CENTERED;
  if (buttonMask != lastButtonState || hatDir != lastHatDir) {
    lastButtonState = buttonMask;
    lastHatDir      = hatDir;

    gp.hat     = hatDir;
    gp.buttons = buttonMask;
    blegamepad.report(&gp);
  }

  // --- Check sleep pin using digitalRead() ---
  if (digitalRead(SLEEP_PIN) == LOW) {
    Serial.println("Sleep pin pressed -> Going to deep sleep");
    delay(100);  // Debounce
    goToDeepSleep();
  }

  // Check inactivity or advertising timeout
  handleSleepCheck();
}

//--------------------------------------------------------------------
// Check inactivity -> auto-sleep
// If not connected: if advertising timeout (1 minute) exceeded, sleep.
// If connected: if no button press for 10 minutes, sleep.
 //--------------------------------------------------------------------
void handleSleepCheck()
{
  unsigned long now = millis();
  if (!Bluefruit.connected()) {
    if (now - advertisingStartTime >= 60000) {  // 1 minute = 60,000 ms
      Serial.println("Not paired for 1 minute -> Going to deep sleep");
      delay(50);
      goToDeepSleep();
    }
  } else {
    if ((now - lastPressTime) >= SLEEP_TIMEOUT_MS) {
      Serial.println("No button press for 10 minutes -> Going to deep sleep");
      delay(50);
      goToDeepSleep();
    }
  }
}

//--------------------------------------------------------------------
// Configure pin sense on SLEEP_PIN only, enter System OFF
//--------------------------------------------------------------------
void goToDeepSleep()
{
  Serial.println("Entering deep sleep (System OFF)...");

  // Wait for SLEEP_PIN to be released if currently LOW
  if (digitalRead(SLEEP_PIN) == LOW) {
    Serial.println("Waiting for sleep pin to be released...");
    while (digitalRead(SLEEP_PIN) == LOW) {
      delay(10);
    }
    delay(50);
  }

  // Only SLEEP_PIN can wake from System OFF
  uint32_t p = digitalPinToPinName(SLEEP_PIN);
  nrf_gpio_cfg_sense_input(p, NRF_GPIO_PIN_PULLUP, NRF_GPIO_PIN_SENSE_LOW);

  sd_power_system_off();
  // Device resets on wake => runs setup() again.
}

//--------------------------------------------------------------------
// Start BLE advertising
//--------------------------------------------------------------------
void startAdv(void)
{
  Bluefruit.Advertising.clearData();
  Bluefruit.Advertising.addFlags(BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE);
  Bluefruit.Advertising.addTxPower();
  Bluefruit.Advertising.addAppearance(BLE_APPEARANCE_HID_GAMEPAD);
  Bluefruit.Advertising.addService(blegamepad);
  Bluefruit.Advertising.addName();

  Bluefruit.Advertising.restartOnDisconnect(true);
  Bluefruit.Advertising.setInterval(32, 244);
  Bluefruit.Advertising.setFastTimeout(30);
  Bluefruit.Advertising.start(0);

  Serial.println("BLE Advertising started!");
}
