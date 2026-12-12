#include <WiFiS3.h>
#include "RTC.h"
#include <NTPClient.h>
#include <ArduinoBLE.h>

int status = WL_IDLE_STATUS;
#include "arduino_secrets.h" 
#include "led_matrix.h"
#include "Arduino_LED_Matrix.h"

ArduinoLEDMatrix matrix;
#define PROGRAM_LOAD_DELAY 6
///////please enter your sensitive data in the Secret tab/arduino_secrets.h
char ssid[] = SECRET_SSID;        // your network SSID (name)
char pass[] = SECRET_PASS;    // your network password (use for WPA, or use as key for WEP)
int keyIndex = 0;            // your network key index number (needed only for WEP)

unsigned int localPort = 2390;      // local port to listen for UDP packets
// keep track of loop runs to periodically re-sync with ntp and prevent drift
unsigned int iterations = 0;

IPAddress timeServer(162, 159, 200, 123); // pool.ntp.org NTP server

// A UDP instance to let us send and receive packets over UDP
WiFiUDP Udp;

bool LEDS_ENABLED = false;


// NTP config
const long gmtOffset_sec = 0;
NTPClient timeClient(Udp, "pool.ntp.org", gmtOffset_sec);


#define SERVICE_UUID "11111111-1111-1111-1111-111111111111"
#define RX_UUID      "22222222-2222-2222-2222-222222222222" // Central -> Peripheral
#define TX_UUID      "33333333-3333-3333-3333-333333333333" // Peripheral -> Central
BLEService textService(SERVICE_UUID);
BLEStringCharacteristic rxCharacteristic(
    RX_UUID, BLEWrite, 100);
BLEStringCharacteristic txCharacteristic(
    TX_UUID, BLERead | BLENotify, 100);

// --- RED CHANNEL (e.g., L298N #1, Channel A) ---
const int RED_EN  = 3;  // ENA (~PWM)
const int RED_IN1 = 4;  // IN1 (Cathode sink)
const int RED_IN2 = 5;  // IN2

// --- GREEN CHANNEL (e.g., L298N #1, Channel B) ---
const int GRN_EN  = 6; // ENB (~PWM)
const int GRN_IN3 = 7; // IN3 (Cathode sink)
const int GRN_IN4 = 8; // IN4

// --- BLUE CHANNEL (e.g., L298N #2, Channel A) ---
const int BLU_EN  = 9; // ENA (~PWM)
const int BLU_IN1 = 10;  // IN1 (Cathode sink)
const int BLU_IN2 = 11;  // IN2

void setColor(int r, int g, int b) {
  // Standard PWM: 0 = OFF, 255 = Full Brightness
  analogWrite(RED_EN, constrain(r, 0, 255));
  analogWrite(GRN_EN, constrain(g, 0, 255));
  analogWrite(BLU_EN, constrain(b, 0, 255));
}


void displayClock(int time, int shiftRow, int shiftCol)
{
  switch (time)
  {
    case 0:
      zeroSmall(shiftRow, shiftCol);
      break;
    case 1: 
      oneSmall(shiftRow, shiftCol);
      break;
    case 2: 
      twoSmall(shiftRow, shiftCol);
      break;
    case 3: 
      threeSmall(shiftRow, shiftCol);
      break;
    case 4: 
      fourSmall(shiftRow, shiftCol);
      break;
    case 5: 
      fiveSmall(shiftRow, shiftCol);
      break;
    case 6: 
      sixSmall(shiftRow, shiftCol);
      break;
    case 7: 
      sevenSmall(shiftRow, shiftCol);
      break;
    case 8: 
      eightSmall(shiftRow, shiftCol);
      break;
    case 9: 
      nineSmall(shiftRow, shiftCol);
      break;
    default: clear();
  }
  matrix.renderBitmap(frame, 8, 12);
}


void secondsIndicator(int second)
{
  for(int i = 0; i < 12; i++)
  {
        frame[7][i] = 0;
  }

  if (second >= 5)  frame[7][0]    = 1;
  if (second >= 10) frame[7][1]    = 1;
  if (second >= 15) frame[7][2]    = 1;
  if (second >= 20) frame[7][3]    = 1;
  if (second >= 25) frame[7][4]    = 1;
  if (second >= 30) frame[7][5]    = 1;
  if (second >= 35) frame[7][6]    = 1;
  if (second >= 40) frame[7][7]    = 1;
  if (second >= 45) frame[7][8]    = 1;
  if (second >= 50) frame[7][9]    = 1;
  if (second >= 55) frame[7][10]   = 1;
  if (second >= 59) frame[7][11]   = 1;

  matrix.renderBitmap(frame, 8, 12);
}

// Gets time from NTP server and updates RTC.
void syncRTCWithNTP() {  // check for the WiFi module:
  if (WiFi.status() == WL_NO_MODULE) {
    Serial.println("Communication with WiFi module failed!");
    // don't continue
    while (true);
  }

  String fv = WiFi.firmwareVersion();
  if (fv < WIFI_FIRMWARE_LATEST_VERSION) {
    Serial.println("Please upgrade the firmware");
  }

  // attempt to connect to WiFi network:
  while (status != WL_CONNECTED) {
    Serial.print("Attempting to connect to SSID: ");
    Serial.println(ssid);
    // Connect to WPA/WPA2 network. Change this line if using open or WEP network:
    status = WiFi.begin(ssid, pass);

    // wait 10 seconds for connection:
    delay(10000);
  }

  Serial.println("Connected to WiFi");
  printWifiStatus();
  timeClient.begin();
  Serial.print("Fetching NTP time...");
  while (!timeClient.update()) {
    timeClient.forceUpdate();
    delay(500);
    Serial.print(".");
  }
  Serial.println(" Done!");
  Serial.println(" NTP Time: ");
  Serial.println(timeClient.getFormattedTime());

  RTCTime remoteTime = RTCTime(timeClient.getEpochTime()); 
  RTC.setTime(remoteTime);
  WiFi.end();
}

