#include <AccelStepper.h>
#include <Servo.h>
#include <Arduino.h>

// --- Pin Definitions ---
const int buttonPin = 3;       // Start/Stop Button (Interrupt 0)
const int sensorPin = 2;       // Inductive Sensor (Interrupt 1)
const int dirPin = 4;
const int stepPin = 5;         
const int enablePin = 6;      
const int solenoidPin = 8;     
const int ledGreenPin = 12 ;    // Green LED (Active States)
const int ledRedPin = 11;      // Red LED (IDLE State) - TEMPORARY PIN
const int servoPin = 10;        

// --- Motor Setup ---
#define motorInterfaceType 1
AccelStepper myStepper(motorInterfaceType, stepPin, dirPin);
const float targetSpeed = 700.0;

// --- Expanded System States ---
enum MachineState {
  IDLE,
  FEED_WAIT,        // Waiting 4 seconds before dropping a can, will cycle
  FEED_GATE_OPEN,   // Gate is currently open, waiting 300ms to close it
  CRUSH_SETTLE,     // Gate closed, waiting 450ms for can to drop to sensor
  CRUSH_EXTENDING,  // Solenoid fired, waiting 1000ms to fully crush
  CRUSH_RETRACTING  // Solenoid released, waiting 1000ms to fully retract
};
MachineState currentState = IDLE;

// --- Variables ---
Servo gateServo;
volatile bool canDetectedFlag = false; 
volatile bool systemActive = false; 
volatile unsigned long lastButtonPress = 0; 

// The single master timer variable for all non-blocking actions
unsigned long actionStartTime = 0; 


// --- ISRs ---
void canDetectedISR() {
  // Only register a can if we are in one of the feeding states
  if (currentState == FEED_WAIT || currentState == FEED_GATE_OPEN) {
    canDetectedFlag = true;
  }
}

void buttonISR() {
  unsigned long currentMillis = millis();
  if (currentMillis - lastButtonPress > 250) { 
    systemActive = !systemActive; 
    lastButtonPress = currentMillis;
  }
}


// --- Helper Functions ---
void closeGate() {
  gateServo.write(0); 
}

void openGate() {
  gateServo.write(170); 
}

void initiateCrushSequence(unsigned long timeRef) {
  closeGate(); // Snap shut immediately for safety
  currentState = CRUSH_SETTLE;
  actionStartTime = timeRef; // Start the settle timer
  Serial.println("Can Interrupt Triggered. Entering Crush Settling...");
}

void setup() {
  Serial.begin(9600);
  
  pinMode(buttonPin, INPUT_PULLUP);
  pinMode(sensorPin, INPUT); 
  pinMode(enablePin, OUTPUT);
  pinMode(solenoidPin, OUTPUT);
  pinMode(ledGreenPin, OUTPUT);
  pinMode(ledRedPin, OUTPUT);
  
  digitalWrite(solenoidPin, LOW); //LOW = retract but verify this
  digitalWrite(enablePin, HIGH); // Turn off stepper to start
  
  // Initialize LED states for IDLE mode
  digitalWrite(ledGreenPin, LOW);
  digitalWrite(ledRedPin, HIGH); 

  gateServo.attach(servoPin);
  closeGate(); 
  
  myStepper.setMaxSpeed(1000.0);
  
  attachInterrupt(digitalPinToInterrupt(sensorPin), canDetectedISR, FALLING); 
  attachInterrupt(digitalPinToInterrupt(buttonPin), buttonISR, FALLING); 
  Serial.println("Setup complete. System is IDLE.");
}

