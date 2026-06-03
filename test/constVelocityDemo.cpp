#include <AccelStepper.h>
#include <Arduino.h>

// Define Arduino pin connections
const int dirPin = 2;
const int stepPin = 3;
const int enablePin = 4;
#define motorInterfaceType 1

// Initialize the stepper library
AccelStepper myStepper(motorInterfaceType, stepPin, dirPin);

void setup() {
 
  pinMode(enablePin, OUTPUT);
  digitalWrite(enablePin, LOW); 

  // Set the maximum speed (AccelStepper requires this even for constant speed)
  myStepper.setMaxSpeed(1000.0);
  
  // Set the desired constant speed in steps per second.
  // A positive number spins one way, a negative number spins the other way.
  myStepper.setSpeed(700); 
}

void loop() {
  // runSpeed() must be called as often as possible in the loop.
  // It will move the motor at the constant speed set by setSpeed().
  myStepper.runSpeed();
}