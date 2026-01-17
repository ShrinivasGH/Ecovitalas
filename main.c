#include <ESP8266WiFi.h>
#include <Adafruit_Sensor.h>
#include <DHT.h>
#include <DHT_U.h>
#include <PulseSensorPlayground.h>

// WiFi Credentials
const char* ssid = "shrinivas";          // Replace with your WiFi SSID
const char* password = "12345678";  // Replace with your WiFi password

// ThingSpeak API Details
const char* server = "api.thingspeak.com";
const char* apiKey = "NLZZX0WORNA9C1UL";  // Replace with your Write API Key

// Pin Definitions
#define DHTPIN D4          // DHT11 data pin (GPIO2)
#define DHTTYPE DHT11      // DHT11 sensor type
#define PulsePin A0        // Pulse sensor signal pin
#define MQ3Pin A0          // MQ-3 gas sensor analog pin

// DHT11 Setup
DHT dht(DHTPIN, DHTTYPE);

// Pulse Sensor Setup
PulseSensorPlayground pulseSensor;
const int Threshold = 100;  // Adjust based on your sensor and setup

// WiFi Client
WiFiClient client;

void setup() {
  Serial.begin(115200);  // Set baud rate for NodeMCU

  // Initialize WiFi
  Serial.println("Connecting to WiFi...");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
  }
  Serial.println("\nConnected to WiFi!");

  // Initialize DHT11 Sensor
  dht.begin();
  Serial.println("DHT11 Sensor Initialized");

  // Initialize Pulse Sensor
  pulseSensor.analogInput(PulsePin);
  pulseSensor.setThreshold(Threshold);

  if (pulseSensor.begin()) {
    Serial.println("Pulse Sensor Initialized");
  }

  // Initialize MQ-3 Gas Sensor
  pinMode(MQ3Pin, INPUT);
  Serial.println("MQ-3 Gas Sensor Initialized");
}

void loop() {
  // Reading DHT11 (Temperature and Humidity)
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();
  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("Failed to read from DHT11 sensor!");
  } else {
    Serial.print("Temperature: ");
    Serial.print(temperature);
    Serial.println("°C");
    Serial.print("Humidity: ");
    Serial.print(humidity);
    Serial.println("%");
  }

  // Reading Pulse Sensor
  int myBPM = pulseSensor.getBeatsPerMinute();
  Serial.print("BPM: ");
  Serial.println(myBPM);

  // Reading MQ-3 Gas Sensor
  int gasValue = analogRead(MQ3Pin);
  float gasVoltage = gasValue * (3.3 / 1023.0);  // Convert to voltage (3.3V system)
  Serial.print("Gas Sensor Value: ");
  Serial.print(gasValue);
  Serial.print(" (Voltage: ");
  Serial.print(gasVoltage);
  Serial.println("V)");

  // Send Data to ThingSpeak
  if (client.connect(server, 80)) {
    String postData = "api_key=" + String(apiKey) +
                      "&field1=" + String(temperature) +
                      "&field2=" + String(humidity) +
                      "&field3=" + String(myBPM) +
                      "&field4=" + String(gasVoltage);

    client.print("POST /update HTTP/1.1\n");
    client.print("Host: api.thingspeak.com\n");
    client.print("Connection: close\n");
    client.print("Content-Type: application/x-www-form-urlencoded\n");
    client.print("Content-Length: " + String(postData.length()) + "\n\n");
    client.print(postData);

    Serial.println("Data sent to ThingSpeak!");
    client.stop();
  } else {
    Serial.println(".");
  }

  // Delay for ThingSpeak's minimum update interval (15 seconds)
  delay(5000);
}
