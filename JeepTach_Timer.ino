/*Uno R3 Code to adjust Jeep TJ 4.0 Flywheel pulse grouping input to Jeep 2.5 Pulse grouping output.
for use in 1996-2006 OBDII Jeep 2.5l 4-cylinder conversions (My project is a 2002, swapping in a 1999 VW TDI)
Readily available TDI Adapters are for use with 4.0l 6-cylinder flywheels. Among other key differences,
the 4.0 flywheel has 3 trigger events on the flywheel phased 120deg apart, while the 2.5 flywheel has
2 trigger events 180deg out of phase. using the 4.0 flywheel with no pulse converter results in a 50% high
tachometer reading. This code intends to modulate the 6-cyl pulse signal to a 4-cyl signal before the ECU
reads it. Since we are only using this for tachometer reading, we can ignore the phasing and just pass 2/3
pulse groups to the ECU, attenuating the 3rd. (Jan 2, 2026)

Trigger events consist of groups of 4 teeth, generating groups of pulses. The signal is read by the ECU at
the rising edge of the 4th pulse. (FSM pg. 14-29)

Written in Arduino IDE 2.3.7

*****Changelog*****
(Jan 5, 2026) Added Ground pulse control to Cam Position Sensor on digital Pin 5 for reliable wake-up
(Jan 5, 2026) Field testing yielded an erratic bahavior- must update to include phasing. Added Timer control

NOTE: THIS CODE DOES NOT RETAIN TDC PHASING AS EXPECTED FOR FUEL INJECTION AND IGNITION TIMING. DO NOT USE
FOR GASOLINE TIMING/SWAPS RETAINING THE ORIGINAL ECU FOR ENGINE MANAGEMENT. THIS IS ONLY FOR USE TO RETAIN
OEM GAUGE FUNCTIONALITY.
*/

const int hallPin = 2;                  //CKP sensor signal wire
const int ECUPin = 6;                   //Output to ECU CKP Sense
const int CamPin = 5;                   //CPS sensor trigger, used for CPS simulation

volatile bool PulseTrig = false;        //pass pulse parameter
volatile uint8_t PulseCount = 0;        //counts pulses from flywheel notches
volatile uint8_t GrpCount = 0;          //counts groups incoming
volatile uint32_t RevTime = 0;          //Used to store a single rotation time for output calculation
volatile uint32_t LastRevTime = 0;      //holder for last rotation timing

volatile uint32_t pulse =0;             //output pulse time counter
volatile uint8_t pulseOut = 0;          //output pulse counter

void HallSIG(){
  PulseCount++;                         //increments pulse counter when interrupted on hallPin
  if (PulseCount >=4){                  //resets pulse counter on 4th pulse, increments group counter
    PulseCount = 0;
    GrpCount++;
    if (GrpCount >=3){                  //resets group counter on 3rd group trigger
      GrpCount = 0;
      uint32_t now = micros();          //holds current run time static
      RevTime = now - LastRevTime;      //Calculates RPM time after 1st rev
      LastRevTime = now;                //holds RPM time each revolution
      PulseTrig = true;                 //signal loop to pulse
    }
  }
}

void setup() {
  pinMode(hallPin, INPUT_PULLUP);      //allows internal arduino to pull-up voltage when a ground signal is received from CKP
  pinMode(ECUPin,INPUT);               //sets ECU output pin to floating value for ECU handled Pull-up
  pinMode(CamPin, INPUT);              //sets CPS output pin to floating value for tach wake-up

  attachInterrupt(digitalPinToInterrupt(hallPin),HallSIG,RISING);   //sets pulses to be controlled by flywheel tooth readings on rising edges
}

void loop() {
    unsigned long RevOut = RevTime;                   //holds time value of single revolution determined in ISR
    unsigned long now = micros();
    if (PulseTrig){
      unsigned long Revout2 = now - pulse;
      pulse = now;
      if ((Revout2 >= ((RevOut/2)-50))&&(Revout2 <=((RevOut/2)+50))||(Revout2 >= (RevOut-50)&&(Revout2 <= (RevOut+50)))){
        for (int i=0; i<4; i++){
          pinMode(ECUPin,OUTPUT);
          digitalWrite(ECUPin,LOW);
          delayMicroseconds(20);
          pinMode(ECUPin,INPUT);
          delayMicroseconds(20);
          
        }
        pulseOut++;
      }
      else{
        pinMode(ECUPin,INPUT);
      }
      if (pulseOut == 2){
        pulseOut = 0;
        PulseTrig = false;
      }
    }
  }

/*
    if (GrpCount == 1){
    pinMode(CamPin, OUTPUT);                  //Enable CPS output for 1st pulse group 
    digitalWrite(CamPin, LOW);                //Ground Pulse for 1st pulse group until 2nd group detected
    }
    else {
      pinMode(CamPin,INPUT);
    }
    if (digitalRead(hallPin) == LOW){         //pass 1st two pulse groups synced with flywheel
      pinMode(ECUPin, OUTPUT);
      digitalWrite(ECUPin, LOW);
      }
    else {
      pinMode(ECUPin, INPUT);                 //return to floating voltage when not passing pulse
    }
  }
  else {
    pinMode(ECUPin, INPUT);                   //return to floating when pulse trigger off
    pinMode(CamPin, INPUT);                   //return to floating when pulse trigger off
  }
}
*/
