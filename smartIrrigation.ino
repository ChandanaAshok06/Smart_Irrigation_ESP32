#define BLYNK_TEMPLATE_ID   "Your_Template_ID"
#define BLYNK_TEMPLATE_NAME "Your_Template_Name"
#define BLYNK_AUTH_TOKEN    "Your_Auth_Token"

// #define BLYNK_PRINT Serial 

#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <DHT.h>
#include <Preferences.h>

// ------------------- USER CONFIG -------------------
char ssid[] = "Your_WIFI_SSID"; 
char pass[] = "Your_WIFI_Password";    

// ------------------- PIN DEFINITIONS -------------------
#define SOIL_PIN      34   // Analog Input
#define DHTPIN        14   // Digital Pin
#define RELAY_PIN     26   // Digital Output
#define DHTTYPE       DHT11

// ------------------- CALIBRATION -------------------

const int DRY_VALUE = 4095; 
const int WET_VALUE = 2250;   
const int THRESHOLD_PERCENT = 30;

// ------------------- RELAY LOGIC -------------------
// Active LOW means LOW signal turns it ON
const bool RELAY_ACTIVE_LOW = true; 

// ------------------- SAFETY & TIMERS -------------------
const unsigned long SENSOR_READ_INTERVAL_MS = 2000; // Check every 2s
const unsigned long MAX_PUMP_ON_MS = 15000;         // SAFETY: Max 15 seconds run time

// ------------------- BLYNK VIRTUAL PINS -------------------
const int VP_TEMP   = V0;
const int VP_HUM    = V1;
const int VP_SOIL   = V2;
const int VP_LED    = V3; // Pump Status LED
const int VP_MODE   = V4; // 0 = Auto, 1 = Manual
const int VP_BTN    = V5; // Manual Pump Button

// ------------------- GLOBALS -------------------
DHT dht(DHTPIN, DHTTYPE);
Preferences prefs;

// State Variables
bool isAutoMode = true;       // Default to Auto
bool manualPumpCmd = false;   // User button state
bool pumpState = false;       // Current physical pump state
unsigned long pumpStartTime = 0;

// ------------------- UTILITY FUNCTIONS -------------------
void setPump(bool on) {
  if (RELAY_ACTIVE_LOW) {
    digitalWrite(RELAY_PIN, on ? LOW : HIGH);
  } else {
    digitalWrite(RELAY_PIN, on ? HIGH : LOW);
  }
  
  pumpState = on;
  
  if (on) {
    if (pumpStartTime == 0) pumpStartTime = millis();
  } else {
    pumpStartTime = 0;
  }

  // Update Blynk if connected
  if (WiFi.status() == WL_CONNECTED) {
    Blynk.virtualWrite(VP_LED, on ? 1 : 0);
  }
}

// Save mode to flash memory
void saveState() {
  prefs.begin("irrig", false);
  prefs.putBool("mode", isAutoMode);
  prefs.end();
}

// ------------------- BLYNK HANDLERS -------------------
BLYNK_WRITE(VP_MODE) {
  int val = param.asInt();
  isAutoMode = (val == 0); 
  setPump(false); // Safety: Turn off when switching
  saveState();
}

BLYNK_WRITE(VP_BTN) {
  manualPumpCmd = (param.asInt() == 1);
}

BLYNK_CONNECTED() {
  Blynk.syncVirtual(VP_MODE);
  Blynk.syncVirtual(VP_BTN);
}

// ------------------- CORE LOGIC -------------------
void runEdgeLogic() {
  // 1. READ SENSORS
  int rawAnalog = analogRead(SOIL_PIN);
  int moisture = map(rawAnalog, DRY_VALUE, WET_VALUE, 0, 100);
  moisture = constrain(moisture, 0, 100);
  
  float h = dht.readHumidity();
  float t = dht.readTemperature();

  // 2. REPORT TO BLYNK
  if (WiFi.status() == WL_CONNECTED) {
    Blynk.virtualWrite(VP_SOIL, moisture);
    Blynk.virtualWrite(VP_TEMP, t);
    Blynk.virtualWrite(VP_HUM, h);
  }

  // 3. SERIAL DISPLAY (EXACTLY AS REQUESTED)
  if (!isnan(t) && !isnan(h)) {
    Serial.print("Temp: "); Serial.print(t);
    Serial.print("C  Hum: "); Serial.print(h); Serial.println("%");
  } else {
    Serial.println("Failed to read from DHT sensor!");
  }

  Serial.print("Soil Raw: "); Serial.print(rawAnalog);
  Serial.print(" | Moisture: "); Serial.print(moisture); Serial.println("%");

  // 4. DECISION MAKING
  
  // Safety Watchdog
  if (pumpState && (millis() - pumpStartTime > MAX_PUMP_ON_MS) && pumpStartTime != 0) {
    setPump(false);
    Serial.println("Pump Status: OFF (Safety Cutoff)");
    Serial.println("-------------------------");
    return;
  }

  if (isAutoMode) {
    // --- AUTO MODE ---
    if (moisture < THRESHOLD_PERCENT) {
      setPump(true);
      Serial.println("Pump Status: ON");
    } else {
      setPump(false);
      Serial.println("Pump Status: OFF");
    }
  } 
  else {
    // --- MANUAL MODE ---
    if (manualPumpCmd) {
      setPump(true);
      Serial.println("Pump Status: ON (Manual)");
    } else {
      setPump(false);
      Serial.println("Pump Status: OFF (Manual)");
    }
  }
  
  Serial.println("-------------------------");
}

// ------------------- SETUP -------------------
void setup() {
  Serial.begin(115200);
  delay(500);

  // Hardware Init
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, RELAY_ACTIVE_LOW ? HIGH : LOW); 
  
  dht.begin();
  pinMode(SOIL_PIN, INPUT);

  // Restore Preferences
  prefs.begin("irrig", true); 
  isAutoMode = prefs.getBool("mode", true);
  prefs.end();

  // WiFi & Blynk
  WiFi.begin(ssid, pass);
  Blynk.config(BLYNK_AUTH_TOKEN);
}

// ------------------- LOOP -------------------
void loop() {
  // Handle Connectivity
  if (WiFi.status() == WL_CONNECTED) {
    Blynk.run();
  }

  // Handle Timing (Run every 2 seconds)
  static unsigned long lastRun = 0;
  if (millis() - lastRun > SENSOR_READ_INTERVAL_MS) {
    lastRun = millis();
    runEdgeLogic();
  }
}