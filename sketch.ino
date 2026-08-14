#include <Arduino.h>
#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP32Servo.h>
#include <WiFi.h>

#define RFID_SS_PIN 5
#define RFID_RST_PIN 4
#define SERVO_PIN 13
#define GREEN_LED 25
#define RED_LED 26
#define YELLOW_LED 27
#define BUZZER_PIN 14
#define DOOR_SENSOR 32
static int ROOM_LIGHT = 33;

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C

const char *WIFI_SSID = "Wokwi-GUEST";
const char *WIFI_PASS = "";
const int WIFI_CHANNEL = 6;

const byte AUTHORIZED_UID[4] = {0x01, 0x02, 0x03, 0x04};

MFRC522 rfid(RFID_SS_PIN, RFID_RST_PIN);
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
Servo doorServo;

bool doorOpen = false;
bool roomLightOn = false;

void showScreen(const char *a, const char *b) {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(2);
  display.setCursor(4, 5);
  display.println(a);
  display.setTextSize(1);
  display.setCursor(8, 40);
  display.println(b);
  display.display();
}

void beep(int frequency, int duration) {
  tone(BUZZER_PIN, frequency);
  delay(duration);
  noTone(BUZZER_PIN);
}

void printDeviceUpdate() {
  Serial.println();
  Serial.println("========== DEVICE UPDATE ==========");
  Serial.print("Door       : ");
  Serial.println(doorOpen ? "OPEN" : "CLOSED");
  Serial.print("Room Light : ");
  Serial.println(roomLightOn ? "ON" : "OFF");
  Serial.print("WiFi       : ");
  Serial.println(WiFi.status() == WL_CONNECTED ? "CONNECTED" : "DISCONNECTED");
  Serial.println("===================================");
}

void setRoomLight(bool state) {
  if (roomLightOn == state) {
    digitalWrite(ROOM_LIGHT, state ? HIGH : LOW);
    return;
  }

  roomLightOn = state;
  digitalWrite(ROOM_LIGHT, state ? HIGH : LOW);

  Serial.print("[IoT] Room Light: ");
  Serial.println(roomLightOn ? "ON" : "OFF");
  printDeviceUpdate();
}

void lockDoor() { doorServo.write(0); }
void unlockDoor() { doorServo.write(90); }

bool isAuthorizedCard() {
  if (rfid.uid.size != 4) return false;
  for (byte i = 0; i < 4; i++) {
    if (rfid.uid.uidByte[i] != AUTHORIZED_UID[i]) return false;
  }
  return true;
}

void updateDoorStatus() {
  bool currentDoorState = (digitalRead(DOOR_SENSOR) == LOW);

  if (currentDoorState != doorOpen) {
    doorOpen = currentDoorState;
    digitalWrite(YELLOW_LED, doorOpen ? HIGH : LOW);

    Serial.println();
    Serial.println("========== DOOR STATUS ==========");
    Serial.print("Door : ");
    Serial.println(doorOpen ? "OPEN" : "CLOSED");
    Serial.println("=================================");

    if (doorOpen) showScreen("DOOR", "OPEN");
    else showScreen("RFID", "SCAN CARD");

    printDeviceUpdate();
  }
}

void printIoTStatus() {
  Serial.println();
  Serial.println("========== SMART DOOR ==========");
  Serial.println("WiFi       : CONNECTED");
  Serial.print("Door       : ");
  Serial.println(doorOpen ? "OPEN" : "CLOSED");
  Serial.print("Room Light : ");
  Serial.println(roomLightOn ? "ON" : "OFF");
  Serial.println("RFID       : READY");
  Serial.println("================================");
}

void accessGranted() {
  Serial.println("ACCESS GRANTED");

  digitalWrite(GREEN_LED, HIGH);
  digitalWrite(RED_LED, LOW);
  showScreen("ACCESS", "GRANTED");
  beep(1500, 250);
  unlockDoor();
  setRoomLight(true);

  doorOpen = true;
  digitalWrite(YELLOW_LED, HIGH);
  printIoTStatus();

  delay(5000);

  lockDoor();
  setRoomLight(false);
  digitalWrite(GREEN_LED, LOW);
  showScreen("RFID", "SCAN CARD");
  printIoTStatus();
}

