/**
   ESP32 + DHT22 + I2C LCD + Buzzer + MQTT (Node-RED Ready)
   Updated: Added Fresh Bags Calculation & Publishing
*/

#include "DHTesp.h"
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <WiFi.h>
#include <PubSubClient.h> 

// ==========================================
// NETWORK & MQTT SETTINGS
// ==========================================
const char* ssid     = "Wokwi-GUEST";
const char* password = "";
const char* mqtt_server = "test.mosquitto.org";

// TOPICS 
const char* topic_temp          = "student123/bloodbank/temp";
const char* topic_humid         = "student123/bloodbank/humidity";
const char* topic_bags_total    = "student123/bloodbank/bags_total";
const char* topic_bags_expired  = "student123/bloodbank/bags_expired";
const char* topic_bags_fresh    = "student123/bloodbank/bags_fresh"; // NEW TOPIC
const char* topic_led_control   = "student123/bloodbank/control/led"; 
const char* topic_inv_control   = "student123/bloodbank/control/inventory"; 

// ==========================================
// PIN DEFINITIONS
// ==========================================
const int DHT_PIN      = 15;
const int BUZZER_PIN   = 13;
const int LED_PIN      = 2;   
const int BUTTON_ADD   = 12;  
const int BUTTON_REMOVE= 14;  

// ==========================================
// GLOBALS
// ==========================================
DHTesp dhtSensor;
LiquidCrystal_I2C lcd(0x27, 16, 2);
WiFiClient espClient;
PubSubClient client(espClient);

// Thresholds
const float TEMP_LOW   = 2.0;
const float TEMP_HIGH  = 6.0;

// Shelf life (10 seconds = 10 days for simulation)
const unsigned long SHELF_LIFE = 10;

struct BloodBag {
  String id;
  unsigned long storedTime;
};
const int MAX_BLOODBAGS = 20;
BloodBag bloodBags[MAX_BLOODBAGS];
int bloodBagCount = 0;

// ==========================================
// HELPER FUNCTIONS
// ==========================================

void addBloodBag(String id) {
  if (bloodBagCount < MAX_BLOODBAGS) {
    bloodBags[bloodBagCount].id = id;
    bloodBags[bloodBagCount].storedTime = millis();
    bloodBagCount++;
    Serial.println("Added: " + id);
  } else {
    Serial.println("Inventory Full!");
  }
}

void removeOldestBag() {
  if (bloodBagCount > 0) {
    Serial.println("Removing oldest: " + bloodBags[0].id);
    for (int j = 0; j < bloodBagCount - 1; j++) {
      bloodBags[j] = bloodBags[j + 1];
    }
    bloodBagCount--;
  }
}

void removeExpiredBags() {
  unsigned long currentTime = millis();
  for (int i = 0; i < bloodBagCount; ) {
    unsigned long age = (currentTime - bloodBags[i].storedTime) / 1000;
    if (age >= SHELF_LIFE) {
      Serial.println("Removing Expired: " + bloodBags[i].id);
      for (int j = i; j < bloodBagCount - 1; j++) {
        bloodBags[j] = bloodBags[j + 1];
      }
      bloodBagCount--;
    } else {
      i++;
    }
  }
}

int countExpiredBags() {
  int expiredCount = 0;
  unsigned long currentTime = millis(); // Current time in ms
  
  for (int i = 0; i < bloodBagCount; i++) {
    // Calculate age in SECONDS
    unsigned long ageSeconds = (currentTime - bloodBags[i].storedTime) / 1000; 
    
    if (ageSeconds >= SHELF_LIFE) {
      expiredCount++;
    }
  }
  return expiredCount;
}

// MQTT Callback
void callback(char* topic, byte* payload, unsigned int length) {
  String messageTemp;
  for (int i = 0; i < length; i++) messageTemp += (char)payload[i];
  
  Serial.print("Msg ["); Serial.print(topic); Serial.print("]: "); Serial.println(messageTemp);

  if (String(topic) == topic_led_control) {
    if (messageTemp == "true" || messageTemp == "1") digitalWrite(LED_PIN, HIGH);
    else digitalWrite(LED_PIN, LOW);
  }

  if (String(topic) == topic_inv_control) {
    if (messageTemp == "add") addBloodBag("RemoteBag"); 
    else if (messageTemp == "remove") removeOldestBag(); 
    
    // Instant update after remote command
    client.publish(topic_bags_total, String(bloodBagCount).c_str());
  }
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Connecting to MQTT...");
    String clientId = "ESP32_BB_" + String(random(0xffff), HEX);
    
    if (client.connect(clientId.c_str())) {
      Serial.println("Connected");
      client.subscribe(topic_led_control);
      client.subscribe(topic_inv_control);
    } else {
      Serial.print("failed, rc="); Serial.print(client.state());
      Serial.println(" retry in 5s");
      delay(5000);
    }
  }
}

// ==========================================
// MAIN SETUP & LOOP
// ==========================================
void setup() {
  Serial.begin(115200);
  dhtSensor.setup(DHT_PIN, DHTesp::DHT22);
  lcd.init(); lcd.backlight();
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT); 
  pinMode(BUTTON_ADD, INPUT_PULLUP);
  pinMode(BUTTON_REMOVE, INPUT_PULLUP);

  WiFi.begin(ssid, password);
  while(WiFi.status() != WL_CONNECTED){ delay(500); Serial.print("."); }
  Serial.println("\nWiFi Connected");

  client.setServer(mqtt_server, 1883);
  client.setCallback(callback); 
  
  lcd.setCursor(0, 0); lcd.print("System Online");
  delay(1000); lcd.clear();
}

void loop() {
  if (!client.connected()) reconnect();
  client.loop(); 

  // Manual Buttons
  if (digitalRead(BUTTON_ADD) == LOW) {
    addBloodBag("LocalBag");
    delay(250); 
  }
  if (digitalRead(BUTTON_REMOVE) == LOW) {
    removeExpiredBags();
    delay(250); 
  }
  
  // Periodic Updates (Every 2 sec)
  static unsigned long lastMsg = 0;
  if (millis() - lastMsg > 2000) {
    lastMsg = millis();
    
    TempAndHumidity data = dhtSensor.getTempAndHumidity();
    
    // --- CALCULATIONS ---
    int expiredCount = countExpiredBags();
    int freshCount = bloodBagCount - expiredCount; // Fresh = Total - Expired

    // --- LCD UPDATE ---
    // Row 0: Temp & Total Bags
    lcd.setCursor(0, 0);
    lcd.print("T:" + String(data.temperature, 1) + "C  Total:" + String(bloodBagCount) + " ");
    
    // Row 1: Humidity, Fresh, Expired (Fits 16 chars: "H:50% Fr:5 Ex:1 ")
    lcd.setCursor(0, 1);
    lcd.printf("H:%.0f%% Fr:%d Ex:%d ", data.humidity, freshCount, expiredCount);

    // --- ALARM ---
    if (data.temperature < TEMP_LOW || data.temperature > TEMP_HIGH) tone(BUZZER_PIN, 1000); 
    else noTone(BUZZER_PIN);

    // --- MQTT PUBLISH ---
    client.publish(topic_temp, String(data.temperature, 2).c_str());
    client.publish(topic_humid, String(data.humidity, 1).c_str());
    client.publish(topic_bags_total, String(bloodBagCount).c_str());
    client.publish(topic_bags_expired, String(expiredCount).c_str());
    client.publish(topic_bags_fresh, String(freshCount).c_str()); // Sending Fresh Count
  }
}