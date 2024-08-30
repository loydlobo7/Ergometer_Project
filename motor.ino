#include <Wire.h>
#include <WiFi.h>
#include <WiFiUdp.h>

#define ENCODER_PIN_A 34 // Encoder output A
#define ENCODER_PIN_B 35 // Encoder output B
#define PPR 52           // Effective Pulses per revolution (quad encoder)

#define MOTOR_PWM_PIN 23 // PWM pin to control motor speed
#define MOTOR_DIR_PIN 22 // Direction pin to control motor direction

float targetRPM = 0.0; // Start with 0 RPM
float maxTargetRPM = 140.0; // Maximum RPM to reach (130 RPM)

const char* ssid = "CSD";
const char* password = "csd@NITK2014";

WiFiUDP udp;
unsigned int localPort = 12345;  // Local port to listen on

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

  // Set encoder pins as inputs
  pinMode(ENCODER_PIN_A, INPUT);
  pinMode(ENCODER_PIN_B, INPUT);

  // Set motor control pins as outputs
  pinMode(MOTOR_PWM_PIN, OUTPUT);
  pinMode(MOTOR_DIR_PIN, OUTPUT);

  // Initialize motor direction (forward)
  digitalWrite(MOTOR_DIR_PIN, HIGH);

  // Start UDP
  udp.begin(localPort);
  Serial.printf("Now listening at IP %s, UDP port %d\n", WiFi.localIP().toString().c_str(), localPort);
}

void loop()
{
  char incomingPacket[255];  // Buffer for incoming packets
  int packetSize = udp.parsePacket();
  int receivedBPM = 0;  // Initialize variable to store received BPM

  if (packetSize)
  {
    // Receive incoming UDP packets
    int len = udp.read(incomingPacket, 255);
    if (len > 0)
    {
      incomingPacket[len] = 0;  // Null-terminate the string
    }

    // Print received packet
    Serial.printf("Received packet of size %d\n", packetSize);
    Serial.printf("From %s, port %d\n", udp.remoteIP().toString().c_str(), udp.remotePort());
    Serial.printf("Contents: %s\n", incomingPacket);

    // Convert received packet to integer
    receivedBPM = atoi(incomingPacket);
    Serial.printf("Received BPM: %d\n", receivedBPM);
  }
  
  if (receivedBPM < 50) {
    Serial.println("Please keep your index finger on the sensor!");
    targetRPM = 0; // Stop the motor if BPM is too low
  } else if (receivedBPM >= 50 && receivedBPM < 70) {
    targetRPM = 130;
  } else if (receivedBPM >= 70 && receivedBPM < 95) {
    targetRPM = 90;
  } else {
    Serial.println("Wrong readings! Please try again.");
    targetRPM = 0; // Stop the motor if BPM is out of expected range
  }
  // Map target RPM to PWM value (0-255)
  int pwmValue = map(targetRPM, 0, maxTargetRPM, 0, 255);
  analogWrite(MOTOR_PWM_PIN, pwmValue);

  delay(10000);  // Small delay to prevent overwhelming the loop
}
