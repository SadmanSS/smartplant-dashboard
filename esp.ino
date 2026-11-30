#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <DHT.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// --- 1. Wi-Fi Configuration ---
const char* WIFI_SSID     = "Arrow";
const char* WIFI_PASSWORD = "577899644";

// --- 2. MQTT Broker & SmartPlant ESP32 Credential ---
const char* MQTT_BROKER   = "broker.mqtty.com";
const int   MQTT_PORT     = 8883;
const char* ESP_MQTT_USER = "mq-gnerltw7ig";
const char* ESP_MQTT_PASS = "Q4YV2R3NN3HNYBGLP4IYVFZSVS";

// --- 3. MQTT Topics ---
const char* TOPIC_TELEMETRY = "smartplant/telemetry";
const char* TOPIC_STATUS    = "smartplant/status";
const char* TOPIC_PUMP_CMD  = "smartplant/pump/cmd";

// --- 4. Verified Hardware Pinout ---
#define RAIN_POWER_PIN 33
#define RAIN_SENSOR_PIN 32
#define RAIN_ON_THRESHOLD 500
#define RAIN_OFF_THRESHOLD 200

#define SOIL_PIN 34
int soilDryRaw = 1940;
int soilWetRaw = 1050;

#define DHT_PIN 27
#define DHT_TYPE DHT22

#define DS18B20_PIN 25
#define LDR_DO_PIN 26

#define PUMP_PIN 14
#define LIGHT_PIN 13

// --- 5. Hysteresis Watering Defaults & Safety Cutoff ---
int soilStartThreshold = 30;
int soilStopThreshold  = 50;
const unsigned long MAX_PUMP_RUN_MS = 60000;

DHT dht(DHT_PIN, DHT_TYPE);
OneWire oneWire(DS18B20_PIN);
DallasTemperature soilTempSensor(&oneWire);

WiFiClientSecure espClient;
PubSubClient mqtt(espClient);

bool isRaining = false;
int wetCount = 0;
int dryCount = 0;

bool autoMode = true;
bool pumpActive = false;
unsigned long pumpStartTime = 0;
unsigned long lastTelemetryTime = 0;
float cachedSoilTemp = 0.0;

void publishStatus() {
  if (!mqtt.connected()) return;

  StaticJsonDocument<256> doc;
  doc["pump"] = pumpActive ? "ON" : "OFF";
  doc["light"] = pumpActive ? "ON" : "OFF";
  doc["mode"] = autoMode ? "AUTO" : "MANUAL";
  doc["startThreshold"] = soilStartThreshold;
  doc["stopThreshold"] = soilStopThreshold;

  char buffer[256];
  serializeJson(doc, buffer);
  mqtt.publish(TOPIC_STATUS, buffer, true);
}

void setPumpAndLight(bool state) {
  if (pumpActive == state) return;
  pumpActive = state;

  digitalWrite(PUMP_PIN, state ? HIGH : LOW);
  digitalWrite(LIGHT_PIN, state ? HIGH : LOW);

  if (state) {
    pumpStartTime = millis();
  }

  Serial.print("Actuator Update -> Pump & Light: ");
  Serial.println(state ? "ON" : "OFF");
  publishStatus();
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String msg;
  for (unsigned int i = 0; i < length; i++) {
    msg += (char)payload[i];
  }
  msg.trim();

  Serial.print("MQTT Received [");
  Serial.print(topic);
  Serial.print("]: ");
  Serial.println(msg);

  if (String(topic) == TOPIC_PUMP_CMD) {
    if (msg == "ON") {
      autoMode = false;
      setPumpAndLight(true);
      publishStatus();
    } else if (msg == "OFF") {
      autoMode = false;
      setPumpAndLight(false);
      publishStatus();
    } else if (msg == "AUTO") {
      autoMode = true;
      publishStatus();
    } else if (msg == "MANUAL") {
      autoMode = false;
      setPumpAndLight(false);
      publishStatus();
    } else if (msg.startsWith("{")) {
      StaticJsonDocument<192> cmdDoc;
      if (!deserializeJson(cmdDoc, msg)) {
        if (cmdDoc.containsKey("start")) {
          soilStartThreshold = constrain((int)cmdDoc["start"], 5, 85);
        }
        if (cmdDoc.containsKey("stop")) {
          soilStopThreshold = constrain((int)cmdDoc["stop"], soilStartThreshold + 5, 95);
        }
        if (cmdDoc.containsKey("calDry")) {
          soilDryRaw = constrain((int)cmdDoc["calDry"], 500, 4095);
        }
        if (cmdDoc.containsKey("calWet")) {
          soilWetRaw = constrain((int)cmdDoc["calWet"], 100, soilDryRaw - 100);
        }
        // Automatically engage AUTO mode when new thresholds are applied
        autoMode = true;
        publishStatus();
      }
    }
  }
}

