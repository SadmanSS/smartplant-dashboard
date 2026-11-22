
/* =========================================
   PLANTSENSE - LIVE MQTT DASHBOARD v1.1
   ESP32 + 5 SENSOR MONITORING
========================================= */


/* =========================================
   DASHBOARD ELEMENTS
========================================= */

// Soil Moisture
const moistureValue = document.getElementById("moistureValue");
const moistureBar = document.getElementById("moistureBar");
const moistureStatus = document.getElementById("moistureStatus");

// Air Temperature
const temperatureValue = document.getElementById("temperatureValue");
const temperatureStatus = document.getElementById("temperatureStatus");

// Soil Temperature (DS18B20)
const soilTemperatureValue = document.getElementById("soilTemperatureValue");
const soilTemperatureStatus = document.getElementById("soilTemperatureStatus");

// Air Humidity
const humidityValue = document.getElementById("humidityValue");
const humidityStatus = document.getElementById("humidityStatus");

// Light
const lightValue = document.getElementById("lightValue");
const lightStatus = document.getElementById("lightStatus");

// Connection
const connectionBadge = document.getElementById("connectionBadge");
const connectionText = document.getElementById("connectionText");

// System Information
const communicationValue = document.getElementById("communicationValue");
const dataStatus = document.getElementById("dataStatus");
const lastUpdate = document.getElementById("lastUpdate");

const deviceMiniStatus = document.getElementById("deviceMiniStatus");


/* =========================================
   MQTT CONFIGURATION
========================================= */

const MQTT_BROKER = "wss://broker.mqtty.com:8884/mqtt";

const MQTT_USERNAME = "mq-6e7ls2gsp3";
const MQTT_PASSWORD = "I6CG23GUZKAUD3DNNWYKXE5UU7";

const MQTT_TOPIC = "smartplant/live";

// ESP32 publishes every 2 seconds.
const DEVICE_TIMEOUT = 7000;

let lastMessageTime = 0;
let deviceIsOnline = false;


/* =========================================
   CONNECTION STATUS
========================================= */

function setConnectionStatus(status, message) {

    connectionBadge.classList.remove(
        "connected",
        "disconnected",
        "connecting"
    );

    connectionBadge.classList.add(status);

    connectionText.textContent = message;
}


/* =========================================
   SENSOR VALUE VALIDATION
========================================= */

function isValidNumber(value) {

    return value !== null &&
           value !== undefined &&
           value !== "" &&
           Number.isFinite(Number(value));
}


/* =========================================
   CLEAR DASHBOARD
========================================= */

function clearDashboard() {

    moistureValue.textContent = "--";
    moistureBar.style.width = "0%";
    moistureStatus.textContent = "No data";

    temperatureValue.textContent = "--";
    temperatureStatus.textContent = "No data";

    soilTemperatureValue.textContent = "--";
    soilTemperatureStatus.textContent = "No data";

    humidityValue.textContent = "--";
    humidityStatus.textContent = "No data";

    lightValue.textContent = "--";
    lightStatus.textContent = "No data";

    lastUpdate.textContent = "--";
}


/* =========================================
   DEVICE OFFLINE
========================================= */

function setDeviceOffline(message = "Device off") {

    deviceIsOnline = false;

    setConnectionStatus("disconnected", message);

    communicationValue.textContent = "Offline";

    dataStatus.textContent = "No sensor data";

    deviceMiniStatus.textContent = "Device off";

    clearDashboard();
}


/* =========================================
   SENSOR STATUS FUNCTIONS
========================================= */

// Soil Moisture
function getMoistureStatus(value) {

    if (value < 20) return "Very Dry";
    if (value < 35) return "Needs Water";
    if (value < 70) return "Moderate";
    if (value < 90) return "Wet";

    return "Very Wet";
}


// Air Temperature
function getTemperatureStatus(value) {

    if (value < 18) return "Cool";
    if (value <= 32) return "Normal";

    return "Hot";
}


// Soil Temperature
function getSoilTemperatureStatus(value) {

    if (value < 15) return "Cold";
    if (value <= 30) return "Normal";
    if (value <= 35) return "Warm";

    return "Hot";
}


// Air Humidity
function getHumidityStatus(value) {

    if (value < 40) return "Low";
    if (value <= 75) return "Comfortable";

    return "High";
}


/* =========================================
   UPDATE DASHBOARD
========================================= */

