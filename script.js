
// =====================================
// SMART PLANT - LIVE MQTT DASHBOARD
// =====================================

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

const lastUpdate = document.getElementById("lastUpdate");

const connectionBadge = document.getElementById("connectionBadge");
const connectionText = document.getElementById("connectionText");
const communicationValue = document.getElementById("communicationValue");
const dataStatus = document.getElementById("dataStatus");

// =====================================
// MQTT CONFIGURATION
// =====================================

const MQTT_BROKER = "wss://broker.mqtty.com:8884/mqtt";

const MQTT_USERNAME = "mq-ehllypylep";
const MQTT_PASSWORD = "U5LBHZ2V5PVKQ5NP7R43IEP7GM";

const MQTT_TOPIC = "smartplant/live";

// =====================================
// SENSOR STATUS FUNCTIONS
// =====================================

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

// =====================================
// UPDATE DASHBOARD
// =====================================

function updateDashboard(data) {

    // Soil moisture
    moistureValue.textContent = data.moisture;
    moistureBar.style.width = `${data.moisture}%`;
    moistureStatus.textContent = getMoistureStatus(data.moisture);

    // Temperature
    temperatureValue.textContent = Number(data.temperature).toFixed(1);
    temperatureStatus.textContent = getTemperatureStatus(data.temperature);

    // Humidity
    humidityValue.textContent = Number(data.humidity).toFixed(1);
    humidityStatus.textContent = getHumidityStatus(data.humidity);

    // Light
    lightValue.textContent = data.light;
    lightStatus.textContent =
        data.light === "Bright" ? "Light detected" : "Low light";

    // Last update time
    lastUpdate.textContent = new Date().toLocaleTimeString();

    dataStatus.textContent = "Receiving live sensor data";
    communicationValue.textContent = "Live";
}

// =====================================
// CONNECT TO MQTT BROKER
// =====================================

connectionText.textContent = "Connecting to MQTT...";
connectionBadge.textContent = "Connecting";

const client = mqtt.connect(MQTT_BROKER, {
    username: MQTT_USERNAME,
    password: MQTT_PASSWORD,
    clientId: "SmartPlantWeb_" + Math.random().toString(16).substring(2, 10),
    clean: true,
    connectTimeout: 10000,
    reconnectPeriod: 3000
});

// Connection successful
client.on("connect", function () {

    console.log("Connected to mqtty!");

    connectionBadge.textContent = "Connected";
    connectionText.textContent = "Connected to MQTT broker";

    client.subscribe(MQTT_TOPIC, function (error) {

        if (error) {
            console.error("Subscription error:", error);
            dataStatus.textContent = "Subscription failed";
        } else {
            console.log("Subscribed to:", MQTT_TOPIC);
            dataStatus.textContent = "Waiting for sensor data...";
        }

    });

});

// Receive sensor data
client.on("message", function (topic, message) {

    if (topic !== MQTT_TOPIC) return;

    try {

        const sensorData = JSON.parse(message.toString());

        console.log("Received sensor data:", sensorData);

        updateDashboard(sensorData);

    } catch (error) {

        console.error("Invalid sensor data:", error);

    }

});

// Connection lost
client.on("offline", function () {

    connectionBadge.textContent = "Offline";
    connectionText.textContent = "MQTT connection offline";

});

// Connection error
client.on("error", function (error) {

    console.error("MQTT error:", error);

    connectionText.textContent = "MQTT connection error";

});
