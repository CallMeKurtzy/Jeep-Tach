/*Uno R3 Code to adjust Jeep TJ 4.0 Flywheel pulse grouping input to Jeep 2.5 Pulse grouping output.
for use in 1996-2006 OBDII Jeep 2.5l 4-cylinder conversions (My project is a 2002, swapping in a 1999 VW TDI)
Readily available TDI Adapters are for use with 4.0l 6-cylinder flywheels. Among other key differences,
the 4.0 flywheel has 3 trigger events on the flywheel phased 120deg apart, while the 2.5 flywheel has
2 trigger events 180deg out of phase. using the 4.0 flywheel with no pulse converter results in a 50% high
tachometer reading. This code intends to modulate the 6-cyl pulse signal to a 4-cyl signal before the ECU
reads it with proper 180-degree spacing. (Jan 2, 2026)

Trigger events consist of groups of 4 teeth, generating groups of pulses. The signal is read by the ECU at
the rising edge of the 4th pulse. (FSM pg. 14-29)

Written in Arduino IDE 2.3.7

*****Changelog*****
(Jan 5, 2026) Added Ground pulse control to Cam Position Sensor on digital Pin 5 for reliable wake-up
(Jan 5, 2026) Field testing yielded an erratic behavior- must update to include phasing. Added Timer control
(Jan 8, 2026) Revised to non-blocking state machine with timer-based pulse generation
(Jan 8, 2026) Added adaptive tolerance and debouncing for 6000 RPM operation

NOTE: THIS CODE DOES NOT RETAIN TDC PHASING AS EXPECTED FOR FUEL INJECTION AND IGNITION TIMING. DO NOT USE
FOR GASOLINE TIMING/SWAPS RETAINING THE ORIGINAL ECU FOR ENGINE MANAGEMENT. THIS IS ONLY FOR USE TO RETAIN
OEM GAUGE FUNCTIONALITY.
*/

const int hallPin = 2;                  //CKP sensor signal wire
const int ECUPin = 6;                   //Output to ECU CKP Sense
const int CamPin = 5;                   //CPS sensor trigger, used for CPS simulation

// ISR variables
volatile uint8_t PulseCount = 0;        //counts pulses from flywheel notches
volatile uint8_t GrpCount = 0;          //counts groups incoming (0, 1, 2)
volatile uint32_t LastGrpTime = 0;      //timestamp of last group completion
volatile uint32_t RevTime = 0;          //Time for one complete revolution (3 groups)
volatile bool NewGroup = false;         //flag when group completes

// Output state machine variables
enum OutputState {
  IDLE,
  PULSE_LOW,
  PULSE_HIGH
};

OutputState state = IDLE;
uint32_t stateTimer = 0;
uint8_t currentPulse = 0;               //which pulse in the group (0-3)
uint32_t revolutionStart = 0;           //timestamp when revolution cycle starts
bool halfRevDone = false;               //flag to prevent double-triggering half-rev pulse
bool quarterRevDone[4] = {false, false, false, false};  //flags for each quarter

// Cam sensor state machine
enum CamState {
  CAM_IDLE,
  CAM_ACTIVE
};

CamState camState = CAM_IDLE;
uint32_t camStartTime = 0;

const uint16_t PULSE_LOW_TIME = 20;     //microseconds
const uint16_t PULSE_HIGH_TIME = 20;    //microseconds
const uint16_t CAM_PULSE_TIME = 3000;   //cam pulse duration in microseconds (3ms for faster operation)
const uint16_t MIN_TOLERANCE = 200;     //minimum tolerance in microseconds
const uint16_t MAX_TOLERANCE = 1000;    //maximum tolerance in microseconds

void HallSIG(){
  PulseCount++;                         
  if (PulseCount >= 4){                 //4th pulse marks end of group
    PulseCount = 0;
    
    uint32_t now = micros();
    
    if (GrpCount == 0) {
      LastGrpTime = now;                //store time of first group
    }
    
    GrpCount++;
    if (GrpCount >= 3){                 //completed one full revolution
      RevTime = now - LastGrpTime;      //time for full revolution
      GrpCount = 0;
    }
    
    NewGroup = true;                    //signal that a group completed
  }
}

