#include <WiFi.h>
#include <FirebaseESP32.h>
#include "secrets.h"

// ─────────────────────────────────────────
//  Pin Definitions — ALL ADC1 for FSR
// ─────────────────────────────────────────
//  SEAT A1
#define FSR1_PIN  32    // G32 — ADC1 ✓
#define LED1_PIN  13    // G13 — GPIO

//  SEAT A2
#define FSR2_PIN  33    // G33 — ADC1 ✓
#define LED2_PIN  27    // G27 — GPIO

//  SEAT A3
#define FSR3_PIN  34    // G34 — ADC1 ✓ (INPUT ONLY pin)
#define LED3_PIN  14    // G14 — GPIO

//  SEAT A4 — NEW
#define FSR4_PIN  35    // G35 — ADC1 ✓ (INPUT ONLY pin)
#define LED4_PIN  25    // Changed from 12 since 12 is a boot pin
// #define LED4_PIN  12    // G12 — GPIO

// ─────────────────────────────────────────
//  Threshold — above this = occupied
// ─────────────────────────────────────────
#define THRESHOLD 500

// ─────────────────────────────────────────
//  Firebase Objects
// ─────────────────────────────────────────
FirebaseData   fbData;
FirebaseConfig fbConfig;
FirebaseAuth   fbAuth;

// ─────────────────────────────────────────
//  State Tracking — -1 forces first upload
// ─────────────────────────────────────────
int lastState_A1 = -1;
int lastState_A2 = -1;
int lastState_A3 = -1;
int lastState_A4 = -1;

bool wifiConnected = false;

// ─────────────────────────────────────────
//  Helpers
// ─────────────────────────────────────────
void printLine() {
  Serial.println("================================================");
}

void printSeatStatus(String seat, int fsrValue, int state, String ledPin) {
  Serial.print("  ");
  Serial.print(seat);
  Serial.print(" | FSR: ");
  if      (fsrValue < 10)   Serial.print("   ");
  else if (fsrValue < 100)  Serial.print("  ");
  else if (fsrValue < 1000) Serial.print(" ");
  Serial.print(fsrValue);
  Serial.print("  |  ");
  Serial.print(state == 1 ? "Status: OCCUPIED  " : "Status: VACANT    ");
  Serial.print("|  LED (");
  Serial.print(ledPin);
  Serial.print("): ");
  Serial.println(state == 1 ? "ON " : "OFF");
}

// ─────────────────────────────────────────
//  WiFi Connect — 10 second timeout
// ─────────────────────────────────────────
void connectWiFi() {
  printLine();
  Serial.println("  WIFI CONNECTING...");
  Serial.print("  Network  : ");
  Serial.println(WIFI_SSID);
  Serial.print("  Progress : ");

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    wifiConnected = true;
    Serial.println("  Result   : ✓ CONNECTED");
    Serial.print("  IP Addr  : ");
    Serial.println(WiFi.localIP());
    Serial.print("  Signal   : ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
  } else {
    wifiConnected = false;
    Serial.println("  Result   : ✗ FAILED (timeout 10s)");
    Serial.println("  Note     : FSR sensors still work locally");
    Serial.println("             Firebase updates disabled");
  }
  printLine();
}

// ─────────────────────────────────────────
//  Firebase Send — only called on change
// ─────────────────────────────────────────
void sendToFirebase(String path, int state, String seatName) {
  if (!wifiConnected || WiFi.status() != WL_CONNECTED) {
    Serial.println("  Firebase : ✗ WiFi not connected");
    return;
  }

  bool success = Firebase.setInt(fbData, path, state);

  if (success) {
    Serial.print("  Firebase : ✓ ");
    Serial.print(path);
    Serial.print(" = ");
    Serial.println(state);
  } else {
    Serial.print("  Firebase : ✗ Error (");
    Serial.print(seatName);
    Serial.print(") — ");
    Serial.println(fbData.errorReason());
  }
}