function updateDashboard(data) {


    // -------------------------------------
    // 1. SOIL MOISTURE
    // -------------------------------------

    if (isValidNumber(data.moisture)) {

        const moisture = Number(data.moisture);

        if (moisture >= 0 && moisture <= 100) {

            moistureValue.textContent = moisture;

            moistureBar.style.width = `${moisture}%`;

            moistureStatus.textContent =
                getMoistureStatus(moisture);

            moistureBar.parentElement.setAttribute(
                "aria-valuenow",
                moisture
            );
        }
    }


    // -------------------------------------
    // 2. AIR TEMPERATURE
    // -------------------------------------

    if (isValidNumber(data.temperature)) {

        const temperature = Number(data.temperature);

        if (temperature >= -40 && temperature <= 80) {

            temperatureValue.textContent =
                temperature.toFixed(1);

            temperatureStatus.textContent =
                getTemperatureStatus(temperature);
        }

    } else {

        temperatureValue.textContent = "--";
        temperatureStatus.textContent = "Sensor error";
    }


    // -------------------------------------
    // 3. SOIL TEMPERATURE - DS18B20
    // -------------------------------------

    if (isValidNumber(data.soilTemperature)) {

        const soilTemperature = Number(data.soilTemperature);

        if (
            soilTemperature >= -55 &&
            soilTemperature <= 125
        ) {

            soilTemperatureValue.textContent =
                soilTemperature.toFixed(2);

            soilTemperatureStatus.textContent =
                getSoilTemperatureStatus(soilTemperature);

        } else {

            soilTemperatureValue.textContent = "--";
            soilTemperatureStatus.textContent = "Invalid reading";
        }

    } else {

        soilTemperatureValue.textContent = "--";
        soilTemperatureStatus.textContent = "Sensor unavailable";
    }


    // -------------------------------------
    // 4. AIR HUMIDITY
    // -------------------------------------

    if (isValidNumber(data.humidity)) {

        const humidity = Number(data.humidity);

        if (humidity >= 0 && humidity <= 100) {

            humidityValue.textContent =
                humidity.toFixed(1);

            humidityStatus.textContent =
                getHumidityStatus(humidity);
        }

    } else {

        humidityValue.textContent = "--";
        humidityStatus.textContent = "Sensor error";
    }


    // -------------------------------------
    // 5. LIGHT SENSOR
    // -------------------------------------

    if (["Bright", "Dark"].includes(data.light)) {

        lightValue.textContent = data.light;

        lightStatus.textContent =
            data.light === "Bright"
                ? "Light detected"
                : "Low light";

    } else {

        lightValue.textContent = "--";
        lightStatus.textContent = "Sensor error";
    }


    // -------------------------------------
    // 6. LAST UPDATE
    // -------------------------------------

    lastUpdate.textContent =
        new Date().toLocaleTimeString();


    // -------------------------------------
    // 7. DEVICE STATUS
    // -------------------------------------

    setConnectionStatus("connected", "Device connected");

    communicationValue.textContent = "Live";

    dataStatus.textContent = "Receiving live sensor data";

    deviceMiniStatus.textContent = "Device online";

    deviceIsOnline = true;
}


/* =========================================
   INITIAL DASHBOARD STATE
========================================= */

clearDashboard();

setDeviceOffline("Connecting...");

communicationValue.textContent = "Connecting";

dataStatus.textContent = "Connecting to MQTT";


/* =========================================
   CONNECT TO MQTT BROKER
========================================= */

const client = mqtt.connect(MQTT_BROKER, {

    username: MQTT_USERNAME,

    password: MQTT_PASSWORD,

    clientId:
        "PlantSenseWeb_" +
        Math.random().toString(16).substring(2, 10),

    clean: true,

    connectTimeout: 10000,

    reconnectPeriod: 3000
});


/* =========================================
   MQTT CONNECTED
========================================= */

client.on("connect", function () {

    console.log("Connected to mqtty!");

    setConnectionStatus("connecting", "Waiting for device...");

    communicationValue.textContent = "MQTT connected";

    dataStatus.textContent = "Waiting for sensor data";


    client.subscribe(MQTT_TOPIC, function (error) {

        if (error) {

            console.error("Subscription failed:", error);

            dataStatus.textContent = "Subscription failed";

        } else {

            console.log("Subscribed to:", MQTT_TOPIC);
        }
    });
});


/* =========================================
   RECEIVE SENSOR DATA
========================================= */

client.on("message", function (topic, message) {

    if (topic !== MQTT_TOPIC) return;

    try {

        const data = JSON.parse(message.toString());

        console.log("Received sensor data:", data);


        // ---------------------------------
        // VALIDATE REQUIRED SENSOR DATA
        // ---------------------------------

        const moisture = Number(data.moisture);

        const validMoisture =
            isValidNumber(data.moisture) &&
            moisture >= 0 &&
            moisture <= 100;

        const validLight =
            ["Bright", "Dark"].includes(data.light);

        const validPayload =
            validMoisture && validLight;


        if (!validPayload) {

            console.error("Invalid MQTT payload:", data);

            return;
        }


        // ---------------------------------
        // RECORD LATEST MESSAGE
        // ---------------------------------

        lastMessageTime = Date.now();


        // ---------------------------------
        // UPDATE DASHBOARD
        // ---------------------------------

        updateDashboard({

            moisture: data.moisture,

            temperature: data.temperature,

            soilTemperature: data.soilTemperature,

            humidity: data.humidity,

            light: data.light

        });

    } catch (error) {

        console.error("Invalid MQTT message:", error);
    }
});


/* =========================================
   DEVICE ONLINE/OFFLINE DETECTION
========================================= */

setInterval(function () {

    const messageExpired =

        lastMessageTime === 0 ||

        Date.now() - lastMessageTime > DEVICE_TIMEOUT;


    if (messageExpired) {

        if (deviceIsOnline) {

            console.log("ESP32 is no longer sending data");
        }

        setDeviceOffline(
            client.connected
                ? "Device off"
                : "Disconnected"
        );
    }

}, 1000);


/* =========================================
   MQTT CONNECTION EVENTS
========================================= */

client.on("offline", function () {

    console.log("MQTT client offline");

    setDeviceOffline("Disconnected");
});


client.on("close", function () {

    console.log("MQTT connection closed");

    setDeviceOffline("Disconnected");
});


client.on("error", function (error) {

    console.error("MQTT error:", error);

    dataStatus.textContent = "Connection error";

    setDeviceOffline("Connection error");
});