void reconnectMQTT() {
  while (!mqtt.connected()) {
    Serial.print("Connecting to MQTT broker...");
    String clientId = "ESP32_SmartPlant_" + String((uint32_t)ESP.getEfuseMac(), HEX);

    if (mqtt.connect(clientId.c_str(), ESP_MQTT_USER, ESP_MQTT_PASS)) {
      Serial.println("Connected!");
      mqtt.subscribe(TOPIC_PUMP_CMD);
      publishStatus();
    } else {
      Serial.print("Failed, rc=");
      Serial.print(mqtt.state());
      Serial.println(" -> retrying in 2s");
      delay(2000);
    }
  }
}

int readRainSensor() {
  digitalWrite(RAIN_POWER_PIN, HIGH);
  delay(15);

  long total = 0;
  for (int i = 0; i < 16; i++) {
    total += analogRead(RAIN_SENSOR_PIN);
  }
  int rainValue = total / 16;
  digitalWrite(RAIN_POWER_PIN, LOW);

  if (!isRaining) {
    if (rainValue >= RAIN_ON_THRESHOLD) wetCount++;
    else wetCount = 0;
    if (wetCount >= 3) { isRaining = true; wetCount = 0; dryCount = 0; }
  } else {
    if (rainValue <= RAIN_OFF_THRESHOLD) dryCount++;
    else dryCount = 0;
    if (dryCount >= 3) { isRaining = false; dryCount = 0; wetCount = 0; }
  }
  return rainValue;
}

int readSoilRaw() {
  long soilSum = 0;
  for (int i = 0; i < 16; i++) {
    soilSum += analogRead(SOIL_PIN);
  }
  return soilSum / 16;
}

void setup() {
  Serial.begin(115200);

  pinMode(PUMP_PIN, OUTPUT);
  pinMode(LIGHT_PIN, OUTPUT);
  digitalWrite(PUMP_PIN, LOW);
  digitalWrite(LIGHT_PIN, LOW);

  pinMode(RAIN_POWER_PIN, OUTPUT);
  digitalWrite(RAIN_POWER_PIN, LOW);
  pinMode(RAIN_SENSOR_PIN, INPUT);
  pinMode(SOIL_PIN, INPUT);
  pinMode(LDR_DO_PIN, INPUT);

  analogReadResolution(12);
  analogSetPinAttenuation(RAIN_SENSOR_PIN, ADC_11db);
  analogSetPinAttenuation(SOIL_PIN, ADC_11db);

  dht.begin();
  soilTempSensor.begin();
  soilTempSensor.setWaitForConversion(false); // Non-blocking temperature read
  soilTempSensor.requestTemperatures();

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi Connected!");

  espClient.setInsecure();
  mqtt.setBufferSize(512);
  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
  mqtt.setCallback(mqttCallback);
}

void loop() {
  if (!mqtt.connected()) {
    reconnectMQTT();
  }
  mqtt.loop(); // Runs continuously every ~1ms for instant button response

  if (pumpActive && (millis() - pumpStartTime >= MAX_PUMP_RUN_MS)) {
    Serial.println("Safety cutoff reached -> Turning Pump & Light OFF");
    setPumpAndLight(false);
  }

  unsigned long interval = pumpActive ? 1000 : 2500;
  if (millis() - lastTelemetryTime >= interval) {
    lastTelemetryTime = millis();

    int rainRaw = readRainSensor();
    int soilRaw = readSoilRaw();
    int soilPercent = constrain(map(soilRaw, soilDryRaw, soilWetRaw, 0, 100), 0, 100);

    float humidity = dht.readHumidity();
    float airTemp = dht.readTemperature();

    // Read previous non-blocking conversion and trigger next one
    float t = soilTempSensor.getTempCByIndex(0);
    if (t != DEVICE_DISCONNECTED_C && t > -50 && t < 100) {
      cachedSoilTemp = t;
    }
    soilTempSensor.requestTemperatures();

    bool isBright = (digitalRead(LDR_DO_PIN) == LOW);

    if (autoMode) {
      if (isRaining && pumpActive) {
        setPumpAndLight(false);
      } else if (!pumpActive && !isRaining && soilPercent <= soilStartThreshold) {
        setPumpAndLight(true);
      } else if (pumpActive && soilPercent >= soilStopThreshold) {
        setPumpAndLight(false);
      }
    }

    StaticJsonDocument<320> doc;
    doc["soil"] = soilPercent;
    doc["soilRaw"] = soilRaw;
    doc["rain"] = isRaining ? "RAINING" : "DRY";
    doc["airTemp"] = isnan(airTemp) ? 0 : round(airTemp * 10) / 10.0;
    doc["humidity"] = isnan(humidity) ? 0 : round(humidity * 10) / 10.0;
    doc["soilTemp"] = round(cachedSoilTemp * 10) / 10.0;
    doc["lightEnv"] = isBright ? "BRIGHT" : "DARK";
    doc["pump"] = pumpActive ? "ON" : "OFF";
    doc["indicatorLight"] = pumpActive ? "ON" : "OFF";
    doc["mode"] = autoMode ? "AUTO" : "MANUAL";

    char jsonBuffer[320];
    serializeJson(doc, jsonBuffer);
    mqtt.publish(TOPIC_TELEMETRY, jsonBuffer);
    Serial.println(jsonBuffer);
  }
}