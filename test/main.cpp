#include <AccelStepper.h>
#include <Arduino.h>

// --- Pin Definitions ---
const int dirPin = 4;
const int stepPin = 5;
const int enablePin = 6;
const int solenoidPin = 8; // Connected to the NPN BJT base via a resistor
const int inductiveSensorPin = 2;    // Sensor pin acting as the trigger
const int ledPin = 11;     // LED that mirrors the solenoid
const int buttonPin = 3; 

// --- Motor Setup ---
#define motorInterfaceType 1
AccelStepper myStepper(motorInterfaceType, stepPin, dirPin);

// The constant speed we want the motor to run at
const float targetSpeed = 700.0;

// --- Solenoid & Sensor State ---
bool isSolenoidOn = false;

// Sensor Debounce Variables
int sensorState = LOW;         // The stabilized state of the sensor
int lastSensorState = LOW;     // The previous raw reading
unsigned long lastDebounceTime = 0;
unsigned long debounceDelay = 50; // 50 milliseconds debounce

void setup() {
  // Configure pins
  pinMode(enablePin, OUTPUT);
  pinMode(solenoidPin, OUTPUT);
  pinMode(inductiveSensorPin, INPUT); // Use INPUT_PULLUP here if your sensor requires it
  pinMode(ledPin, OUTPUT);

  // Initialize solenoid and LED to OFF
  digitalWrite(solenoidPin, LOW);
  digitalWrite(ledPin, LOW);

  // Start with the motor ENABLED (TMC drivers are active LOW, so LOW = on)
  digitalWrite(enablePin, LOW);

  // AccelStepper setup for immediate, continuous motion
  myStepper.setMaxSpeed(1000.0);
  myStepper.setSpeed(targetSpeed); // Set initial continuous speed
  
  Serial.begin(9600);
  Serial.println("Setup complete");
}

void loop() {
  Serial.println("testing");
  // ==========================================
  // 1. READ AND DEBOUNCE THE SENSOR
  // ==========================================
  int reading = digitalRead(inductiveSensorPin);

  // If the sensor reading changed (due to noise or a real trigger), reset the timer
  if (reading != lastSensorState) {
    lastDebounceTime = millis();
  }

  // If the reading has been stable longer than the debounce delay...
  if ((millis() - lastDebounceTime) > debounceDelay) {
    
    // ...and if the sensor state has actually changed:
    if (reading != sensorState) {
      sensorState = reading; // Update the official stabilized state

      // Only toggle when the sensor is actively TRIGGERED (goes HIGH)
      if (sensorState == HIGH) {
        Serial.println("Sensor Triggered");
        
        // Toggle the solenoid state boolean
        isSolenoidOn = !isSolenoidOn;
        
        // Apply the new state to the BJT and the LED
        if (isSolenoidOn) {
          digitalWrite(solenoidPin, HIGH); // Turns BJT/Solenoid ON
          digitalWrite(ledPin, HIGH);      // Turns LED ON
        } else {
          digitalWrite(solenoidPin, LOW);  // Turns BJT/Solenoid OFF
          digitalWrite(ledPin, LOW);       // Turns LED OFF
        }
      }
    }
  }
  
  // Save the reading for the next loop iteration
  lastSensorState = reading;


  // ==========================================
  // 2. EXECUTE CONTINUOUS MOTOR MOVEMENT
  // ==========================================
  // runSpeed() does not use acceleration; it just steps at the set speed.
  // It must be called as fast as possible in the main loop.
  myStepper.runSpeed();
}