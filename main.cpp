#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>
#include <ArduinoJson.h>

// Pin configuration
#define DHTPIN 15
#define DHTTYPE DHT22
#define LED_PIN 2

// Wokwi Wi-Fi simulator settings
const char* ssid = "Wokwi-GUEST";
const char* password = "";

// MQTT Broker settings (using public HiveMQ for testing)
const char* mqtt_server = "broker.hivemq.com";
const int mqtt_port = 1883;
const char* client_id = "ESP32_ColdChain_Client_1029"; // Unique client ID

// MQTT Topics
const char* topic_telemetry = "cargo/container_1/telemetry";
const char* topic_alerts = "cargo/container_1/alerts";

DHT dht(DHTPIN, DHTTYPE);
WiFiClient espClient;
PubSubClient client(espClient);

unsigned long lastMsgTime = 0;
const long interval = 3000; // Send data every 3 seconds

void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Connecting to Wi-Fi: ");
  Serial.println(ssid);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.println("Wi-Fi connected!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

// Callback function to handle incoming MQTT messages (commands from Node-RED)
void callback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Message arrived in topic [");
  Serial.print(topic);
  Serial.print("]: ");
  
  String message = "";
  for (int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  Serial.println(message);

  // LED control logic (checking alert command)
  if (String(topic) == topic_alerts) {
    if (message == "ON") {
      digitalWrite(LED_PIN, HIGH); // Turn on the alert LED
      Serial.println("⚠️ ALERT! LED turned ON.");
    } else if (message == "OFF") {
      digitalWrite(LED_PIN, LOW);  // Turn off the LED
      Serial.println("✅ Normalization. LED turned OFF.");
    }
  }
}

void reconnect() {
  // Loop until we're reconnected to the broker
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    if (client.connect(client_id)) {
      Serial.println("connected successfully!");
      // Subscribe to the alert topic
      client.subscribe(topic_alerts);
      Serial.print("Subscribed to topic: ");
      Serial.println(topic_alerts);
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" Trying again in 5 seconds...");
      delay(5000);
    }
  }
}

void setup() {
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW); // LED is off by default
  
  Serial.begin(115200);
  dht.begin();
  
  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback); // Register the callback handler
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  unsigned long now = millis();
  if (now - lastMsgTime > interval) {
    lastMsgTime = now;

    // Read sensor values
    float h = dht.readHumidity();
    float t = dht.readTemperature();

    // Check if any reads failed
    if (isnan(h) || isnan(t)) {
      Serial.println("Failed to read from DHT22 sensor!");
      return;
    }

    // Create JSON document for sending
    StaticJsonDocument<200> doc;
    doc["container_id"] = "REU-1029";
    doc["temperature"] = serialized(String(t, 1)); // Format to 1 decimal place
    doc["humidity"] = serialized(String(h, 1));
    doc["timestamp"] = now / 1000; // Simulate timestamp (uptime in seconds)

    char buffer[200];
    serializeJson(doc, buffer);

    // Publish to MQTT
    Serial.print("Sending data: ");
    Serial.println(buffer);
    client.publish(topic_telemetry, buffer);
  }
}