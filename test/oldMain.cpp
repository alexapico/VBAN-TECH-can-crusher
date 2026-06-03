#include <AccelStepper.h>

// --- Pin Definitions ---
const int dirPin = 2;
const int stepPin = 3;
const int enablePin = 4;
const int buttonPin = 5  ; // The new button input

// --- Motor Setup ---
#define motorInterfaceType 1
AccelStepper myStepper(motorInterfaceType, stepPin, dirPin);

// The constant speed we want the motor to run at
const float targetSpeed = 700.0; 

// --- State Machine Definitions ---
// Using an 'enum' makes the code highly readable by giving names to our states
enum MotorState {
  MODE_FORWARD,
  MODE_OFF,
  MODE_REVERSE
};

// Start the system in the OFF state for safety
MotorState currentState = MODE_OFF; 

// --- Button Debounce Variables ---
int buttonState = LOW;         // The stabilized state of the button
int lastButtonState = LOW;     // The previous raw reading
unsigned long lastDebounceTime = 0; 
unsigned long debounceDelay = 50; // 50 milliseconds is usually perfect for debouncing

void setup() {
  // Configure the Enable pin
  pinMode(enablePin, OUTPUT);
  // Start with the motor DISABLED (TMC drivers are active LOW, so HIGH = off)
  digitalWrite(enablePin, HIGH); 
  
  // Configure the button pin
  pinMode(buttonPin, INPUT); 

  // AccelStepper setup
  myStepper.setMaxSpeed(1000.0);
  myStepper.setSpeed(0);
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

      // Only change states when the button is actively PRESSED (goes HIGH)
      if (buttonState == HIGH) {
        
        // --- STATE TRANSITION LOGIC ---
        // Determine what the NEXT state should be based on the CURRENT state
        switch (currentState) {
          case MODE_REVERSE:
            currentState = MODE_OFF;
            digitalWrite(enablePin, HIGH); // Disable the driver
            myStepper.setSpeed(0);
            break;

          case MODE_OFF:
            currentState = MODE_FORWARD;
            digitalWrite(enablePin, LOW); // Enable the driver
            myStepper.setSpeed(targetSpeed);
            break;
            
          case MODE_FORWARD:
            currentState = MODE_REVERSE;
            // Driver is already enabled, just flip the speed
            myStepper.setSpeed(-targetSpeed); 
            break;
            
        }
      }
    }
  }
  
  // Save the reading for the next loop iteration
  lastButtonState = reading;


  // ==========================================
  // 2. EXECUTE CONTINUOUS STATE ACTIONS
  // ==========================================
  // This switch-case handles what the Arduino should do continuously 
  // while resting in a specific state.
  switch (currentState) {
    case MODE_OFF:
      // Do nothing. The motor is disabled and speed is 0.
      break;
      
    case MODE_FORWARD:
    case MODE_REVERSE:
      // If we are in a moving state, we must constantly call runSpeed()
      myStepper.runSpeed();
      break;
      
  }
}