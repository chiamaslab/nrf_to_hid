/*
 * SNES Gamepad 002 for Seeed Studio XIAO nRF52840
 * Revision 003, January 30, 2025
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
// 10-minute auto-shutoff
const unsigned long SLEEP_TIMEOUT_MS = 10UL * 60UL * 1000UL;
unsigned long lastPressTime = 0;

//--------------------------------------------------------------------
// Forward Declarations
//--------------------------------------------------------------------
void startAdv(void);
void handleSleepCheck();
void goToDeepSleep();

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
  bledis.begin();

  // 3) Begin BLE HID Gamepad
  blegamepad.begin();

  // 4) Start advertising
  startAdv();

  // 5) Configure pins as INPUT_PULLUP
  for (uint8_t i = 0; i < 4; i++) {
    pinMode(dpadPins[i], INPUT_PULLUP);
  }
  for (uint8_t i = 0; i < 8; i++) {
    pinMode(buttonPins[i], INPUT_PULLUP);
  }

  pinMode(SLEEP_PIN, INPUT_PULLUP);

  // Record initial time
  lastPressTime = millis();

  // 6) Initialize the gamepad report to neutral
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
  // If not connected, just check for sleep
  if (!Bluefruit.connected()) {
    handleSleepCheck();
    return;
  }

  // --- Read DPAD pins (Up, Right, Down, Left) ---
  bool up    = (digitalRead(dpadPins[0]) == LOW);
  bool right = (digitalRead(dpadPins[1]) == LOW);
  bool down  = (digitalRead(dpadPins[2]) == LOW);
  bool left  = (digitalRead(dpadPins[3]) == LOW);

  // If any DPAD direction is pressed, update lastPressTime
  if (up || right || down || left) {
    lastPressTime = millis();
  }

  // Determine hat direction (including diagonals):
  uint8_t hatDir = GAMEPAD_HAT_CENTERED;

  if (up && right) {
    hatDir = GAMEPAD_HAT_UP_RIGHT;
  }
  else if (up && left) {
    hatDir = GAMEPAD_HAT_UP_LEFT;
  }
  else if (down && right) {
    hatDir = GAMEPAD_HAT_DOWN_RIGHT;
  }
  else if (down && left) {
    hatDir = GAMEPAD_HAT_DOWN_LEFT;
  }
  else if (up) {
    hatDir = GAMEPAD_HAT_UP;
  }
  else if (right) {
    hatDir = GAMEPAD_HAT_RIGHT;
  }
  else if (down) {
    hatDir = GAMEPAD_HAT_DOWN;
  }
  else if (left) {
    hatDir = GAMEPAD_HAT_LEFT;
  }
  // else remain CENTERED

  // --- Read Button pins (8 total) ---
  uint32_t buttonMask = 0;
  for (uint8_t i = 0; i < 8; i++)
  {
    if (digitalRead(buttonPins[i]) == LOW) {
      buttonMask |= (1 << i);
      // If pressed, update lastPressTime
      lastPressTime = millis();
    }
  }

  // Update the gamepad report: DPAD + Buttons
  gp.hat     = hatDir;
  gp.buttons = buttonMask;
  blegamepad.report(&gp);

  // --- Check sleep pin ---
  if (digitalRead(SLEEP_PIN) == LOW) {
    Serial.println("Sleep pin pressed -> Going to deep sleep");
    delay(50);  // short debounce
    goToDeepSleep();
  }

  // Check inactivity -> auto-sleep
  handleSleepCheck();

  // Small delay
  //delay(20);  //no delay - removed January 30, 2025
}

//--------------------------------------------------------------------
// Check inactivity -> 10 minutes => deep sleep
//--------------------------------------------------------------------
void handleSleepCheck()
{
  unsigned long now = millis();
  if ((now - lastPressTime) >= SLEEP_TIMEOUT_MS) {
    Serial.println("No button press for 10 minutes -> Going to deep sleep");
    delay(50);
    goToDeepSleep();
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
