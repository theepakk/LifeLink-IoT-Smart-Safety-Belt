
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <Wire.h>
#include <MPU6050_light.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <TinyGPS++.h>
#include <math.h>

// ---------- WIFI AND FIREBASE ----------
const char* WIFI_SSID = "Sabari";
const char* WIFI_PASSWORD = "12345678";

const char* FIREBASE_URL =
  "https://lifelink-belt-default-rtdb.firebaseio.com";

const char* DEVICE_ID = "lifelink001";

// ---------- EMERGENCY PHONE ----------
const char* PHONE_NUMBER = "+918667631030";

// ---------- PIN CONFIGURATION ----------
#define MPU_SDA 21
#define MPU_SCL 22
gvb 1 qe
#define TEMP_PIN 4
#define BUZZER_PIN 27

#define GSM_RX 16
#define GSM_TX 17

#define GPS_RX 26
#define GPS_TX 25

// ---------- SENSOR OBJECTS ----------
MPU6050 mpu(Wire);

OneWire oneWire(TEMP_PIN);
DallasTemperature tempSensor(&oneWire);

TinyGPSPlus gps;

HardwareSerial GSM(1);
HardwareSerial GPS(2);

WiFiClientSecure secureClient;

// ---------- VARIABLES ----------
float temperatureC = NAN;

float accX = 0;
float accY = 0;
float accZ = 0;
float accelerationMagnitude = 0;

double latitude = 0;
double longitude = 0;

bool gpsValid = false;
bool fallDetected = false;
bool mpuReady = false;
bool alertSent = false;

unsigned long lastTempRead = 0;
unsigned long lastFirebaseUpdate = 0;
unsigned long lastStatusPrint = 0;

unsigned long fallStartTime = 0;
unsigned long normalStartTime = 0;

const unsigned long TEMP_INTERVAL = 2000;
const unsigned long FIREBASE_INTERVAL = 5000;

const float FALL_THRESHOLD_G = 1.80;
const float NORMAL_THRESHOLD_G = 1.30;

const unsigned long FALL_CONFIRM_TIME = 200;
const unsigned long NORMAL_CONFIRM_TIME = 2000;

// ---------- WIFI CONNECTION ----------
void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;

  Serial.println("\nConnecting to WiFi...");

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long startTime = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - startTime < 20000) {
    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi Connected");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\nWiFi Connection Failed");
  }
}

// ---------- GPS READING ----------
void readGPS() {
  while (GPS.available() > 0) {
    gps.encode(GPS.read());
  }

  if (gps.location.isValid() &&
      gps.location.age() < 10000) {

    gpsValid = true;
    latitude = gps.location.lat();
    longitude = gps.location.lng();

  } else {
    gpsValid = false;
  }
}

// ---------- MPU6050 READING ----------
void readMPU() {
  if (!mpuReady) return;

  mpu.update();

  accX = mpu.getAccX();
  accY = mpu.getAccY();
  accZ = mpu.getAccZ();

  accelerationMagnitude =
    sqrt(accX * accX +
         accY * accY +
         accZ * accZ);
}

// ---------- TEMPERATURE READING ----------
void readTemperature() {
  if (millis() - lastTempRead >= TEMP_INTERVAL) {
    lastTempRead = millis();

    tempSensor.requestTemperatures();

    float value = tempSensor.getTempCByIndex(0);

    if (value != DEVICE_DISCONNECTED_C &&
        value >= -55 && value <= 125) {
      temperatureC = value;
    } else {
      temperatureC = NAN;
      Serial.println("DS18B20 sensor error");
    }
  }
}

// ---------- GSM RESPONSE ----------
bool waitForGSMResponse(const char* expected,
                        unsigned long timeout) {
  String response = "";
  unsigned long start = millis();

  while (millis() - start < timeout) {
    while (GSM.available()) {
      char c = GSM.read();
      response += c;

      if (response.indexOf(expected) != -1) {
        Serial.println(response);
        return true;
      }

      if (response.indexOf("ERROR") != -1) {
        Serial.println(response);
        return false;
      }
    }
    delay(10);
  }

  Serial.println("GSM response timeout");
  Serial.println(response);
  return false;
}

