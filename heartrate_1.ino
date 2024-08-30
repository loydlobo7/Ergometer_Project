#include <Wire.h>
#include "MAX30105.h"
#include "heartRate.h"
#include <WiFi.h>
#include <WiFiUdp.h>

const char* ssid = "CSD";
const char* password = "csd@NITK2014";

MAX30105 particleSensor;
WiFiUDP udp;

const byte RATE_SIZE = 4; // Increase this for more averaging. 4 is good.
byte rates[RATE_SIZE]; // Array of heart rates
byte rateSpot = 0;
long lastBeat = 0; // Time at which the last beat occurred

float beatsPerMinute;
int beatAvg;
bool fingerDetected = false;

void setup()
{
  Serial.begin(115200);
  Serial.println("Initializing...");

  // Initialize WiFi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(1000);
    Serial.println("Connecting to WiFi...");
  }
  Serial.println("Connected to WiFi");

  // Initialize sensor
  if (!particleSensor.begin(Wire, I2C_SPEED_FAST)) // Use default I2C port, 400kHz speed
  {
    Serial.println("MAX30105 was not found. Please check wiring/power.");
    while (1); // Wait here forever
  }
  Serial.println("Place your index finger on the sensor with steady pressure.");

  particleSensor.setup(); // Configure sensor with default settings
  particleSensor.setPulseAmplitudeRed(0x0A); // Turn Red LED to low to indicate sensor is running
  particleSensor.setPulseAmplitudeGreen(0); // Turn off Green LED
}

void loop()
{
  long startTime = millis();
  long irValue;
  int beatCount = 0;
  int totalBPM = 0;
  int readings = 0;

  // Check if finger is placed on the sensor
  while (millis() - startTime < 5000) // Check for 5 seconds
  {
    irValue = particleSensor.getIR();
    if (irValue > 50000)
    {
      fingerDetected = true;
      break;
    }
    Serial.println("Place your finger on the sensor...");
    delay(500);
  }

  if (!fingerDetected)
  {
    Serial.println("No finger detected. Please try again.");
    delay(5000);
    return; // Try again
  }

  Serial.println("Finger detected. Counting heartbeats...");

  // Count heartbeats for 20 seconds
  startTime = millis();
  while (millis() - startTime < 20000) // Count for 20 seconds
  {
    irValue = particleSensor.getIR();

    if (checkForBeat(irValue) == true)
    {
      long delta = millis() - lastBeat;
      lastBeat = millis();

      if (delta > 0) // Prevent division by zero
      {
        beatsPerMinute = 60 / (delta / 1000.0);

        // Check if BPM is within a reasonable range
        if (beatsPerMinute < 255 && beatsPerMinute > 20)
        {
          rates[rateSpot++] = (byte)beatsPerMinute; // Store this reading in the array
          rateSpot %= RATE_SIZE; // Wrap variable

          // Sum the readings for averaging
          totalBPM += beatsPerMinute;
          beatCount++;
          readings++;
        }
      }
    }

    delay(20); // Small delay to prevent overwhelming the sensor
  }

  // Calculate average BPM
  if (readings > 0)
  {
    beatAvg = totalBPM / readings;
  }
  else
  {
    beatAvg = 0;
  }

  Serial.print("Average BPM over 20 seconds: ");
  Serial.println(beatAvg);

  // Send average BPM over UDP
  udp.beginPacket(IPAddress(10, 100, 83, 118), 12345);
  udp.print(beatAvg);
  udp.endPacket();

  // Reset variables for next measurement
  fingerDetected = false;
  beatCount = 0;
  totalBPM = 0;
  readings = 0;
  delay(5000); // Wait 5 seconds before next measurement
}
