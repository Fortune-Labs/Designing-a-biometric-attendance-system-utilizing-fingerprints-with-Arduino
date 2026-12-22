// Fingerprint attendance system
//
// An R305 fingerprint sensor identifies a user, and the Arduino stores the
// time and date of each attendance in EEPROM, using a DS3231 real-time clock.
// A 16x2 LCD shows the time and status, and four buttons are used to enroll
// and delete fingerprints.
//
// Hold REGISTER while powering on: print all attendance records to the
//   Serial Monitor (9600 baud).
// Hold DELETE while powering on: erase all attendance records.

#include <Adafruit_Fingerprint.h>
#include <EEPROM.h>
#include <LiquidCrystal.h>
#include <RTClib.h>
#include <SoftwareSerial.h>
#include <Wire.h>

// LCD (4-bit mode)
const int LCD_RS = 8, LCD_EN = 9, LCD_D4 = 10, LCD_D5 = 11, LCD_D6 = 12, LCD_D7 = 13;
LiquidCrystal lcd(LCD_RS, LCD_EN, LCD_D4, LCD_D5, LCD_D6, LCD_D7);

// Fingerprint sensor on software serial: D2 <- sensor TX, D3 -> sensor RX
SoftwareSerial fingerSerial(2, 3);
Adafruit_Fingerprint finger(&fingerSerial);

// DS3231 on the I2C pins (A4 SDA, A5 SCL)
RTC_DS3231 rtc;

// Buttons (to GND, internal pull-ups) and outputs
const int BTN_REGISTER = A0;  // enroll / back
const int BTN_DELETE   = A1;  // delete / OK
const int BTN_FORWARD  = A2;  // next ID
const int BTN_REVERSE  = A3;  // previous ID
const int BUZZER_PIN   = 5;
const int READY_LED    = 7;   // on while waiting for a finger

// EEPROM layout (1024 bytes on the Uno)
//   0..979     attendance records: 10 users x 14 records x 7 bytes
//   1000..1009 number of records stored for each user
const int USERS            = 10;
const int RECORDS_PER_USER = 14;
const int RECORD_SIZE      = 7;   // hour, minute, second, day, month, year high, year low
const int USER_BLOCK       = RECORDS_PER_USER * RECORD_SIZE;
const int COUNT_BASE       = 1000;

DateTime now;

bool pressed(int pin) { return digitalRead(pin) == LOW; }

void beep(int ms) {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(ms);
  digitalWrite(BUZZER_PIN, LOW);
}

void showMessage(const char *line1, const char *line2 = "") {
  lcd.clear();
  lcd.print(line1);
  lcd.setCursor(0, 1);
  lcd.print(line2);
}

void print2(int value) {
  if (value < 10) Serial.print('0');
  Serial.print(value);
}

void lcdPrint2(int value) {
  if (value < 10) lcd.print('0');
  lcd.print(value);
}

int recordCount(int user) {
  int count = EEPROM.read(COUNT_BASE + user - 1);
  return count > RECORDS_PER_USER ? 0 : count;
}

void eraseRecords() {
  for (int i = 0; i < USERS * USER_BLOCK; i++) EEPROM.update(i, 0xFF);
  for (int i = 0; i < USERS; i++) EEPROM.update(COUNT_BASE + i, 0);
}

void downloadRecords() {
  Serial.println(F("Attendance records"));
  for (int user = 1; user <= USERS; user++) {
    int count = recordCount(user);
    Serial.print(F("User "));
    Serial.print(user);
    Serial.print(F(": "));
    Serial.print(count);
    Serial.println(F(" record(s)"));
    for (int r = 0; r < count; r++) {
      int a = (user - 1) * USER_BLOCK + r * RECORD_SIZE;
      int year = (EEPROM.read(a + 5) << 8) | EEPROM.read(a + 6);
      Serial.print(F("  "));
      print2(EEPROM.read(a + 3)); Serial.print('/');
      print2(EEPROM.read(a + 4)); Serial.print('/');
      Serial.print(year);         Serial.print(' ');
      print2(EEPROM.read(a));     Serial.print(':');
      print2(EEPROM.read(a + 1)); Serial.print(':');
      print2(EEPROM.read(a + 2));
      Serial.println();
    }
  }
}

// Returns false if this user's records are full.
bool saveAttendance(int user) {
  if (user < 1 || user > USERS) return false;
  int count = recordCount(user);
  if (count >= RECORDS_PER_USER) return false;

  int a = (user - 1) * USER_BLOCK + count * RECORD_SIZE;
  EEPROM.update(a,     now.hour());
  EEPROM.update(a + 1, now.minute());
  EEPROM.update(a + 2, now.second());
  EEPROM.update(a + 3, now.day());
  EEPROM.update(a + 4, now.month());
  EEPROM.update(a + 5, now.year() >> 8);
  EEPROM.update(a + 6, now.year() & 0xFF);
  EEPROM.update(COUNT_BASE + user - 1, count + 1);
  return true;
}