// ---------- BUZZER ----------
void beepBuzzer() {
  for (int i = 0; i < 3; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(300);

    digitalWrite(BUZZER_PIN, LOW);
    delay(300);
  }
}

// ---------- SEND EMERGENCY SMS ----------
bool sendSMS() {
  Serial.println("\nPreparing Emergency SMS...");

  while (GSM.available()) {
    GSM.read();
  }

  GSM.println("AT");

  if (!waitForGSMResponse("OK", 3000)) {
    Serial.println("GSM module not responding");
    return false;
  }

  GSM.println("AT+CMGF=1");

  if (!waitForGSMResponse("OK", 3000)) {
    Serial.println("SMS text mode failed");
    return false;
  }

  GSM.print("AT+CMGS=\"");
  GSM.print(PHONE_NUMBER);
  GSM.println("\"");

  if (!waitForGSMResponse(">", 5000)) {
    Serial.println("SMS prompt not received");
    return false;
  }

  String message = "LIFELINK EMERGENCY ALERT!\n";
  message += "POSSIBLE FALL DETECTED.\n";

  message += "Temperature: ";

  if (isnan(temperatureC)) {
    message += "Not Available\n";
  } else {
    message += String(temperatureC, 2);
    message += " C\n";
  }

  if (gpsValid) {
    message += "Latitude: ";
    message += String(latitude, 6);

    message += "\nLongitude: ";
    message += String(longitude, 6);

    message += "\nLocation: https://maps.google.com/?q=";
    message += String(latitude, 6);
    message += ",";
    message += String(longitude, 6);
  } else {
    message += "GPS Location: Not Available";
  }

  GSM.print(message);
  GSM.write(26);

  Serial.println("Waiting for SMS confirmation...");

  if (waitForGSMResponse("+CMGS:", 20000)) {
    Serial.println("SMS submitted successfully");
    return true;
  }

  Serial.println("SMS submission failed");
  return false;
}

// ---------- FALL DETECTION ----------
void checkFall() {

  if (!mpuReady) return;

  // Possible fall condition
  if (accelerationMagnitude >= FALL_THRESHOLD_G) {

    normalStartTime = 0;

    if (fallStartTime == 0) {
      fallStartTime = millis();
    }

    // Confirm fall
    if (!fallDetected &&
        millis() - fallStartTime >= FALL_CONFIRM_TIME) {

      fallDetected = true;

      Serial.println("\n!!! FALL DETECTED !!!");

      // Buzzer beeps three times
      beepBuzzer();

      // Send only one SMS for this fall event
      if (!alertSent) {
        alertSent = true;
        sendSMS();
      }
    }
  }

  // Normal acceleration condition
  else {
    fallStartTime = 0;

    if (accelerationMagnitude <= NORMAL_THRESHOLD_G) {

      if (normalStartTime == 0) {
        normalStartTime = millis();
      }

      // Confirm normal condition for 2 seconds
      if (fallDetected &&
          millis() - normalStartTime >= NORMAL_CONFIRM_TIME) {

        fallDetected = false;
        alertSent = false;

        Serial.println("\nPOSITION NORMAL");
        Serial.println("NO FALL DETECTED");
      }
    }
    else {
      normalStartTime = 0;
    }
  }
}

