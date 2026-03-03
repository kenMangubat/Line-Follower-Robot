# Line-Follower-Robot
PID Algorithm

================================================================
                    MATERIALS / COMPONENTS
================================================================
- Arduino Uno
- QTR-8A Line Follower Sensor (8 analog sensors)
- DRV8833 Motor Driver
- 2x DC Motors
- 2x Lithium Battery 3.7V (in series = 7.4V)
- 1x Push Button

================================================================
           ARDUINO UNO --> QTR-8A SENSOR PIN ASSIGNMENT
================================================================
Arduino A0  -->  QTR-8A D8
Arduino A1  -->  QTR-8A D7
Arduino A2  -->  QTR-8A D6
Arduino A3  -->  QTR-8A D5
Arduino A4  -->  QTR-8A D4
Arduino A5  -->  QTR-8A D3
Arduino A6  -->  QTR-8A D2
Arduino A7  -->  QTR-8A D1
Arduino D8  -->  QTR-8A IR (Emitter)
Arduino 5V  -->  QTR-8A VCC
Arduino GND -->  QTR-8A GND

================================================================
           ARDUINO UNO --> DRV8833 PIN ASSIGNMENT
================================================================
Arduino D9  -->  DRV8833 IN1  (Right Motor A)
Arduino D6  -->  DRV8833 IN2  (Right Motor B)
Arduino D5  -->  DRV8833 IN3  (Left Motor A)
Arduino D3  -->  DRV8833 IN4  (Left Motor B)

================================================================
               DRV8833 --> DC MOTORS
================================================================
DRV8833 OUT1 + OUT2  -->  Right DC Motor
DRV8833 OUT3 + OUT4  -->  Left DC Motor

================================================================
               PUSH BUTTON
================================================================
Button Leg 1  -->  Arduino D2
Button Leg 2  -->  Arduino GND
(No resistor needed - code uses INPUT_PULLUP)

================================================================
               POWER
================================================================
2x 3.7V Battery in series (7.4V)  -->  Arduino VIN
2x 3.7V Battery in series (7.4V)  -->  DRV8833 VM
Arduino GND and DRV8833 GND must share COMMON GND

created by: Ken Harvey Mangubat
