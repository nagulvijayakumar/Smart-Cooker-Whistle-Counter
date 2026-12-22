/*
  Smart Cooker Whistle Counter - Arduino Uno side (no LCD, analog sound sensor)

  PIN OUT
    SW-420 vibration   VCC -> 5V    GND -> GND    DO -> D2
    HW-484 sound       +   -> 5V    G   -> GND    A0 -> A0     (D0 not used)
    SG90 servo         brown -> GND   red -> 5V   orange (signal) -> D9
    Link to ESP32      D11 (Arduino TX) -> level shifter HV1 ... LV1 -> ESP32 RX2
                       ESP32 TX2 -> level shifter LV2 ... HV2 -> D10 (Arduino RX)
                       level shifter HV -> 5V, LV -> ESP32 3V3, GND -> common GND

  A whistle counts when BOTH sensors are active together for a short time:
    - vibration: the SW-420 digital output changes from its resting level
    - sound:     the loudness measured on the analog pin is above SOUND_THRESHOLD (100)
  When the count reaches the target, the servo turns the knob to OFF.

  Open the Serial Monitor at 115200 baud to see the live sensor values.

  Messages from ESP32 (one per line):  T:3  new target | R  reset | ?  report status
  Messages to ESP32 (one per line):    C:2  whistles counted | S:0  stove OFF | S:1  stove ON

  Libraries: Servo and SoftwareSerial are already included with the Arduino IDE.
*/

#include <Servo.h>
#include <SoftwareSerial.h>

// ---------------- Pins ----------------
const uint8_t VIB_PIN   = 2;    // SW-420 digital output
const uint8_t SOUND_PIN = A0;   // HW-484 analog output
const uint8_t SERVO_PIN = 9;
const uint8_t ESP_RX    = 10;   // receives from ESP32
const uint8_t ESP_TX    = 11;   // sends to ESP32

// ---------------- Settings you may change ----------------
const int SERVO_ON_ANGLE  = 0;            // knob position for stove ON
const int SERVO_OFF_ANGLE = 90;           // knob position for stove OFF
const int SOUND_THRESHOLD = 60;          // sound loudness (0-1023) above this counts as a whistle sound
const unsigned long SAMPLE_MS         = 20;     // sound is measured over this window each round
const unsigned long HOLD_MS           = 150;    // keeps a flickering sensor "active" for this long
const unsigned long MIN_BOTH_MS       = 300;    // both sensors must be active this long to count
const unsigned long BURST_END_MS      = 2000;   // silence this long ends a whistle
const unsigned long COUNT_COOLDOWN_MS = 5000;   // minimum time between two counts
const unsigned long PRINT_MS          = 250;    // how often the Serial Monitor line is printed

// ---------------- Variables ----------------
Servo servo;
SoftwareSerial espSerial(ESP_RX, ESP_TX);

int  targetCount  = 3;
int  whistleCount = 0;
bool stoveOn      = true;

int  vibIdle = LOW;                                 // resting level of the vibration sensor (found at start-up)
bool vibHit = false;                                // vibration seen during the last sample window
int  soundLevel = 0;                                // loudness in the last sample window
int  soundPeak  = 0;                                // loudest value since the last printed line
unsigned long vibLast = 0, soundLast = 0;           // last time each sensor was active
unsigned long burstStart = 0, lastBothOn = 0, lastCountAt = 0;
bool burstCounted = false;
unsigned long servoDetachAt = 0;
unsigned long lastPrint = 0;
String line = "";

// ---------------- Helpers ----------------
void sendEsp(const String &msg) {
  espSerial.print(msg);
  espSerial.print('\n');
}

void sendStatus() {
  sendEsp("C:" + String(whistleCount));
  sendEsp(stoveOn ? "S:1" : "S:0");
}

void moveServo(int angle) {
  if (!servo.attached()) servo.attach(SERVO_PIN);
  servo.write(angle);
  servoDetachAt = millis() + 800;     // switch the servo off after it has moved
}

void calibrateVibration() {           // keep the phone still and silent during this 1 second
  int highs = 0;
  for (int i = 0; i < 50; i++) {
    highs += digitalRead(VIB_PIN);
    delay(20);
  }
  vibIdle = (highs > 25) ? HIGH : LOW;
  Serial.print("Vibration resting level = "); Serial.println(vibIdle);
}

