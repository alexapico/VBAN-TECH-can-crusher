#include <Arduino.h>
#include <AccelStepper.h>

const int STEP_PIN = 3;
const int DIR_PIN = 4;
const int BUTTON_PIN = 2;

AccelStepper stepper(1, STEP_PIN, DIR_PIN);

const float TARGET_SPEED = 800.0; // Steps per second
// --- State Machine & Button Variables ---
int currentMode = 0; // 0 = Off, 1 = Clockwise, 2 = Counter-Clockwise

int buttonState;             
int lastButtonState = HIGH;   // HIGH because we use INPUT_PULLUP

unsigned long lastDebounceTime = 0;  
const unsigned long debounceDelay = 50; // 50ms debounce time

void setup() {
  Serial.begin(9600);
  
  // Setup button with internal pull-up resistor
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  // Setup stepper maximum speed
  stepper.setMaxSpeed(2000.0); 
  stepper.setSpeed(0); // Start turned off
  
  Serial.println("System Ready. Mode 0: OFF");
}

void loop() {
  // 1. Read the button with debouncing
  int reading = digitalRead(BUTTON_PIN);

  if (reading != lastButtonState) {
    lastDebounceTime = millis();
  }

  if ((millis() - lastDebounceTime) > debounceDelay) {
    // If the button state has changed after the debounce delay
    if (reading != buttonState) {
      buttonState = reading;

      // Only change mode when the button is PRESSED (transitions to LOW)
      if (buttonState == LOW) {
        currentMode++;
        if (currentMode > 2) {
          currentMode = 0; // Loop back to 0
        }
        
        // Update motor speed based on the new mode
        updateMotorMode();
      }
    }
  }

  lastButtonState = reading;

  // 2. Run the motor
  // This function must be called as frequently as possible in the loop.
  // It checks the current time and steps the motor if it's due for a step.
  stepper.runSpeed(); 
}

// --- Helper function to handle state changes ---
void updateMotorMode() {
  switch (currentMode) {
    case 0: // OFF
      Serial.println("Mode 0: OFF");
      stepper.setSpeed(0);
      break;
      
    case 1: // Clockwise
      Serial.println("Mode 1: CLOCKWISE");
      stepper.setSpeed(TARGET_SPEED);
      break;
      
    case 2: // Counter-Clockwise
      Serial.println("Mode 2: COUNTER-CLOCKWISE");
      stepper.setSpeed(-TARGET_SPEED); // Negative speed reverses direction
      break;
  }
}