void accessDenied() {
  Serial.println("ACCESS DENIED");

  digitalWrite(RED_LED, HIGH);
  digitalWrite(GREEN_LED, LOW);
  showScreen("ACCESS", "DENIED");

  beep(900, 180);
  delay(100);
  beep(900, 180);
  delay(100);
  beep(900, 180);

  lockDoor();
  setRoomLight(false);
  delay(1500);

  digitalWrite(RED_LED, LOW);
  showScreen("RFID", "SCAN CARD");
  printIoTStatus();
}

void connectWiFi() {
  Serial.println("Connecting to Wokwi Wi-Fi...");

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS, WIFI_CHANNEL);

  unsigned long start = millis();

  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Wi-Fi connected. IP: ");
    Serial.println(WiFi.localIP());
    Serial.print("MAC Address: ");
    Serial.println(WiFi.macAddress());
  } else {
    Serial.println("Wi-Fi connection failed.");
  }
}

void handleIoTCommands() {
  if (Serial.available()) {
    String command = Serial.readStringUntil('\n');
    command.trim();
    command.toUpperCase();

    if (command == "LIGHT ON") {
      setRoomLight(true);
      Serial.println("IoT Command: Room Light ON");
    } else if (command == "LIGHT OFF") {
      setRoomLight(false);
      Serial.println("IoT Command: Room Light OFF");
    } else if (command == "STATUS") {
      printIoTStatus();
    } else if (command.length() > 0) {
      Serial.println("Unknown command.");
      Serial.println("Use: LIGHT ON, LIGHT OFF, STATUS");
    }
  }
}

void printRainMakerModel() {
  Serial.println();
  Serial.println("========================================");
  Serial.println("RainMaker Device Model (SIMULATION)");
  Serial.println("Node       : ESP32 RFID Smart Door");
  Serial.println("Device     : Door");
  Serial.println("  Status   : OPEN / CLOSED");
  Serial.println("  Access   : READ ONLY");
  Serial.println("Device     : Room Light");
  Serial.println("  Power    : ON / OFF");
  Serial.println("  Access   : READ + WRITE");
  Serial.println("========================================");
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("=================================");
  Serial.println("ESP32 RFID SMART DOOR");
  Serial.println("WOKWI IoT / RAINMAKER-READY");
  Serial.println("=================================");

  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(DOOR_SENSOR, INPUT_PULLUP);
  pinMode(ROOM_LIGHT, OUTPUT);

  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, LOW);
  digitalWrite(YELLOW_LED, LOW);
  digitalWrite(ROOM_LIGHT, LOW);
  noTone(BUZZER_PIN);

  doorServo.attach(SERVO_PIN);
  lockDoor();

  Wire.begin(21, 22);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("ERROR: OLED not found!");
    while (true) delay(100);
  }

  showScreen("RFID", "STARTING...");

  SPI.begin(18, 19, 23, RFID_SS_PIN);
  rfid.PCD_Init();

  doorOpen = (digitalRead(DOOR_SENSOR) == LOW);
  digitalWrite(YELLOW_LED, doorOpen ? HIGH : LOW);

  connectWiFi();

  roomLightOn = false;
  showScreen("RFID", "SCAN CARD");

  Serial.println();
  Serial.println("Authorized UID: 01 02 03 04");

  printRainMakerModel();
  printIoTStatus();
  printDeviceUpdate();
}

void loop() {
  handleIoTCommands();
  updateDoorStatus();

  if (!rfid.PICC_IsNewCardPresent()) {
    delay(20);
    return;
  }

  if (!rfid.PICC_ReadCardSerial()) {
    delay(20);
    return;
  }

  Serial.print("Card UID:");

  for (byte i = 0; i < rfid.uid.size; i++) {
    Serial.print(" ");
    if (rfid.uid.uidByte[i] < 0x10) Serial.print("0");
    Serial.print(rfid.uid.uidByte[i], HEX);
  }

  Serial.println();

  if (isAuthorizedCard()) accessGranted();
  else accessDenied();

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();

  delay(500);
}