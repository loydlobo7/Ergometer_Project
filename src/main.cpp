#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WiFiUdp.h>

#define ENCODER_PIN_A 34 // Encoder output A
#define ENCODER_PIN_B 35 // Encoder output B
#define PPR 52           // Effective Pulses per revolution (quad encoder)

#define MOTOR_PWM_PIN 23 // PWM pin to control motor speed
#define MOTOR_DIR_PIN 22 // Direction pin to control motor direction

float targetRPM = 0.0; // Start with 0 RPM
float maxTargetRPM = 140.0; // Maximum RPM to reach (140 RPM)
float currentRPM = 0.0; // Variable to store current RPM

float Kp = 0.1;  // Proportional gain
float Ki = 0.01; // Integral gain
float Kd = 0.05; // Derivative gain

float integral = 0.0;  // Integral term
float previousError = 0.0; // Previous error for derivative calculation
unsigned long previousTime = 0; // Previous time for delta time calculation

volatile int pulseCount = 0;  // Counts encoder pulses

const char* ssid = "CSD";
const char* password = "csd@NITK2014";

WiFiUDP udp;
unsigned int localPort = 12345;  // Local port to listen on

void IRAM_ATTR onEncoderPulse() {
  pulseCount++;  // Increment pulse count every time an encoder pulse is detected
}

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

  // Attach interrupt to encoder pin
  attachInterrupt(digitalPinToInterrupt(ENCODER_PIN_A), onEncoderPulse, RISING);

  // Start UDP
  udp.begin(localPort);
  Serial.printf("Now listening at IP %s, UDP port %d\n", WiFi.localIP().toString().c_str(), localPort);
}

float calculateCurrentRPM() {
  noInterrupts();  // Disable interrupts to get an accurate pulse count
  int pulses = pulseCount;
  pulseCount = 0;  // Reset pulse count
  interrupts();  // Re-enable interrupts

  float rpm = (pulses / (float)PPR) * 60.0;  // Convert pulses to RPM
  return rpm;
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

  // Determine target RPM based on received BPM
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

  // Calculate current RPM based on encoder pulses
  currentRPM = calculateCurrentRPM();

  // Calculate time difference
  unsigned long currentTime = millis();
  float dt = (currentTime - previousTime) / 1000.0; // Convert to seconds

  // Calculate error
  float error = targetRPM - currentRPM;

  // Calculate integral
  integral += error * dt;

  // Calculate derivative
  float derivative = (error - previousError) / dt;

  // Calculate PID output
  float pidOutput = Kp * error + Ki * integral + Kd * derivative;

  // Map the PID output to the PWM value
  int pwmValue = map(pidOutput, 0, maxTargetRPM, 0, 255);
  pwmValue = constrain(pwmValue, 0, 255);

  // Set motor speed
  analogWrite(MOTOR_PWM_PIN, pwmValue);

  // Update previous values
  previousError = error;
  previousTime = currentTime;

  delay(10000);  // Small delay to prevent overwhelming the loop
}