// ---------- FIREBASE UPDATE ----------
void updateFirebase() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Firebase skipped: WiFi disconnected");
    return;
  }

  String url = String(FIREBASE_URL) +
               "/devices/" + DEVICE_ID + ".json";

  String json = "{";

  json += "\"deviceId\":\"" + String(DEVICE_ID) + "\",";
  json += "\"temperature\":";

  if (isnan(temperatureC)) {
    json += "null,";
  } else {
    json += String(temperatureC, 2) + ",";
  }

  json += "\"accX\":" + String(accX, 3) + ",";
  json += "\"accY\":" + String(accY, 3) + ",";
  json += "\"accZ\":" + String(accZ, 3) + ",";
  json += "\"accel_g\":" +
          String(accelerationMagnitude, 3) + ",";

  json += "\"fallDetected\":";
  json += (fallDetected ? "true" : "false");
  json += ",";

  json += "\"status\":\"";
  json += (fallDetected ? "Fall Detected" :
                           "No Fall Detected");
  json += "\",";

  json += "\"gpsValid\":";
  json += (gpsValid ? "true" : "false");
  json += ",";

  json += "\"latitude\":";

  if (gpsValid) {
    json += String(latitude, 6);
  } else {
    json += "null";
  }

  json += ",\"longitude\":";

  if (gpsValid) {
    json += String(longitude, 6);
  } else {
    json += "null";
  }

  json += ",";
  json += "\"timestamp_ms\":" + String(millis());
  json += "}";

  HTTPClient http;

  secureClient.setInsecure();

  if (http.begin(secureClient, url)) {
    http.addHeader("Content-Type", "application/json");

    int responseCode = http.PUT(json);

    Serial.print("Firebase HTTP Response: ");
    Serial.println(responseCode);

    if (responseCode > 0) {
      Serial.println(http.getString());
    } else {
      Serial.println(http.errorToString(responseCode));
    }

    http.end();
  } else {
    Serial.println("Firebase connection failed");
  }
}

// ---------- SERIAL MONITOR ----------
void displayStatus() {
  Serial.println("\n========== LIFELINK STATUS ==========");

  Serial.print("Temperature: ");

  if (isnan(temperatureC)) {
    Serial.println("N/A");
  } else {
    Serial.print(temperatureC);
    Serial.println(" C");
  }

  Serial.print("Acceleration X: ");
  Serial.println(accX);

  Serial.print("Acceleration Y: ");
  Serial.println(accY);

  Serial.print("Acceleration Z: ");
  Serial.println(accZ);

  Serial.print("Acceleration Magnitude: ");
  Serial.print(accelerationMagnitude);
  Serial.println(" g");

  Serial.print("Fall Status: ");
  Serial.println(fallDetected ?
                 "FALL DETECTED" :
                 "NO FALL DETECTED");

  Serial.print("SMS Alert Sent: ");
  Serial.println(alertSent ? "YES" : "NO");

  Serial.print("GPS Valid: ");
  Serial.println(gpsValid ? "YES" : "NO");

  if (gpsValid) {
    Serial.print("Latitude: ");
    Serial.println(latitude, 6);

    Serial.print("Longitude: ");
    Serial.println(longitude, 6);
  } else {
    Serial.println("Latitude: N/A");
    Serial.println("Longitude: N/A");
  }

  Serial.println("=====================================");
}

// ---------- SETUP ----------
void setup() {
  Serial.begin(115200);

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  // MPU6050
  Wire.begin(MPU_SDA, MPU_SCL);

  byte mpuStatus = mpu.begin();

  if (mpuStatus == 0) {
    Serial.println("MPU6050 Connected");
    mpuReady = true;

    Serial.println("Keep MPU6050 still for calibration");
    delay(1000);

    mpu.calcOffsets();

    Serial.println("MPU6050 Calibration Complete");
  } else {
    Serial.print("MPU6050 Error: ");
    Serial.println(mpuStatus);
    mpuReady = false;
  }

  // DS18B20
  tempSensor.begin();
  Serial.println("DS18B20 Initialized");

  // GPS
  GPS.begin(9600, SERIAL_8N1, GPS_RX, GPS_TX);
  Serial.println("GPS Initialized");

  // GSM
  GSM.begin(9600, SERIAL_8N1, GSM_RX, GSM_TX);
  Serial.println("GSM Initialized");

  // WiFi
  connectWiFi();

  Serial.println("\nLIFELINK SYSTEM STARTED");
}

// ---------- MAIN LOOP ----------
void loop() {
  readGPS();

  readMPU();

  readTemperature();

  checkFall();

  if (millis() - lastStatusPrint >= 2000) {
    lastStatusPrint = millis();
    displayStatus();
  }

  if (millis() - lastFirebaseUpdate >=
      FIREBASE_INTERVAL) {

    lastFirebaseUpdate = millis();

    updateFirebase();
  }

  delay(20);
}
