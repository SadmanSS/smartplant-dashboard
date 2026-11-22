
/* =========================================
   PLANTSENSE - LIVE MQTT DASHBOARD
========================================= */

// Dashboard elements
const moistureValue = document.getElementById("moistureValue");
const moistureBar = document.getElementById("moistureBar");
const moistureStatus = document.getElementById("moistureStatus");

const temperatureValue = document.getElementById("temperatureValue");
const temperatureStatus = document.getElementById("temperatureStatus");

const humidityValue = document.getElementById("humidityValue");
const humidityStatus = document.getElementById("humidityStatus");

const lightValue = document.getElementById("lightValue");
const lightStatus = document.getElementById("lightStatus");

const connectionBadge = document.getElementById("connectionBadge");
const connectionText = document.getElementById("connectionText");

const communicationValue = document.getElementById("communicationValue");
const dataStatus = document.getElementById("dataStatus");
const lastUpdate = document.getElementById("lastUpdate");

const deviceMiniStatus = document.getElementById("deviceMiniStatus");


/* =========================================
   MQTT CONFIGURATION
========================================= */

const MQTT_BROKER = "wss://broker.mqtty.com:8884/mqtt";

const MQTT_USERNAME = "mq-ehllypylep";
const MQTT_PASSWORD = "U5LBHZ2V5PVKQ5NP7R43IEP7GM";

const MQTT_TOPIC = "smartplant/live";

// ESP32 publishes every 2 seconds.
// If no message arrives for 7 seconds,
// consider the device offline.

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
   CLEAR SENSOR VALUES
========================================= */

function clearDashboard() {

    moistureValue.textContent = "--";
    moistureBar.style.width = "0%";
    moistureStatus.textContent = "No data";

    temperatureValue.textContent = "--";
    temperatureStatus.textContent = "No data";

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

function getMoistureStatus(value) {

    if (value < 20) return "Very Dry";
    if (value < 35) return "Needs Water";
    if (value < 70) return "Moderate";
    if (value < 90) return "Wet";

    return "Very Wet";
}


function getTemperatureStatus(value) {

    if (value < 18) return "Cool";
    if (value <= 32) return "Normal";

    return "Hot";
}


function getHumidityStatus(value) {

    if (value < 40) return "Low";
    if (value <= 75) return "Comfortable";

    return "High";
}


/* =========================================
   UPDATE DASHBOARD WITH REAL SENSOR DATA
========================================= */

function updateDashboard(data) {

    // Soil moisture
    moistureValue.textContent = data.moisture;

    moistureBar.style.width = `${data.moisture}%`;

    moistureStatus.textContent =
        getMoistureStatus(data.moisture);


    // Temperature
    temperatureValue.textContent =
        Number(data.temperature).toFixed(1);

    temperatureStatus.textContent =
        getTemperatureStatus(Number(data.temperature));


    // Air humidity
    humidityValue.textContent =
        Number(data.humidity).toFixed(1);

    humidityStatus.textContent =
        getHumidityStatus(Number(data.humidity));


    // Light
    lightValue.textContent = data.light;

    lightStatus.textContent =
        data.light === "Bright"
            ? "Light detected"
            : "Low light";


    // Last update
    lastUpdate.textContent =
        new Date().toLocaleTimeString();


    // Device status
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


    // Subscribe to live sensor topic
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


        // Validate incoming data
        const moisture = Number(data.moisture);
        const temperature = Number(data.temperature);
        const humidity = Number(data.humidity);

        const validData =

            Number.isFinite(moisture) &&
            Number.isFinite(temperature) &&
            Number.isFinite(humidity) &&

            moisture >= 0 &&
            moisture <= 100 &&

            humidity >= 0 &&
            humidity <= 100 &&

            temperature >= -40 &&
            temperature <= 80 &&

            ["Bright", "Dark"].includes(data.light);


        if (!validData) {

            console.error("Invalid sensor readings:", data);

            return;

        }


        // Record latest valid message time
        lastMessageTime = Date.now();


        // Update dashboard
        updateDashboard({

            moisture: moisture,

            temperature: temperature,

            humidity: humidity,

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