// ─────────────────────────────────────────
//  SETUP
// ─────────────────────────────────────────
void setup() {
  Serial.begin(115200);
  delay(500);

  printLine();
  Serial.println("  ESP32 FSR SEAT OCCUPANCY SYSTEM");
  Serial.println("  Seats  : A1 + A2 + A3 + A4");
  Serial.println("  Board  : ESP32 + Expansion Board");
  printLine();

  // Pin setup — LEDs only (FSR pins are input, no pinMode needed)
  pinMode(LED1_PIN, OUTPUT);  digitalWrite(LED1_PIN, LOW);
  pinMode(LED2_PIN, OUTPUT);  digitalWrite(LED2_PIN, LOW);
  pinMode(LED3_PIN, OUTPUT);  digitalWrite(LED3_PIN, LOW);
  pinMode(LED4_PIN, OUTPUT);  digitalWrite(LED4_PIN, LOW);

  // Pin assignments info
  Serial.println("  PIN ASSIGNMENTS");
  Serial.println("  FSR1 → G32 (ADC1)  LED1 → G13 (GPIO)  [Seat A1]");
  Serial.println("  FSR2 → G33 (ADC1)  LED2 → G27 (GPIO)  [Seat A2]");
  Serial.println("  FSR3 → G34 (ADC1)  LED3 → G14 (GPIO)  [Seat A3]");
  Serial.println("  FSR4 → G35 (ADC1)  LED4 → G25 (GPIO)  [Seat A4]");
  printLine();

  // LED startup test — all 4 blink together
  Serial.println("  LED STARTUP TEST — all 4 ON then OFF");
  digitalWrite(LED1_PIN, HIGH);
  digitalWrite(LED2_PIN, HIGH);
  digitalWrite(LED3_PIN, HIGH);
  digitalWrite(LED4_PIN, HIGH);
  delay(600);
  digitalWrite(LED1_PIN, LOW);
  digitalWrite(LED2_PIN, LOW);
  digitalWrite(LED3_PIN, LOW);
  digitalWrite(LED4_PIN, LOW);
  Serial.println("  LED1 (G13) → ON → OFF  ✓");
  Serial.println("  LED2 (G27) → ON → OFF  ✓");
  Serial.println("  LED3 (G14) → ON → OFF  ✓");
  Serial.println("  LED4 (G25) → ON → OFF  ✓");
  printLine();

  // WiFi
  connectWiFi();

  // Firebase
  if (wifiConnected) {
    fbConfig.host = FIREBASE_HOST;
    fbConfig.signer.tokens.legacy_token = FIREBASE_AUTH;
    fbAuth.user.email    = "";
    fbAuth.user.password = "";
    Firebase.begin(&fbConfig, &fbAuth);
    Firebase.reconnectWiFi(true);
    Serial.println("  Firebase : ✓ Initialized");
    Serial.print("  DB Host  : ");
    Serial.println(FIREBASE_HOST);
    Serial.println("  Paths    : /seats/A1/state");
    Serial.println("             /seats/A2/state");
    Serial.println("             /seats/A3/state");
    Serial.println("             /seats/A4/state");
    printLine();
  }

  Serial.println("  MONITORING STARTED — reading every 300ms");
  Serial.println("  Press any FSR to test");
  printLine();
  Serial.println("  SEAT  | FSR VALUE  |  STATUS    |  LED");
  printLine();
}

// ─────────────────────────────────────────
//  LOOP
// ─────────────────────────────────────────
void loop() {

  // ── READ ALL 4 SENSORS ────────────────
  int fsr1Value = analogRead(FSR1_PIN);  // G32
  int fsr2Value = analogRead(FSR2_PIN);  // G33
  int fsr3Value = analogRead(FSR3_PIN);  // G34
  int fsr4Value = analogRead(FSR4_PIN);  // G35

  // ── DETERMINE STATES ──────────────────
  int stateA1 = (fsr1Value > THRESHOLD) ? 1 : 0;
  int stateA2 = (fsr2Value > THRESHOLD) ? 1 : 0;
  int stateA3 = (fsr3Value > THRESHOLD) ? 1 : 0;
  int stateA4 = (fsr4Value > THRESHOLD) ? 1 : 0;

  // ── LED CONTROL ───────────────────────
  digitalWrite(LED1_PIN, stateA1);  // G13
  digitalWrite(LED2_PIN, stateA2);  // G27
  digitalWrite(LED3_PIN, stateA3);  // G14
  digitalWrite(LED4_PIN, stateA4);  // G12

  // ── SERIAL OUTPUT ─────────────────────
  printSeatStatus("A1", fsr1Value, stateA1, "G13");
  printSeatStatus("A2", fsr2Value, stateA2, "G27");
  printSeatStatus("A3", fsr3Value, stateA3, "G14");
  printSeatStatus("A4", fsr4Value, stateA4, "G12");
  Serial.println();

  // ── FIREBASE — update only on change ──

  // A1
  if (stateA1 != lastState_A1) {
    Serial.println("  >> A1 STATE CHANGED");
    sendToFirebase("/seats/A1/state", stateA1, "A1");
    lastState_A1 = stateA1;
    Serial.println();
  }

  // A2
  if (stateA2 != lastState_A2) {
    Serial.println("  >> A2 STATE CHANGED");
    sendToFirebase("/seats/A2/state", stateA2, "A2");
    lastState_A2 = stateA2;
    Serial.println();
  }

  // A3
  if (stateA3 != lastState_A3) {
    Serial.println("  >> A3 STATE CHANGED");
    sendToFirebase("/seats/A3/state", stateA3, "A3");
    lastState_A3 = stateA3;
    Serial.println();
  }

  // A4
  if (stateA4 != lastState_A4) {
    Serial.println("  >> A4 STATE CHANGED");
    sendToFirebase("/seats/A4/state", stateA4, "A4");
    lastState_A4 = stateA4;
    Serial.println();
  }

  delay(300);
}
