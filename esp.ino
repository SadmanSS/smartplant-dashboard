
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include "DHT.h"
#include <OneWire.h>
#include <DallasTemperature.h>

// ==========================================
// 1. WIFI CONFIGURATION
// ==========================================

const char* WIFI_SSID = "YOUR_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// ==========================================
// 2. MQTT CONFIGURATION
// ==========================================

const char* MQTT_SERVER = "broker.mqtty.com";
const int MQTT_PORT = 8883;

const char* MQTT_USERNAME = "YOUR_MQTT_USERNAME";
const char* MQTT_PASSWORD = "YOUR_MQTT_PASSWORD";

const char* MQTT_TOPIC = "smartplant/live";

// ==========================================
// 3. SENSOR PINS
// ==========================================

#define SOIL_PIN 34

#define DHTPIN 27
#define DHTTYPE DHT22

#define LDR_PIN 26

#define DS18B20_PIN 25

// Rain sensor plate
#define RAIN_POWER_PIN 33
#define RAIN_SENSOR_PIN 32

// ==========================================
// 4. RAIN SENSOR CALIBRATION
// ==========================================

#define RAIN_ON_THRESHOLD 500
#define RAIN_OFF_THRESHOLD 200

bool isRaining = false;

int wetCount = 0;
int dryCount = 0;

// ==========================================
// 5. SENSOR OBJECTS
// ==========================================

DHT dht(DHTPIN, DHTTYPE);

OneWire oneWire(DS18B20_PIN);
DallasTemperature soilTempSensor(&oneWire);

WiFiClientSecure espClient;
PubSubClient mqtt(espClient);

// ==========================================
// 6. SSL ROOT CERTIFICATE
// ==========================================

const char* root_ca = R"EOF(-----BEGIN CERTIFICATE-----
MIIFazCCA1OgAwIBAgIRAIIQz7DSQONZRGPgu2OCiwAwDQYJKoZIhvcNAQELBQAw
TzELMAkGA1UEBhMCVVMxKTAnBgNVBAoTIEludGVybmV0IFNlY3VyaXR5IFJlc2Vh
cmNoIEdyb3VwMRUwEwYDVQQDEwxJU1JHIFJvb3QgWDEwHhcNMTUwNjA0MTEwNDM4
WhcNMzUwNjA0MTEwNDM4WjBPMQswCQYDVQQGEwJVUzEpMCcGA1UEChMgSW50ZXJu
ZXQgU2VjdXJpdHkgUmVzZWFyY2ggR3JvdXAxFTATBgNVBAMTDElTUkcgUm9vdCBY
MTCCAiIwDQYJKoZIhvcNAQEBBQADggIPADCCAgoCggIBAK3oJHP0FDfzm54rVygc
h77ct984kIxuPOZXoHj3dcKi/vVqbvYATyjb3miGbESTtrFj/RQSa78f0uoxmyF+
0TM8ukj13Xnfs7j/EvEhmkvBioZxaUpmZmyPfjxwv60pIgbz5MDmgK7iS4+3mX6U
A5/TR5d8mUgjU+g4rk8Kb4Mu0UlXjIB0ttov0DiNewNwIRt18jA8+o+u3dpjq+sW
T8KOEUt+zwvo/7V3LvSye0rgTBIlDHCNAymg4VMk7BPZ7hm/ELNKjD+Jo2FR3qyH
B5T0Y3HsLuJvW5iB4YlcNHlsdu87kGJ55tukmi8mxdAQ4Q7e2RCOFvu396j3x+UC
B5iPNgiV5+I3lg02dZ77DnKxHZu8A/lJBdiB3QW0KtZB6awBdpUKD9jf1b0SHzUv
KBds0pjBqAlkd25HN7rOrFleaJ1/ctaJxQZBKT5ZPt0m9STJEadao0xAH0ahmbWn
OlFuhjuefXKnEgV4We0+UXgVCwOPjdAvBbI+e0ocS3MFEvzG6uBQE3xDk3SzynTn
jh8BCNAw1FtxNrQHusEwMFxIt4I7mKZ9YIqioymCzLq9gwQbooMDQaHWBfEbwrbw
qHyGO0aoSCqI3Haadr8faqU9GY/rOPNk3sgrDQoo//fb4hVC1CLQJ13hef4Y53CI
rU7m2Ys6xt0nUW7/vGT1M0NPAgMBAAGjQjBAMA4GA1UdDwEB/wQEAwIBBjAPBgNV
HRMBAf8EBTADAQH/MB0GA1UdDgQWBBR5tFnme7bl5AFzgAiIyBpY9umbbjANBgkq
hkiG9w0BAQsFAAOCAgEAVR9YqbyyqFDQDLHYGmkgJykIrGF1XIpu+ILlaS/V9lZL
ubhzEFnTIZd+50xx+7LSYK05qAvqFyFWhfFQDlnrzuBZ6brJFe+GnY+EgPbk6ZGQ
3BebYhtF8GaV0nxvwuo77x/Py9auJ/GpsMiu/X1+mvoiBOv/2X/qkSsisRcOj/KK
NFtY2PwByVS5uCbMiogziUwthDyC3+6WVwW6LLv3xLfHTjuCvjHIInNzktHCgKQ5
ORAzI4JMPJ+GslWYHb4phowim57iaztXOoJwTdwJx4nLCgdNbOhdjsnvzqvHu7Ur
TkXWStAmzOVyyghqpZXjFaH3pO3JLF+l+/+sKAIuvtd7u+Nxe5AW0wdeRlN8NwdC
jNPElpzVmbUq4JUagEiuTDkHzsxHpFKVK7q4+63SM1N95R1NbdWhscdCb+ZAJzVc
oyi3B43njTOQ5yOf+1CceWxG1bQVs5ZufpsMljq4Ui0/1lvh+wjChP4kqKOJ2qxq
4RgqsahDYVvTH9w7jXbyLeiNdd8XM2w9U/t7y0Ff/9yi0GE44Za4rF2LN9d11TPA
mRGunUHBcnWEvgJBQl9nJEiU0Zsnvgc/ubhPgXRR4Xq37Z0j4r7g1SgEEzwxA57d
emyPxgcYxn/eR44/KJ4EBs+lVDR3veyJm+kXQ99b21/+jh5Xos1AnX5iItreGCc=
-----END CERTIFICATE-----
)EOF";