void loop() {
  // 1. CONSTANT Stepper Motor Movement
  if (currentState != IDLE) {
    myStepper.runSpeed();
  }

  // 2. --- | E-Stop / IDLE Active checker | ---
  if (!systemActive && currentState != IDLE) {

    currentState = IDLE;
    digitalWrite(solenoidPin, LOW); //retract position, verify this
    
    // Toggle LEDs back to IDLE state
    digitalWrite(ledGreenPin, LOW);
    digitalWrite(ledRedPin, HIGH);
    
    digitalWrite(enablePin, HIGH);  
    myStepper.setSpeed(0);          
    closeGate();                    
    canDetectedFlag = false;        
    Serial.println("System Stopped! Entering IDLE.");
  }

  // 3. --- STATE MACHINE --- 
  unsigned long currentMillis = millis(); // Take a single snapshot of time for this loop

  switch (currentState) {
    case IDLE:
      if (systemActive) {
        //move states
        currentState = FEED_WAIT;

        //turn the stepper back on
        digitalWrite(enablePin, LOW);    
        myStepper.setSpeed(targetSpeed); 
        
        // Toggle LEDs to Active state
        digitalWrite(ledRedPin, LOW);
        digitalWrite(ledGreenPin, HIGH);
        
        actionStartTime = currentMillis; // Start the 4-second timer
        Serial.println("System Started! Entering FEED_WAIT.");
      }

    break;

    // --- FEEDING STATES ---
    case FEED_WAIT:
      // Interrupt check: Jump to crush immediately
      if (canDetectedFlag) {
        initiateCrushSequence(currentMillis);
        break;
      }

      // Otherwise, Has it been 4 seconds? then open the gate
      if (currentMillis - actionStartTime >= 4000) {
        openGate();
        currentState = FEED_GATE_OPEN;
        actionStartTime = currentMillis; // Reset timer for the gate-open duration
      }
      break;

    case FEED_GATE_OPEN:
      // Interrupt check: Just in case a can drops incredibly fast while the gate is open
      if (canDetectedFlag) {
        initiateCrushSequence(currentMillis);
        break;
      }

      // Check, has the gate been open for 450ms?
      if (currentMillis - actionStartTime >= 450) {
        closeGate();
        currentState = FEED_WAIT;
        actionStartTime = currentMillis; // Reset timer for the 4-second wait
      }

      break;

    // --- CRUSHING STATES ---
    case CRUSH_SETTLE:
      // Timer check: Wait 1000ms for the can to fall perfectly into place
      if (currentMillis - actionStartTime >= 3000) {
        Serial.println("Crush Settle State");
        // DOUBLE CHECK SENSOR
        if (digitalRead(sensorPin) == LOW) { 
          Serial.println("Can confirmed. CRUSHING!");
          //--- Trigger solenoid ---
          digitalWrite(solenoidPin, HIGH); 
          currentState = CRUSH_EXTENDING;
          actionStartTime = currentMillis; // Start 1000ms extension timer

        } 
        else {
          Serial.println("Sensor check failed. Resuming feed.");
          canDetectedFlag = false;
          currentState = FEED_WAIT;
          actionStartTime = currentMillis;
        }
      }
      break;

    case CRUSH_EXTENDING:
      // Timer check: Has the cylinder pushed forward for 1000ms?
      if (currentMillis - actionStartTime >= 1000) {
        Serial.println("Crush Extending");
        //--- retract ---
        digitalWrite(solenoidPin, LOW); // Retract
        currentState = CRUSH_RETRACTING;
        actionStartTime = currentMillis; // Start 1000ms retraction timer
      }
      break;

    case CRUSH_RETRACTING:
      // Timer check: Has the cylinder fully retracted over 1000ms?
      if (currentMillis - actionStartTime >= 1000) {
        Serial.println("Crush complete");
        if(digitalRead(sensorPin)==LOW){
          Serial.println("Can stuck. Please clear before resuming.");
          systemActive = false; 
        }
        else{
          Serial.print("Confirm can clear. Entering FEED_WAIT");
          canDetectedFlag = false;
          currentState = FEED_WAIT;
          actionStartTime = currentMillis; // Start the 4-second wait for the next can
          }
      }
      break;
  }
}
