/*
  Robot Line Follower IoT (BLE UART untuk MIT App Inventor)
  Board   : ESP32-WROOM-32 DevKitC V1 (30-Pin / 15 pin per sisi)
  Driver  : L298N
  Sensor  : 3x TCRT5000 (output digital DO)
  Relay   : 1 channel (memutus suplai motor ke L298N)
*/

#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

// ===================== UUID NORDIC UART (SAMA DENGAN MIT APP) =====================
#define SERVICE_UUID           "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_UUID_RX "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_UUID_TX "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"

// ===================== PIN AMAN ESP32-WROOM-32 (30-PIN) =====================
// L298N
const int ENA = 25;  // PWM motor kiri
const int IN1 = 26;
const int IN2 = 27;
const int ENB = 14;  // PWM motor kanan
const int IN3 = 33;
const int IN4 = 32;

// Sensor TCRT5000 (pin input-only, aman)
const int S_LEFT   = 34;
const int S_CENTER = 35;
const int S_RIGHT  = 39; // Tercetak sebagai VN di board

// Relay
const int RELAY_PIN = 23;

// ===================== KONFIGURASI =====================
const bool LINE_ON_HIGH = true;     // true: sensor HIGH saat di atas garis
const bool RELAY_ACTIVE_LOW = true; // kebanyakan modul relay aktif LOW

const int PWM_FREQ = 1000;
const int PWM_RES  = 8;  // 0..255

// ===================== VARIABEL =====================
BLEServer *pServer = nullptr;
BLECharacteristic *pTxCharacteristic = nullptr;
bool deviceConnected = false;

bool robotOn = false;
bool autoMode = false;

int baseSpeed = 150;   // 0..255
int calL = 100;        // persen
int calR = 100;        // persen

int manualL = 0;       // -255..255
int manualR = 0;

int lastDir = 0;       // -1 kiri, 1 kanan

String rx = "";
unsigned long lastReport = 0;

void handleCommand(String cmd);

// ===================== BLE CALLBACKS =====================
class MyServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer* pServer) {
    deviceConnected = true;
    Serial.println("HP Terhubung via BLE");
  }
  void onDisconnect(BLEServer* pServer) {
    deviceConnected = false;
    Serial.println("HP Terputus, advertising ulang...");
    pServer->getAdvertising()->start();
  }
};

class MyCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *pCharacteristic) {
    String rxValue = pCharacteristic->getValue();
    for (int i = 0; i < rxValue.length(); i++) {
      char ch = rxValue[i];
      if (ch == '\n') {
        handleCommand(rx);
        rx = "";
      } else if (ch != '\r') {
        rx += ch;
        if (rx.length() > 32) rx = "";
      }
    }
    if (rx.length() > 0) {
      handleCommand(rx);
      rx = "";
    }
  }
};

// ===================== PWM (kompatibel core 2.x dan 3.x) =====================
void pwmSetup() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(ENA, PWM_FREQ, PWM_RES);
  ledcAttach(ENB, PWM_FREQ, PWM_RES);
#else
  ledcSetup(0, PWM_FREQ, PWM_RES);
  ledcSetup(1, PWM_FREQ, PWM_RES);
  ledcAttachPin(ENA, 0);
  ledcAttachPin(ENB, 1);
#endif
}

void pwmWrite(int ch, int pin, int duty) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(pin, duty);
#else
  ledcWrite(ch, duty);
#endif
}

// ===================== RELAY =====================
void setRelay(bool on) {
  robotOn = on;
  digitalWrite(RELAY_PIN, (on ^ RELAY_ACTIVE_LOW) ? HIGH : LOW);
  if (!on) {
    manualL = manualR = 0;
  }
}

// ===================== MOTOR =====================
void driveMotor(int in_a, int in_b, int chan, int enPin, int speed, int cal) {
  speed = constrain(speed, -255, 255);
  int pwm = abs(speed) * cal / 100;
  if (speed > 0) {
    digitalWrite(in_a, HIGH);
    digitalWrite(in_b, LOW);
  } else if (speed < 0) {
    digitalWrite(in_a, LOW);
    digitalWrite(in_b, HIGH);
  } else {
    digitalWrite(in_a, LOW);
    digitalWrite(in_b, LOW);
  }
  pwmWrite(chan, enPin, pwm);
}

void setMotors(int left, int right) {
  if (!robotOn) {
    left = 0;
    right = 0;
  }
  driveMotor(IN1, IN2, 0, ENA, left, calL);
  driveMotor(IN3, IN4, 1, ENB, right, calR);
}

// ===================== SENSOR =====================
bool readSensor(int pin) {
  bool v = digitalRead(pin);
  return LINE_ON_HIGH ? v : !v;
}