// ==========================================
// 7. TIMING
// ==========================================

unsigned long lastPublish = 0;

const unsigned long publishInterval = 2000;

// ==========================================
// 8. WIFI CONNECTION
// ==========================================

void connectWiFi() {

  Serial.print("Connecting to WiFi");

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi connected!");

  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
}

// ==========================================
// 9. MQTT CONNECTION
// ==========================================

void reconnectMQTT() {

  while (!mqtt.connected()) {

    Serial.print("Connecting to MQTT...");

    const char* clientId = "SmartPlant-ESP32-01";

    if (mqtt.connect(clientId, MQTT_USERNAME, MQTT_PASSWORD)) {

      Serial.println("Connected!");

    } else {

      Serial.print("Failed, state: ");
      Serial.println(mqtt.state());

      delay(3000);
    }
  }
}

// ==========================================
// 10. READ RAIN SENSOR
// ==========================================

int readRainSensor() {

  // Temporarily power the rain plate
  digitalWrite(RAIN_POWER_PIN, HIGH);

  delay(100);

  int total = 0;

  // Take 100 readings
  for (int i = 0; i < 100; i++) {

    total += analogRead(RAIN_SENSOR_PIN);

    delay(5);
  }

  int rainValue = total / 100;

  // Turn off rain plate power
  digitalWrite(RAIN_POWER_PIN, LOW);

  // Rain detection with hysteresis
  if (!isRaining) {

    if (rainValue >= RAIN_ON_THRESHOLD) {
      wetCount++;
    } else {
      wetCount = 0;
    }

    if (wetCount >= 3) {

      isRaining = true;

      wetCount = 0;
      dryCount = 0;
    }

  } else {

    if (rainValue <= RAIN_OFF_THRESHOLD) {
      dryCount++;
    } else {
      dryCount = 0;
    }

    if (dryCount >= 3) {

      isRaining = false;

      dryCount = 0;
      wetCount = 0;
    }
  }

  return rainValue;
}

// ==========================================
// 11. SETUP
// ==========================================

void setup() {

  Serial.begin(115200);

  // Initialize DHT22
  dht.begin();

  // Initialize DS18B20
  soilTempSensor.begin();

  // Initialize LDR
  pinMode(LDR_PIN, INPUT);

  // Initialize rain sensor
  pinMode(RAIN_POWER_PIN, OUTPUT);
  digitalWrite(RAIN_POWER_PIN, LOW);

  pinMode(RAIN_SENSOR_PIN, INPUT);

  analogReadResolution(12);
  analogSetPinAttenuation(RAIN_SENSOR_PIN, ADC_11db);

  // Connect WiFi
  connectWiFi();

  // SSL certificate
  espClient.setCACert(root_ca);

  // MQTT
  mqtt.setServer(MQTT_SERVER, MQTT_PORT);
  mqtt.setBufferSize(512);

  Serial.println("\nPlantSense system initialized!");
  Serial.println("All six sensors ready.");
}

