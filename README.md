# Jeep-Tach
3-pulse group to 2-pulse group converter

Uno R3 Code to adjust Jeep TJ 4.0 Flywheel pulse grouping input to Jeep 2.5 Pulse grouping output.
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
(June 3, 2026) Fundamental read/write interference error fixed. Timing of CPS adjusted to be 0.5 revs per CKPS rev
                removed delayMicroseconds from loop code for smoother operation. Snapshot values recorded
                for write between rev reads (blocked interrupts during snapshot) Parameterized timing adjustment 
                values for ease of fine tuning. GPT Codex assisted restructuring/reassignment.

NOTE: THIS CODE DOES NOT RETAIN TDC PHASING AS EXPECTED FOR FUEL INJECTION AND IGNITION TIMING. DO NOT USE
FOR GASOLINE TIMING/SWAPS RETAINING THE ORIGINAL ECU FOR ENGINE MANAGEMENT. THIS IS ONLY FOR USE TO RETAIN
OEM GAUGE FUNCTIONALITY.