// ===================== LINE FOLLOWER =====================
void lineFollow() {
  bool l = readSensor(S_LEFT);
  bool c = readSensor(S_CENTER);
  bool r = readSensor(S_RIGHT);

  int fast = baseSpeed;
  int slow = baseSpeed / 3;
  int turnIn = -baseSpeed / 2;

  if (!l && c && !r) {            // 010 lurus
    setMotors(fast, fast);
  } else if (l && c && !r) {      // 110 belok kiri halus
    setMotors(slow, fast);
    lastDir = -1;
  } else if (l && !c && !r) {     // 100 belok kiri tajam
    setMotors(turnIn, fast);
    lastDir = -1;
  } else if (!l && c && r) {      // 011 belok kanan halus
    setMotors(fast, slow);
    lastDir = 1;
  } else if (!l && !c && r) {     // 001 belok kanan tajam
    setMotors(fast, turnIn);
    lastDir = 1;
  } else if (l && c && r) {       // 111 persimpangan / garis tebal
    setMotors(fast, fast);
  } else {                        // 000 garis hilang
    if (lastDir < 0) setMotors(turnIn, fast);
    else if (lastDir > 0) setMotors(fast, turnIn);
    else setMotors(0, 0);
  }
}

// ===================== PERINTAH BLE =====================
void handleCommand(String cmd) {
  cmd.trim();
  cmd.toUpperCase();
  if (cmd.length() == 0) return;

  if (cmd == "ON") {
    setRelay(true);
  } else if (cmd == "OFF") {
    setRelay(false);
    setMotors(0, 0);
  } else if (cmd == "MODE:A") {
    autoMode = true;
    lastDir = 0;
  } else if (cmd == "MODE:M") {
    autoMode = false;
    manualL = manualR = 0;
  } else if (cmd == "F") {
    manualL = baseSpeed;  manualR = baseSpeed;
  } else if (cmd == "B") {
    manualL = -baseSpeed; manualR = -baseSpeed;
  } else if (cmd == "LEFT") {
    manualL = -baseSpeed; manualR = baseSpeed;
  } else if (cmd == "RIGHT") {
    manualL = baseSpeed;  manualR = -baseSpeed;
  } else if (cmd == "STOP") {
    manualL = manualR = 0;
  } else if (cmd.startsWith("L:")) {
    manualL = constrain(cmd.substring(2).toInt(), -255, 255);
  } else if (cmd.startsWith("R:")) {
    manualR = constrain(cmd.substring(2).toInt(), -255, 255);
  } else if (cmd.startsWith("V:")) {
    baseSpeed = constrain(cmd.substring(2).toInt(), 0, 255);
  } else if (cmd.startsWith("CL:")) {
    calL = constrain(cmd.substring(3).toInt(), 0, 100);
  } else if (cmd.startsWith("CR:")) {
    calR = constrain(cmd.substring(3).toInt(), 0, 100);
  }
}

void sendStatus() {
  if (millis() - lastReport < 300) return;
  lastReport = millis();
  if (!deviceConnected) return;

  String s = "ST:";
  s += robotOn ? "ON" : "OFF";
  s += ",";
  s += autoMode ? "AUTO" : "MAN";
  s += ",";
  s += readSensor(S_LEFT) ? "1" : "0";
  s += readSensor(S_CENTER) ? "1" : "0";
  s += readSensor(S_RIGHT) ? "1" : "0";
  s += "\n";

  pTxCharacteristic->setValue(s.c_str());
  pTxCharacteristic->notify();
}

// ===================== SETUP & LOOP =====================
void setup() {
  pinMode(RELAY_PIN, OUTPUT);
  setRelay(false);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pwmSetup();

  pinMode(S_LEFT, INPUT);
  pinMode(S_CENTER, INPUT);
  pinMode(S_RIGHT, INPUT);

  setMotors(0, 0);

  Serial.begin(115200);

  BLEDevice::init("LineFollower_WROOM");
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  BLEService *pService = pServer->createService(SERVICE_UUID);

  pTxCharacteristic = pService->createCharacteristic(
                        CHARACTERISTIC_UUID_TX,
                        BLECharacteristic::PROPERTY_NOTIFY
                      );
  pTxCharacteristic->addDescriptor(new BLE2902());

  BLECharacteristic *pRxCharacteristic = pService->createCharacteristic(
                                           CHARACTERISTIC_UUID_RX,
                                           BLECharacteristic::PROPERTY_WRITE |
                                           BLECharacteristic::PROPERTY_WRITE_NR
                                         );
  pRxCharacteristic->setCallbacks(new MyCallbacks());

  pService->start();

  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  BLEDevice::startAdvertising();

  Serial.println("BLE siap: LineFollower_WROOM");
}

void loop() {
  if (autoMode) lineFollow();
  else setMotors(manualL, manualR);

  sendStatus();

  if (!deviceConnected) {
    manualL = manualR = 0;
    if (autoMode) setMotors(0, 0);
  }
}