// measures the sound loudness (highest minus lowest reading) and watches the vibration pin
void sampleSensors() {
  int mn = 1023, mx = 0;
  unsigned long start = millis();
  while (millis() - start < SAMPLE_MS) {
    int v = analogRead(SOUND_PIN);
    if (v < mn) mn = v;
    if (v > mx) mx = v;
    if (digitalRead(VIB_PIN) != vibIdle) vibHit = true;
  }
  soundLevel = mx - mn;
  if (soundLevel > soundPeak) soundPeak = soundLevel;
}

void stopStove() {
  stoveOn = false;
  moveServo(SERVO_OFF_ANGLE);
  sendEsp("S:0");
  Serial.println(">>> Target reached: stove OFF");
}

void resetSystem() {
  whistleCount = 0;
  stoveOn = true;
  burstStart = 0; burstCounted = false;
  lastCountAt = millis();
  moveServo(SERVO_ON_ANGLE);
  sendStatus();
  Serial.println(">>> Reset: stove ON, count 0");
}

void addWhistle() {
  whistleCount++;
  lastCountAt = millis();
  sendEsp("C:" + String(whistleCount));
  Serial.println(">>> Whistle counted: " + String(whistleCount) + " / " + String(targetCount));
  if (whistleCount >= targetCount) stopStove();
}

void handleCommand(String s) {
  s.trim();
  Serial.println("From ESP32: " + s);
  if (s.startsWith("T:")) {
    int n = s.substring(2).toInt();
    if (n >= 1 && n <= 20 && n != targetCount) {
      targetCount = n;
      Serial.println(">>> New target: " + String(targetCount));
      if (stoveOn && whistleCount >= targetCount) stopStove();
    }
  } else if (s == "R") {
    resetSystem();
  } else if (s == "?") {
    sendStatus();
  }
}

void readEsp() {
  while (espSerial.available()) {
    char c = espSerial.read();
    if (c == '\n') { handleCommand(line); line = ""; }
    else if (c != '\r' && line.length() < 20) line += c;
  }
}

// ---------------- Setup and loop ----------------
void setup() {
  Serial.begin(115200);
  espSerial.begin(9600);
  pinMode(VIB_PIN, INPUT);

  Serial.println();
  Serial.println("Smart Cooker Whistle Counter - starting");
  Serial.println("Keep the phone still and silent for 1 second...");
  moveServo(SERVO_ON_ANGLE);          // start with the stove ON
  calibrateVibration();
  sendStatus();
  Serial.println("Ready. Line format: vib | sound | both | count | stove");
}

void loop() {
  vibHit = false;
  sampleSensors();                    // takes SAMPLE_MS
  readEsp();
  unsigned long now = millis();

  // a sensor stays "active" for HOLD_MS after its last trigger, so flicker does not matter
  if (vibHit) vibLast = now;
  if (soundLevel > SOUND_THRESHOLD) soundLast = now;
  bool vibOn   = (now - vibLast)   < HOLD_MS;
  bool soundOn = (now - soundLast) < HOLD_MS;
  bool bothOn  = vibOn && soundOn;

  if (stoveOn) {
    if (bothOn) {
      lastBothOn = now;
      if (burstStart == 0) burstStart = now;
      if (!burstCounted && (now - burstStart) >= MIN_BOTH_MS && (now - lastCountAt) >= COUNT_COOLDOWN_MS) {
        burstCounted = true;          // one whistle = one count
        addWhistle();
      }
    } else if (burstStart != 0 && (now - lastBothOn) > BURST_END_MS) {
      burstStart = 0;
      burstCounted = false;
    }
  } else {
    burstStart = 0;
    burstCounted = false;
  }

  if (servoDetachAt != 0 && now > servoDetachAt) {
    servo.detach();
    servoDetachAt = 0;
  }

  if (now - lastPrint >= PRINT_MS) {
    lastPrint = now;
    Serial.print("vib=");      Serial.print(vibOn ? 1 : 0);
    Serial.print("  sound=");  Serial.print(soundPeak);
    Serial.print("  both=");   Serial.print(bothOn ? 1 : 0);
    Serial.print("  count=");  Serial.print(whistleCount);
    Serial.print("/");         Serial.print(targetCount);
    Serial.print("  stove=");  Serial.println(stoveOn ? "ON" : "OFF");
    soundPeak = 0;
  }
}
