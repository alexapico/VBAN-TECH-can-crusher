#include <AccelStepper.h>
#include <Arduino.h>
#include <Servo.h> // 1. Include the Servo library

// --- Pin Definitions ---
const int dirPin = 2;
const int stepPin = 3;
const int enablePin = 4;
const int buttonPin = 5;
const int solenoidPin = 7; // Connected to the NPN BJT base via a resistor
const int sensePin = 10;
const int servoPin = 9;   // 2. Define the servo pin on D10

// --- Motor Setup ---
#define motorInterfaceType 1
AccelStepper myStepper(motorInterfaceType, stepPin, dirPin);

// The constant speed we want the motor to run at
const float targetSpeed = 700.0;

// --- Servo Setup ---
Servo myServo;            // 3. Create a servo object

// --- Solenoid & Servo State ---
bool isSolenoidOn = false;

// --- Button Debounce Variables ---
int buttonState = LOW;         // The stabilized state of the button
int lastButtonState = LOW;     // The previous raw reading
unsigned long lastDebounceTime = 0;
unsigned long debounceDelay = 50; // 50 milliseconds debounce

void setup() {
  // Configure pins
  pinMode(enablePin, OUTPUT);
  pinMode(buttonPin, INPUT_PULLUP);
  pinMode(solenoidPin, OUTPUT);
  pinMode(sensePin, INPUT);

  // Initialize solenoid to OFF (LOW at the NPN base)
  digitalWrite(solenoidPin, LOW);

  // Start with the motor ENABLED (TMC drivers are active LOW, so LOW = on)
  digitalWrite(enablePin, LOW);
  
  // 4. Attach the servo and set its initial position to 0 degrees
  myServo.attach(servoPin);
  myServo.write(0); 

  // AccelStepper setup for immediate, continuous motion
  myStepper.setMaxSpeed(1000.0);
  myStepper.setSpeed(targetSpeed); // Set initial continuous speed
  Serial.begin(9600); 
}

void loop() {
  // ==========================================
  // 1. READ AND DEBOUNCE THE BUTTON
  // ==========================================
  int reading = digitalRead(buttonPin);

  // If the switch changed (due to noise or pressing), reset the timer
  if (reading != lastButtonState) {
    lastDebounceTime = millis();
  }

  // If the reading has been stable longer than the debounce delay...
  if ((millis() - lastDebounceTime) > debounceDelay) {
    
    // ...and if the button state has actually changed:
    if (reading != buttonState) {
      buttonState = reading; // Update the official stabilized state

      // Only toggle when the button is actively PRESSED (goes HIGH)
      if (buttonState == HIGH) {
        Serial.println("Button Triggered");
        
        // Toggle the state boolean
        isSolenoidOn = !isSolenoidOn;
        
        // Apply the new state to the BJT and the Servo
        if (isSolenoidOn) {
          digitalWrite(solenoidPin, HIGH); // Turns BJT/Solenoid ON
          myServo.write(170);              // 5. Rotate servo to 170 degrees
        } else {
          digitalWrite(solenoidPin, LOW);  // Turns BJT/Solenoid OFF
          myServo.write(0);                // 6. Rotate servo back to 0 degrees
        }
      }
    }
  }
  
  // Save the reading for the next loop iteration
  lastButtonState = reading;

  // ==========================================
  // 2. EXECUTE CONTINUOUS MOTOR MOVEMENT
  // ==========================================
  // runSpeed() does not use acceleration; it just steps at the set speed.
  // It must be called as fast as possible in the main loop.
  myStepper.runSpeed();
}