// ==========================================
// 12. MAIN LOOP
// ==========================================

void loop() {

  // Check WiFi
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }

  // Check MQTT
  if (!mqtt.connected()) {
    reconnectMQTT();
  }

  mqtt.loop();

  // Publish every 2 seconds
  if (millis() - lastPublish >= publishInterval) {

    lastPublish = millis();

    // --------------------------------------
    // 1. SOIL MOISTURE
    // --------------------------------------

    int soilRaw = analogRead(SOIL_PIN);

    // Calibration: dry = 2600, wet = 1800
    int moisture = map(soilRaw, 2600, 1800, 0, 100);

    moisture = constrain(moisture, 0, 100);

    // --------------------------------------
    // 2. DHT22
    // --------------------------------------

    float temperature = dht.readTemperature();
    float humidity = dht.readHumidity();

    char airTempText[16];
    char humidityText[16];

    if (isnan(temperature) || isnan(humidity)) {

      Serial.println("DHT22 reading failed!");

      strcpy(airTempText, "null");
      strcpy(humidityText, "null");

    } else {

      snprintf(airTempText, sizeof(airTempText), "%.1f", temperature);

      snprintf(humidityText, sizeof(humidityText), "%.1f", humidity);
    }

    // --------------------------------------
    // 3. LDR LIGHT SENSOR
    // --------------------------------------

    int ldrValue = digitalRead(LDR_PIN);

    String light = (ldrValue == LOW) ? "Bright" : "Dark";

    // --------------------------------------
    // 4. DS18B20 SOIL TEMPERATURE
    // --------------------------------------

    soilTempSensor.requestTemperatures();

    float soilTemperature = soilTempSensor.getTempCByIndex(0);

    char soilTempText[16];

    if (soilTemperature == DEVICE_DISCONNECTED_C ||
        isnan(soilTemperature)) {

      Serial.println("DS18B20 reading failed!");

      strcpy(soilTempText, "null");

    } else {

      snprintf(
        soilTempText,
        sizeof(soilTempText),
        "%.2f",
        soilTemperature
      );
    }

    // --------------------------------------
    // 5. RAIN SENSOR
    // --------------------------------------

    int rainRaw = readRainSensor();

    const char* rainStatus = isRaining
      ? "RAINING"
      : "NOT RAINING";

    // --------------------------------------
    // 6. CREATE JSON PAYLOAD
    // --------------------------------------

    char payload[512];

    snprintf(
      payload,
      sizeof(payload),

      "{\"moisture\":%d,"
      "\"temperature\":%s,"
      "\"humidity\":%s,"
      "\"light\":\"%s\","
      "\"soilTemperature\":%s,"
      "\"rainRaw\":%d,"
      "\"rainStatus\":\"%s\"}",

      moisture,
      airTempText,
      humidityText,
      light.c_str(),
      soilTempText,
      rainRaw,
      rainStatus
    );

    // --------------------------------------
    // 7. SERIAL MONITOR
    // --------------------------------------

    Serial.println("\n========== PLANTSENSE ==========");

    Serial.print("Soil Moisture: ");
    Serial.print(moisture);
    Serial.println("%");

    Serial.print("Air Temperature: ");
    Serial.print(airTempText);
    Serial.println(" C");

    Serial.print("Air Humidity: ");
    Serial.print(humidityText);
    Serial.println("%");

    Serial.print("Light: ");
    Serial.println(light);

    Serial.print("Soil Temperature: ");
    Serial.print(soilTempText);
    Serial.println(" C");

    Serial.print("Rain Raw Value: ");
    Serial.println(rainRaw);

    Serial.print("Rain Status: ");
    Serial.println(rainStatus);

    Serial.println("================================");

    Serial.print("MQTT Payload: ");
    Serial.println(payload);

    // --------------------------------------
    // 8. PUBLISH TO MQTT
    // --------------------------------------

    if (mqtt.publish(MQTT_TOPIC, payload, false)) {

      Serial.println("MQTT Published Successfully!");

    } else {

      Serial.println("MQTT Publish Failed!");
    }
  }
}