// Lets the user pick an ID with FORWARD and REVERSE.
// Returns the ID when DELETE (OK) is pressed, or 0 when REGISTER (back) is pressed.
int chooseId(const char *title) {
  int id = 1;
  showMessage(title);
  delay(500);
  while (true) {
    lcd.setCursor(0, 1);
    lcd.print(id);
    lcd.print("  ");
    if (pressed(BTN_FORWARD)) {
      id = id % USERS + 1;
      delay(300);
    } else if (pressed(BTN_REVERSE)) {
      id = id == 1 ? USERS : id - 1;
      delay(300);
    } else if (pressed(BTN_DELETE)) {
      delay(300);
      return id;
    } else if (pressed(BTN_REGISTER)) {
      delay(300);
      return 0;
    }
  }
}

bool captureImage(int slot) {
  while (finger.getImage() != FINGERPRINT_OK) delay(50);
  return finger.image2Tz(slot) == FINGERPRINT_OK;
}

void enrollFinger() {
  int id = chooseId("Enroll ID:");
  if (id == 0) return;

  showMessage("Place finger");
  if (!captureImage(1)) { showMessage("Read failed", "Try again"); delay(2000); return; }

  showMessage("Remove finger");
  delay(1500);
  while (finger.getImage() != FINGERPRINT_NOFINGER) delay(50);

  showMessage("Place same", "finger again");
  if (!captureImage(2)) { showMessage("Read failed", "Try again"); delay(2000); return; }

  if (finger.createModel() != FINGERPRINT_OK) {
    showMessage("Prints did not", "match");
  } else if (finger.storeModel(id) != FINGERPRINT_OK) {
    showMessage("Could not store");
  } else {
    showMessage("Finger stored", "");
    lcd.setCursor(0, 1);
    lcd.print("ID ");
    lcd.print(id);
    beep(200);
  }
  delay(2000);
}

void deleteFinger() {
  int id = chooseId("Delete ID:");
  if (id == 0) return;

  if (finger.deleteModel(id) == FINGERPRINT_OK) {
    showMessage("Finger deleted");
    beep(200);
  } else {
    showMessage("Delete failed", "Try again");
  }
  delay(2000);
}

// Returns the matched ID, or -1 if there is no finger or no match.
int identifyFinger() {
  if (finger.getImage() != FINGERPRINT_OK) return -1;
  if (finger.image2Tz() != FINGERPRINT_OK) return -1;
  if (finger.fingerFastSearch() != FINGERPRINT_OK) {
    showMessage("Finger not found", "Try again");
    delay(2000);
    return -1;
  }
  return finger.fingerID;
}

void showClock() {
  lcd.setCursor(0, 0);
  lcd.print("Time: ");
  lcdPrint2(now.hour());   lcd.print(':');
  lcdPrint2(now.minute()); lcd.print(':');
  lcdPrint2(now.second()); lcd.print("  ");
  lcd.setCursor(0, 1);
  lcd.print("Date: ");
  lcdPrint2(now.day());   lcd.print('/');
  lcdPrint2(now.month()); lcd.print('/');
  lcd.print(now.year());
}

void setup() {
  Serial.begin(9600);
  lcd.begin(16, 2);

  pinMode(BTN_REGISTER, INPUT_PULLUP);
  pinMode(BTN_DELETE, INPUT_PULLUP);
  pinMode(BTN_FORWARD, INPUT_PULLUP);
  pinMode(BTN_REVERSE, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(READY_LED, OUTPUT);

  if (pressed(BTN_REGISTER)) {
    showMessage("Sending records", "to serial");
    beep(300);
    downloadRecords();
  }
  if (pressed(BTN_DELETE)) {
    showMessage("Erasing records");
    eraseRecords();
    beep(300);
    delay(1000);
  }

  showMessage("Fingerprint", "Attendance");
  delay(2000);

  finger.begin(57600);
  if (!finger.verifyPassword()) {
    showMessage("Sensor not found", "Check wiring");
    while (true) {}
  }

  if (!rtc.begin()) {
    showMessage("Clock not found", "Check wiring");
    while (true) {}
  }
  if (rtc.lostPower()) {
    // Set the clock to the time this sketch was compiled.
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }

  lcd.clear();
  beep(200);
  digitalWrite(READY_LED, HIGH);
}

void loop() {
  now = rtc.now();
  showClock();

  int id = identifyFinger();
  if (id > 0) {
    digitalWrite(READY_LED, LOW);
    beep(100);
    if (saveAttendance(id)) {
      showMessage("Attendance saved", "");
      lcd.setCursor(0, 1);
      lcd.print("ID ");
      lcd.print(id);
    } else {
      showMessage("Records full", "Download first");
    }
    delay(2000);
    lcd.clear();
    digitalWrite(READY_LED, HIGH);
    return;
  }

  if (pressed(BTN_REGISTER)) {
    while (pressed(BTN_REGISTER)) {}
    enrollFinger();
    lcd.clear();
  } else if (pressed(BTN_DELETE)) {
    while (pressed(BTN_DELETE)) {}
    deleteFinger();
    lcd.clear();
  }

  delay(200);
}