void setup() {

  // Open serial communications and wait for port to open:
  Serial.begin(9600);
  matrix.begin();
  // Configure all triplet pins as outputs
  pinMode(RED_EN, OUTPUT); pinMode(RED_IN1, OUTPUT); pinMode(RED_IN2, OUTPUT);
  pinMode(GRN_EN, OUTPUT); pinMode(GRN_IN3, OUTPUT); pinMode(GRN_IN4, OUTPUT);
  pinMode(BLU_EN, OUTPUT); pinMode(BLU_IN1, OUTPUT); pinMode(BLU_IN2, OUTPUT);

  // Set IN1/IN3 LOW so OUT1/OUT3 pulls the LED color lines to GND
  digitalWrite(RED_IN1, LOW);  digitalWrite(RED_IN2, HIGH);
  digitalWrite(GRN_IN3, LOW);  digitalWrite(GRN_IN4, HIGH);
  digitalWrite(BLU_IN1, LOW);  digitalWrite(BLU_IN2, HIGH);

  setColor(0, 0, 0); // Start with LEDs off

  // Setup time tracking
  if (!RTC.begin()) {
    Serial.println("Failed to find RTC");
    while (true);
  }
  syncRTCWithNTP();
  
  // Setup BLE listener
  if (!BLE.begin()) {
    Serial.println("Starting BLE failed! Resetting radio module...");
    
    // Send hardware reset command to the onboard ESP32-S3
    Serial2.begin(115200);
    Serial2.write("AT+RESET\n");
    delay(2000); // Wait for the ESP32-S3 to reboot
    
    // Reboot the main Renesas microcontroller to retry setup()
    NVIC_SystemReset(); 
  }
  BLE.setLocalName("LED controller");
  BLE.setDeviceName("LED controller");

  BLE.setAdvertisedService(textService);
  textService.addCharacteristic(rxCharacteristic);
  textService.addCharacteristic(txCharacteristic);
  BLE.addService(textService);
  BLE.setEventHandler(BLEConnected, connectHandler);
  BLE.setEventHandler(BLEDisconnected, disconnectHandler);
  rxCharacteristic.setEventHandler(BLEWritten, rxWrittenHandler);
  BLE.advertise();


}

void loop() {

  // Check if we have a connected device
  BLE.poll();

  iterations += 1;
  RTCTime now;
  RTC.getTime(now);
  unsigned long hour = now.getHour();
  unsigned long minute = now.getMinutes();
  unsigned long second = now.getSeconds();
  Serial.print(hour); // print the hour (86400 equals secs per day)
  Serial.print(':');
  if (minute < 10) {
    // In the first 10 minutes of each hour, we'll want a leading '0'
    Serial.print('0');
  }
  Serial.print(minute); // print the minute (3600 equals secs per minute)
  Serial.print(':');
  if (second < 10) {
    // In the first 10 seconds of each minute, we'll want a leading '0'
    Serial.print('0');
  }
  Serial.println(second); // print the second


  // Hour Display
  clear();
  displayClock(hour / 10, 0, 0);
  displayClock(hour % 10, 0, 3);
  // Minutes Display
  displayClock(minute / 10, 2, 6);
  displayClock(minute % 10, 2, 9);

  secondsIndicator(second);


  // LED color
  if (LEDS_ENABLED ) {
    unsigned long cursor = minute * 60 + second;
    if (cursor < 1200) {
      int i = min((int)(cursor / 4.7), 255);
      setColor(255 - i, i, 0); // Red -> Green
    }
    else if (cursor < 2400) {
      cursor = cursor - 1200;
      int i = min((int)(cursor / 4.7), 255);
      setColor(0, 255 - i, i); // Green -> Blue
    }
    else {
      cursor = cursor - 2400;
      int i = min((int)(cursor / 4.7), 255);
      setColor(i, 0, 255 - i); // Blue -> Red
    }
    // re-sync every hour
    if (iterations > 3600) {
      iterations = 0;
      syncRTCWithNTP();
      Serial.print("NTP re-sync");
    }
  } else {
    setColor(0,0,0);
  }
  // run every 1 seconds
  delay(1000);
}


void printWifiStatus() {
  // print the SSID of the network you're attached to:
  Serial.print("SSID: ");
  Serial.println(WiFi.SSID());

  // print your board's IP address:
  IPAddress ip = WiFi.localIP();
  Serial.print("IP Address: ");
  Serial.println(ip);

  // print the received signal strength:
  long rssi = WiFi.RSSI();
  Serial.print("signal strength (RSSI):");
  Serial.print(rssi);
  Serial.println(" dBm");
}
void connectHandler(BLEDevice central) {
    Serial.print("Connected to central: ");
    Serial.println(central.address());
    Serial.println("BLE listener Ready.");
}
void disconnectHandler(BLEDevice central) {
    Serial.print("Disconnected from central: ");
    Serial.println(central.address());
    BLE.advertise();
}
void rxWrittenHandler(BLEDevice central, BLECharacteristic characteristic) {
    (void)central;
    (void)characteristic;
    Serial.print("Received: ");
    Serial.println(rxCharacteristic.value());
    String cmd = rxCharacteristic.value();

    if (cmd == "enable") {
      LEDS_ENABLED = true;
    }
    if (cmd == "disable") {
      LEDS_ENABLED = false;
    }
}