void setup() {
  pinMode(hallPin, INPUT_PULLUP);      
  pinMode(ECUPin, INPUT);               //floating for ECU pull-up
  pinMode(CamPin, INPUT);               

  attachInterrupt(digitalPinToInterrupt(hallPin), HallSIG, RISING);
}

void loop() {
  uint32_t now = micros();
  
  // Check if we should start a new revolution cycle
  if (NewGroup && state == IDLE) {
    NewGroup = false;
    
    // Start new cycle on input group 0
    if (GrpCount == 1) {  // Just finished group 0, now at group 1
      // Begin new revolution
      revolutionStart = now;
      halfRevDone = false;
      for (int i = 0; i < 4; i++) quarterRevDone[i] = false;
      
      // Output first CKP group immediately
      startOutputGroup();
      
      // Trigger first cam pulse (0 degrees)
      startCamPulse();
      quarterRevDone[0] = true;
    }
  }
  
  // Only process timing if we have valid revolution data
  if (RevTime > 0 && state == IDLE) {
    uint32_t elapsed = now - revolutionStart;
    
    // Adaptive tolerance based on RPM (smaller at high RPM)
    // RevTime/16 gives us ~6% tolerance, clamped between min and max
    uint32_t tolerance = RevTime / 16;
    if (tolerance < MIN_TOLERANCE) tolerance = MIN_TOLERANCE;
    if (tolerance > MAX_TOLERANCE) tolerance = MAX_TOLERANCE;
    
    uint32_t halfRev = RevTime / 2;
    uint32_t quarterRev = RevTime / 4;
    
    // Check for half revolution (180 degrees) - second CKP pulse group
    if (!halfRevDone && elapsed >= (halfRev - tolerance) && elapsed <= (halfRev + tolerance)) {
      startOutputGroup();
      halfRevDone = true;
    }
    
    // Check for quarter revolution cam pulses (90, 180, 270 degrees)
    // Quarter 0 (0 deg) already handled at revolution start
    for (uint8_t i = 1; i < 4; i++) {
      uint32_t targetTime = quarterRev * i;
      if (!quarterRevDone[i] && camState == CAM_IDLE && 
          elapsed >= (targetTime - tolerance) && elapsed <= (targetTime + tolerance)) {
        startCamPulse();
        quarterRevDone[i] = true;
      }
    }
  }
  
  // State machine for CKP pulse generation
  switch(state) {
    case IDLE:
      // Waiting for trigger
      break;
      
    case PULSE_LOW:
      if ((now - stateTimer) >= PULSE_LOW_TIME) {
        pinMode(ECUPin, INPUT);         // Release to high
        state = PULSE_HIGH;
        stateTimer = now;
      }
      break;
      
    case PULSE_HIGH:
      if ((now - stateTimer) >= PULSE_HIGH_TIME) {
        currentPulse++;
        
        if (currentPulse < 4) {
          // Generate next pulse
          pinMode(ECUPin, OUTPUT);
          digitalWrite(ECUPin, LOW);
          state = PULSE_LOW;
          stateTimer = now;
        } else {
          // Finished all 4 pulses
          state = IDLE;
          currentPulse = 0;
        }
      }
      break;
  }
  
  // State machine for Cam sensor pulse
  switch(camState) {
    case CAM_IDLE:
      // Waiting for trigger
      break;
      
    case CAM_ACTIVE:
      if ((now - camStartTime) >= CAM_PULSE_TIME) {
        pinMode(CamPin, INPUT);         // Return to floating
        camState = CAM_IDLE;
      }
      break;
  }
}

void startOutputGroup() {
  // Begin outputting a 4-pulse group
  pinMode(ECUPin, OUTPUT);
  digitalWrite(ECUPin, LOW);
  state = PULSE_LOW;
  stateTimer = micros();
  currentPulse = 0;
}

void startCamPulse() {
  // Begin cam position sensor pulse
  pinMode(CamPin, OUTPUT);
  digitalWrite(CamPin, LOW);
  camState = CAM_ACTIVE;
  camStartTime = micros();
}