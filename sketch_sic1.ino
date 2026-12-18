#include <WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <Adafruit_BMP085.h>
#include <TinyGPS++.h>

//
// ================= WIFI CONFIG =================
//
const char* ssid = "SIC";
const char* password = "siccit@123";

//
// IMPORTANT:
// Use test broker OR your Render MQTT broker if added later
//
const char* mqtt_server = "test.mosquitto.org";

//
// ================= PIN CONFIG =================
//
#define TRIG_PIN 5
#define ECHO_PIN 23

#define TCAADDR 0x70
#define SDA_PIN 25
#define SCL_PIN 27

#define GPS_RX 13
#define GPS_TX 12

//
// ================= OBJECTS =================
//
WiFiClient espClient;
PubSubClient client(espClient);

HardwareSerial gpsSerial(2);
TinyGPSPlus gps;

Adafruit_BMP085 bmp;

//
// ================= FUEL CONFIG =================
//
float tankFullDistance = 3.0;
float tankEmptyDistance = 9.5;

float theftThreshold = 1.5;

float previousDistance = -1;

bool theftActive = false;
unsigned long theftStartTime = 0;
unsigned long theftDuration = 8000;

//
// ================= GPS DEFAULT =================
//
float defaultLat = 13.01272;
float defaultLng = 77.70410;

//
// ================= TIMING =================
//
unsigned long lastPublish = 0;
unsigned long publishInterval = 3000;

//
// ================= TCA9548A FUNCTION =================
//
void tcaselect(uint8_t channel)
{
  Wire.beginTransmission(TCAADDR);
  Wire.write(1 << channel);
  Wire.endTransmission();
}

//
// ================= WIFI CONNECT =================
//
void connectWiFi()
{
  Serial.print("Connecting WiFi");

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi Connected");
}

//
// ================= MQTT CONNECT =================
//
void reconnectMQTT()
{
  while (!client.connected())
  {
    Serial.print("Connecting MQTT...");

    if (client.connect("ESP32_VehicleGuard"))
    {
      Serial.println("Connected");
    }
    else
    {
      Serial.println("Retrying in 2 sec");
      delay(2000);
    }
  }
}

//
// ================= ULTRASONIC =================
//
float getFuelDistance()
{
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);

  if (duration == 0)
    return -1;

  float distance = duration * 0.034 / 2;

  if (distance < 1 || distance > 15)
    return -1;

  return distance;
}

//
// ================= SETUP =================
//
void setup()
{
  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  Wire.begin(SDA_PIN, SCL_PIN);

  gpsSerial.begin(9600, SERIAL_8N1, GPS_RX, GPS_TX);

  connectWiFi();

  client.setServer(mqtt_server, 1883);
}

//
// ================= LOOP =================
//
void loop()
{
  if (!client.connected())
    reconnectMQTT();

  client.loop();

  if (millis() - lastPublish > publishInterval)
  {
    Serial.println("\n========== SYSTEM UPDATE ==========");

    //
    // ================= BMP180 SECTION =================
    //
    for (int i = 0; i < 4; i++)
    {
      tcaselect(i);

      if (!bmp.begin())
      {
        Serial.print("BMP");
        Serial.print(i+1);
        Serial.println(" ERROR");

        client.publish(("vehicle/bmp"+String(i+1)+"/status").c_str(), "Failure");

        continue;
      }

      float temp = bmp.readTemperature();

      float pressure_hpa = bmp.readPressure() / 100.0;

      float pressure_psi = pressure_hpa * 0.0145038;

      String status = "Normal";

      if (pressure_psi > 13.8)
        status = "High Pressure";

      else if (pressure_psi < 13.0)
        status = "Low Pressure";

      if (temp > 50)
        status = "High Temperature";

      Serial.print("BMP");
      Serial.print(i+1);
      Serial.print(" Temp: ");
      Serial.print(temp);

      Serial.print(" Pressure: ");
      Serial.print(pressure_psi);

      Serial.print(" Status: ");
      Serial.println(status);

      client.publish(("vehicle/bmp"+String(i+1)+"/temp").c_str(), String(temp).c_str());

      client.publish(("vehicle/bmp"+String(i+1)+"/pressure").c_str(), String(pressure_psi).c_str());

      client.publish(("vehicle/bmp"+String(i+1)+"/status").c_str(), status.c_str());
    }

    //
    // ================= FUEL SECTION =================
    //
    float distance = getFuelDistance();

    String fuelLevelStatus = "Normal";
    String theftStatus = "No Theft";

    if (distance > 0)
    {
      Serial.print("Fuel Distance: ");
      Serial.println(distance);

      //
      // LEVEL STATUS
      //
      if (distance <= tankFullDistance)
        fuelLevelStatus = "Tank Full";

      else if (distance >= tankEmptyDistance)
        fuelLevelStatus = "Tank Empty";

      else
        fuelLevelStatus = "Normal";

      //
      // THEFT DETECTION
      //
      if (previousDistance > 0)
      {
        float diff = distance - previousDistance;

        if (diff >= theftThreshold)
        {
          theftActive = true;
          theftStartTime = millis();

          Serial.println("FUEL THEFT DETECTED");
        }
      }

      previousDistance = distance;

      if (theftActive)
      {
        theftStatus = "Fuel Theft Detected";

        if (millis() - theftStartTime > theftDuration)
        {
          theftActive = false;
        }
      }

      Serial.print("Fuel Status: ");
      Serial.println(fuelLevelStatus);

      Serial.print("Theft Status: ");
      Serial.println(theftStatus);

      //
      // MQTT PUBLISH
      //
      client.publish("vehicle/fuel/distance", String(distance).c_str());

      client.publish("vehicle/fuel/level_status", fuelLevelStatus.c_str());

      client.publish("vehicle/fuel/theft_status", theftStatus.c_str());
    }
    else
    {
      Serial.println("Fuel sensor invalid");
    }

    //
    // ================= GPS SECTION =================
    //
    while (gpsSerial.available())
      gps.encode(gpsSerial.read());

    float lat;
    float lng;
    String gpsStatus;

    if (gps.location.isValid())
    {
      lat = gps.location.lat();
      lng = gps.location.lng();
      gpsStatus = "Real GPS";
    }
    else
    {
      lat = defaultLat;
      lng = defaultLng;
      gpsStatus = "Indoor Mode";
    }

    Serial.print("Latitude: ");
    Serial.println(lat, 6);

    Serial.print("Longitude: ");
    Serial.println(lng, 6);

    client.publish("vehicle/gps/latitude", String(lat,6).c_str());

    client.publish("vehicle/gps/longitude", String(lng,6).c_str());

    client.publish("vehicle/gps/status", gpsStatus.c_str());

    Serial.println("====================================");

    lastPublish = millis();
  }
}


MQTT TOPICS : 

vehicle/fuel/distance
vehicle/fuel/level_status
vehicle/fuel/theft_status

vehicle/gps/latitude
vehicle/gps/longitude

vehicle/bmp1/temp
vehicle/bmp1/pressure
vehicle/bmp1/status

vehicle/bmp2/temp
vehicle/bmp2/pressure
vehicle/bmp2/status

vehicle/bmp3/temp
vehicle/bmp3/pressure
vehicle/bmp3/status

vehicle/bmp4/temp
vehicle/bmp4/pressure
vehicle/bmp4/status
