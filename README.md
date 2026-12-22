# Biometric Attendance System with Fingerprint Sensor and Arduino

An Arduino Uno records attendance by fingerprint. Each user is identified by an R305 fingerprint sensor, and the time and date from a DS3231 real-time clock are saved in the Arduino's EEPROM. A 16x2 LCD shows the time and status messages, and four buttons are used to enroll and delete fingerprints. Records can be downloaded to a computer over USB.

The main sketch started from CircuitDigest's fingerprint-based attendance system tutorial and was extended and corrected for this project.

## Features

- Enroll and delete fingerprints for up to 10 users, using the buttons and LCD
- Identify a user and save the time and date of their attendance
- Keep records when the power is off (EEPROM and battery-backed clock)
- Download all records to the Serial Monitor
- Buzzer and LED feedback

## Parts

| Part | Quantity |
| --- | ---: |
| Arduino Uno | 1 |
| R305 fingerprint sensor | 1 |
| DS3231 real-time clock module | 1 |
| 16x2 LCD and 10 kΩ potentiometer for contrast | 1 |
| Push buttons | 4 |
| Buzzer | 1 |
| LED and 220 Ω resistor | 1 |
| Breadboard and jumper wires | |

## Wiring

| Component | Arduino pin |
| --- | --- |
| Fingerprint sensor TX | D2 |
| Fingerprint sensor RX | D3 |
| LCD RS, EN | D8, D9 |
| LCD D4, D5, D6, D7 | D10, D11, D12, D13 |
| DS3231 SDA, SCL | A4, A5 |
| Register / back button | A0 |
| Delete / OK button | A1 |
| Forward button | A2 |
| Reverse button | A3 |
| Buzzer | D5 |
| Ready LED | D7 |

Each button connects its pin to GND; the sketch uses the internal pull-up resistors.

## Using the system

| Action | How |
| --- | --- |
| Mark attendance | Place an enrolled finger on the sensor |
| Enroll a finger | Press Register, choose an ID with Forward and Reverse, press OK, then place the finger twice |
| Delete a finger | Press Delete, choose an ID, press OK |
| Download records | Hold Register while powering on, with the Serial Monitor open at 9600 baud |
| Erase all records | Hold Delete while powering on |

The EEPROM holds 14 records per user. When a user's records are full, the LCD asks you to download and erase them.

## Set up

1. Install the [Arduino IDE](https://www.arduino.cc/en/software).
2. From the Library Manager, install **Adafruit Fingerprint Sensor Library** and **RTClib**.
3. Open `design_attendance_fingerprint_sensor/design_attendance_fingerprint_sensor.ino` and upload it to the Uno.

The clock is set automatically to the upload time the first time it runs.

## Repository

| Folder | Contents |
| --- | --- |
| `design_attendance_fingerprint_sensor/` | Main sketch |
| `components/` | Sketches used to test each part on its own |
| `.github/workflows/` | Compile check that runs on every push |
