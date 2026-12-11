
#define BLYNK_TEMPLATE_ID "TMPL4_m4QdEP_"
#define BLYNK_TEMPLATE_NAME "CareBox"
#define BLYNK_AUTH_TOKEN "fS0JSCu2Wl5E8TG-WoxzjR7ygWg5busX"
#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <WidgetTimeInput.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Preferences.h>
#include <time.h>

// ==========================================
// WiFi Configuration
// ==========================================

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// Finland timezone with daylight saving
const char* timezone =
  "EET-2EEST,M3.5.0/3,M10.5.0/4";

// ==========================================
// Hardware Configuration
// ==========================================

#define NUM_DRAWERS 2
#define NUM_ALARMS 3

#define BUZZER 7
#define SDA_PIN 4
#define SCL_PIN 5

const int ledPins[NUM_DRAWERS] = {
  14, 17
};

const int sensorPins[NUM_DRAWERS] = {
  13, 18
};

Adafruit_SSD1306 display(128, 64, &Wire, -1);

Preferences preferences;

// ==========================================
// Medicine Configuration
// ==========================================

String medicineNames[NUM_DRAWERS] = {
  "Medicine 1",
  "Medicine 2"
};

struct AlarmSchedule {
  int hour;
  int minute;
  uint8_t days;
  bool enabled;
  int lastTriggeredDate;
};

AlarmSchedule schedules[NUM_DRAWERS][NUM_ALARMS];

bool alarmActive[NUM_DRAWERS] = {
  false, false
};

bool drawerOpen[NUM_DRAWERS] = {
  false, false
};

bool rawDrawerOpen[NUM_DRAWERS] = {
  false, false
};

unsigned long sensorChangedAt[NUM_DRAWERS] = {
  0, 0
};

// ==========================================
// System Timers
// ==========================================

unsigned long lastBlink = 0;
unsigned long lastDisplay = 0;
unsigned long lastReconnect = 0;
unsigned long lastScheduleCheck = 0;
unsigned long lastBlynkUpdate = 0;

bool blinkState = false;
bool wifiWasConnected = false;
bool timeWasReady = false;

// ==========================================
// Time Functions
// ==========================================

bool readCurrentTime(struct tm &timeinfo) {

  time_t now = time(nullptr);

  // Check that the clock has synchronized
  if (now < 1700000000) {
    return false;
  }

  return localtime_r(&now, &timeinfo) != nullptr;
}

int getDateKey(const struct tm &timeinfo) {

  return (timeinfo.tm_year + 1900) * 10000
       + (timeinfo.tm_mon + 1) * 100
       + timeinfo.tm_mday;
}

// ==========================================
// Preferences Storage
// ==========================================

String alarmKey(int drawer, int alarm, char field) {

  return String("a")
       + String(drawer)
       + String(alarm)
       + String(field);
}

void saveMedicineName(int drawer) {

  String key = "name" + String(drawer);

  preferences.putString(
    key.c_str(),
    medicineNames[drawer]
  );
}

void saveSchedule(int drawer, int alarm) {

  AlarmSchedule &s = schedules[drawer][alarm];

  preferences.putInt(
    alarmKey(drawer, alarm, 'h').c_str(),
    s.hour
  );

  preferences.putInt(
    alarmKey(drawer, alarm, 'm').c_str(),
    s.minute
  );

  preferences.putUChar(
    alarmKey(drawer, alarm, 'd').c_str(),
    s.days
  );

  preferences.putBool(
    alarmKey(drawer, alarm, 'e').c_str(),
    s.enabled
  );
}

void saveTriggeredDate(int drawer, int alarm) {

  preferences.putInt(
    alarmKey(drawer, alarm, 't').c_str(),
    schedules[drawer][alarm].lastTriggeredDate
  );
}

void loadSettings() {

  for (int d = 0; d < NUM_DRAWERS; d++) {

    String key = "name" + String(d);
    String defaultName = "Medicine " + String(d + 1);

    medicineNames[d] = preferences.getString(
      key.c_str(),
      defaultName
    );

    if (medicineNames[d].length() == 0) {
      medicineNames[d] = defaultName;
    }

    for (int a = 0; a < NUM_ALARMS; a++) {

      AlarmSchedule &s = schedules[d][a];

      s.hour = preferences.getInt(
        alarmKey(d, a, 'h').c_str(), -1
      );

      s.minute = preferences.getInt(
        alarmKey(d, a, 'm').c_str(), -1
      );

      s.days = preferences.getUChar(
        alarmKey(d, a, 'd').c_str(), 0
      );

      s.enabled = preferences.getBool(
        alarmKey(d, a, 'e').c_str(), false
      );

      s.lastTriggeredDate = preferences.getInt(
        alarmKey(d, a, 't').c_str(), 0
      );

      if (s.hour < 0 || s.hour > 23 ||
          s.minute < 0 || s.minute > 59 ||
          s.days == 0) {

        s.enabled = false;
      }
    }
  }

  Serial.println("Saved settings loaded.");
}

// ==========================================
// Alarm Status
// ==========================================

bool anyAlarmActive() {

  for (int d = 0; d < NUM_DRAWERS; d++) {

    if (alarmActive[d]) {
      return true;
    }
  }

  return false;
}

String getReminderText() {

  String message = "";

  for (int d = 0; d < NUM_DRAWERS; d++) {

    if (alarmActive[d]) {

      if (message.length() > 0) {
        message += " | ";
      }

      message += "Drawer ";
      message += String(d + 1);
      message += ": ";
      message += medicineNames[d];
    }
  }

  if (message.length() == 0) {
    return "No active reminders";
  }

  return message;
}

// ==========================================
// OLED Display
// ==========================================

void updateDisplay() {

  struct tm timeinfo;

  char timeText[16] = "--:--:--";
  char dateText[16] = "--.--.----";

  bool timeReady = readCurrentTime(timeinfo);

  if (timeReady) {

    strftime(
      timeText,
      sizeof(timeText),
      "%H:%M:%S",
      &timeinfo
    );

    strftime(
      dateText,
      sizeof(dateText),
      "%d.%m.%Y",
      &timeinfo
    );
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setTextWrap(false);

  display.setCursor(0, 0);
  display.print("CAREBOX");

  display.setCursor(98, 0);

  if (WiFi.status() == WL_CONNECTED) {
    display.print("WiFi");
  } else {
    display.print("OFF");
  }

  display.drawLine(
    0, 10, 127, 10, SSD1306_WHITE
  );

  if (anyAlarmActive()) {

    display.setCursor(0, 14);
    display.print("MEDICINE TIME!");

    int y = 27;

    for (int d = 0; d < NUM_DRAWERS; d++) {

      if (alarmActive[d]) {

        display.setCursor(0, y);

        display.print("D");
        display.print(d + 1);
        display.print(": ");

        display.print(
          medicineNames[d].substring(0, 17)
        );

        y += 12;
      }
    }

    display.setCursor(0, 55);
    display.print(timeText);

  } else {

    display.setTextSize(2);
    display.setCursor(16, 16);
    display.print(timeText);

    display.setTextSize(1);
    display.setCursor(34, 38);
    display.print(dateText);

    display.setCursor(25, 54);

    if (timeReady) {
      display.print("System Ready");
    } else {
      display.print("Waiting Time");
    }
  }

  display.display();
}

// ==========================================
// Update Blynk Dashboard
// ==========================================

void updateBlynkDashboard() {

  if (!Blynk.connected()) {
    return;
  }

  struct tm timeinfo;
  char timeText[16] = "--:--:--";

  if (readCurrentTime(timeinfo)) {

    strftime(
      timeText,
      sizeof(timeText),
      "%H:%M:%S",
      &timeinfo
    );
  }

  Blynk.virtualWrite(V13, timeText);
  Blynk.virtualWrite(V12, getReminderText());
}

// ==========================================
// Start Alarm
// ==========================================

void startAlarm(int drawer) {

  alarmActive[drawer] = true;

  blinkState = true;
  lastBlink = millis();

  Serial.print("Alarm started: Drawer ");
  Serial.println(drawer + 1);

  Serial.print("Medicine: ");
  Serial.println(medicineNames[drawer]);

  if (drawerOpen[drawer]) {
    Serial.println(
      "Drawer already open. Close and reopen."
    );
  }

  updateDisplay();
}

// ==========================================
// Stop Alarm
// ==========================================

void stopAlarm(int drawer) {

  alarmActive[drawer] = false;

  digitalWrite(ledPins[drawer], LOW);

  if (!anyAlarmActive()) {
    digitalWrite(BUZZER, LOW);
  }

  Serial.print("Alarm stopped: Drawer ");
  Serial.println(drawer + 1);

  Serial.println("Drawer opened.");

  updateDisplay();
}

// ==========================================
// Stop all active alarms from Blynk (V14)
// ==========================================

BLYNK_WRITE(V14) {
  if (param.asInt() != 1) return;

  for (int d = 0; d < NUM_DRAWERS; d++) {
    alarmActive[d] = false;
    digitalWrite(ledPins[d], LOW);
  }
  digitalWrite(BUZZER, LOW);
  blinkState = false;

  Serial.println("All active alarms stopped from Blynk.");
  updateDisplay();
  updateBlynkDashboard();
}

// ==========================================
// Reed Sensor Monitoring
// ==========================================

void checkDrawerSensors() {

  unsigned long now = millis();

  for (int d = 0; d < NUM_DRAWERS; d++) {

    // LOW = magnet near = drawer closed
    // HIGH = magnet away = drawer open

    bool currentReading =
      digitalRead(sensorPins[d]) == HIGH;

    if (currentReading != rawDrawerOpen[d]) {

      rawDrawerOpen[d] = currentReading;
      sensorChangedAt[d] = now;
    }

    // Debounce sensor readings
    if (now - sensorChangedAt[d] >= 50) {

      if (drawerOpen[d] != rawDrawerOpen[d]) {

        drawerOpen[d] = rawDrawerOpen[d];

        Serial.print("Drawer ");
        Serial.print(d + 1);

        if (drawerOpen[d]) {

          Serial.println(" OPEN");

          if (alarmActive[d]) {
            stopAlarm(d);
          }

        } else {

          Serial.println(" CLOSED");
        }
      }
    }
  }
}

// ==========================================
// Scheduled Alarm Checking
// ==========================================

void checkSchedules() {

  struct tm timeinfo;

  if (!readCurrentTime(timeinfo)) {
    return;
  }

  int today = getDateKey(timeinfo);

  // Blynk: Monday = 1, Sunday = 7
  // ESP32: Sunday = 0, Monday = 1

  int weekday = timeinfo.tm_wday;

  if (weekday == 0) {
    weekday = 7;
  }

  for (int d = 0; d < NUM_DRAWERS; d++) {

    for (int a = 0; a < NUM_ALARMS; a++) {

      AlarmSchedule &s = schedules[d][a];

      if (!s.enabled) {
        continue;
      }

      bool correctDay =
        (s.days & (1 << (weekday - 1))) != 0;

      bool correctTime =
        timeinfo.tm_hour == s.hour &&
        timeinfo.tm_min == s.minute;

      bool notTriggeredToday =
        s.lastTriggeredDate != today;

      if (correctDay &&
          correctTime &&
          notTriggeredToday) {

        s.lastTriggeredDate = today;

        saveTriggeredDate(d, a);

        Serial.print("Scheduled reminder: ");
        Serial.print(d + 1);
        Serial.print(" / Alarm ");
        Serial.println(a + 1);

        startAlarm(d);
      }
    }
  }
}

// ==========================================
// Receive Medicine Names from Blynk
// ==========================================

void receiveMedicineName(
  int drawer,
  String name
) {

  name.trim();

  if (name.length() == 0) {
    name = "Medicine " + String(drawer + 1);
  }

  name = name.substring(0, 40);

  if (medicineNames[drawer] != name) {

    medicineNames[drawer] = name;

    saveMedicineName(drawer);
  }

  Serial.print("Medicine ");
  Serial.print(drawer + 1);
  Serial.print(" name: ");
  Serial.println(medicineNames[drawer]);
}

BLYNK_WRITE(V0) {

  receiveMedicineName(
    0,
    param.asStr()
  );
}

BLYNK_WRITE(V1) {

  receiveMedicineName(
    1,
    param.asStr()
  );
}

// ==========================================
// Receive Alarm Times from Blynk
// ==========================================

void receiveSchedule(
  int drawer,
  int alarm,
  const BlynkParam &param
) {

  AlarmSchedule &s = schedules[drawer][alarm];

  int oldHour = s.hour;
  int oldMinute = s.minute;
  uint8_t oldDays = s.days;
  bool oldEnabled = s.enabled;

  // Ignore an empty cloud response
  if (param.getLength() == 0) {
    return;
  }

  TimeInputParam t(param);

  if (!t.hasStartTime()) {

    s.enabled = false;
    s.hour = -1;
    s.minute = -1;
    s.days = 0;

  } else {

    s.hour = t.getStartHour();
    s.minute = t.getStartMinute();
    s.days = 0;

    // Blynk weekday mapping:
    // Monday = 1 ... Sunday = 7

    for (int day = 1; day <= 7; day++) {

      if (t.isWeekdaySelected(day)) {
        s.days |= (1 << (day - 1));
      }
    }

    s.enabled =
      s.hour >= 0 &&
      s.hour <= 23 &&
      s.minute >= 0 &&
      s.minute <= 59 &&
      s.days != 0;
  }

  bool changed =
    oldHour != s.hour ||
    oldMinute != s.minute ||
    oldDays != s.days ||
    oldEnabled != s.enabled;

  if (changed) {

    // A changed time is treated as a new schedule
    if (oldHour != s.hour ||
        oldMinute != s.minute) {

      s.lastTriggeredDate = 0;
      saveTriggeredDate(drawer, alarm);
    }

    saveSchedule(drawer, alarm);
  }

  Serial.print("Medicine ");
  Serial.print(drawer + 1);

  Serial.print(" Alarm ");
  Serial.print(alarm + 1);
  Serial.print(": ");

  if (s.enabled) {

    Serial.printf(
      "%02d:%02d\n",
      s.hour,
      s.minute
    );

    Serial.print("Days mask: ");
    Serial.println(s.days);

  } else {

    Serial.println("Disabled");
  }
}

// Medicine 1 - Alarm 1
BLYNK_WRITE(V3) {
  receiveSchedule(0, 0, param);
}

// Medicine 1 - Alarm 2
BLYNK_WRITE(V4) {
  receiveSchedule(0, 1, param);
}

// Medicine 1 - Alarm 3
BLYNK_WRITE(V5) {
  receiveSchedule(0, 2, param);
}

// Medicine 2 - Alarm 1
BLYNK_WRITE(V6) {
  receiveSchedule(1, 0, param);
}

// Medicine 2 - Alarm 2
BLYNK_WRITE(V7) {
  receiveSchedule(1, 1, param);
}

// Medicine 2 - Alarm 3
BLYNK_WRITE(V8) {
  receiveSchedule(1, 2, param);
}

// ==========================================
// Blynk Connection
// ==========================================

BLYNK_CONNECTED() {

  Serial.println("Blynk Connected!");

  // Retrieve saved settings from Blynk
  Blynk.syncVirtual(V0, V1);

  Blynk.syncVirtual(V3, V4, V5);
  Blynk.syncVirtual(V6, V7, V8);
  Blynk.virtualWrite(V14, 0);

  updateBlynkDashboard();
}

// ==========================================
// WiFi and Blynk Reconnection
// ==========================================

void checkConnection() {

  unsigned long now = millis();

  bool wifiConnected =
    WiFi.status() == WL_CONNECTED;

  if (wifiConnected && !wifiWasConnected) {

    Serial.println("WiFi Connected!");
    Serial.println(WiFi.localIP());

    Serial.println("Synchronizing time...");

    configTzTime(
      timezone,
      "pool.ntp.org",
      "time.google.com"
    );
  }

  if (!wifiConnected && wifiWasConnected) {

    Serial.println("WiFi Disconnected.");
    Serial.println("Offline mode active.");

    Blynk.disconnect();
  }

  wifiWasConnected = wifiConnected;

  if (wifiConnected) {

    if (Blynk.connected()) {

      Blynk.run();

    } else if (now - lastReconnect >= 10000) {

      lastReconnect = now;

      Blynk.connect(500);
    }
  }
}

// ==========================================
// LED and Buzzer Control
// ==========================================

void updateAlarmOutputs() {

  unsigned long now = millis();

  if (now - lastBlink >= 300) {

    lastBlink = now;
    blinkState = !blinkState;
  }

  for (int d = 0; d < NUM_DRAWERS; d++) {

    digitalWrite(
      ledPins[d],
      alarmActive[d] && blinkState
    );
  }

  digitalWrite(
    BUZZER,
    anyAlarmActive() && blinkState
  );
}

// ==========================================
// Setup
// ==========================================

// Print locally restored settings before connecting to WiFi or Blynk.
void printSavedSettings() {
  Serial.println("\n--- LOCAL STORAGE: RESTORED SETTINGS ---");
  for (int d = 0; d < NUM_DRAWERS; d++) {
    Serial.printf("Drawer %d: %s\n", d + 1, medicineNames[d].c_str());
    for (int a = 0; a < NUM_ALARMS; a++) {
      const AlarmSchedule &s = schedules[d][a];
      Serial.printf("  Alarm %d: ", a + 1);
      if (s.enabled) {
        Serial.printf("%02d:%02d | Days mask: %u | Last triggered: %d\n",
                      s.hour, s.minute, (unsigned int)s.days, s.lastTriggeredDate);
      } else {
        Serial.println("Disabled");
      }
    }
  }
  Serial.println("--- END LOCAL STORAGE ---\n");
}

void setup() {

  Serial.begin(115200);
  delay(2000); // Allow USB Serial Monitor to attach at startup.

  // Configure LEDs and reed sensors
  for (int d = 0; d < NUM_DRAWERS; d++) {

    pinMode(ledPins[d], OUTPUT);
    digitalWrite(ledPins[d], LOW);

    pinMode(sensorPins[d], INPUT_PULLUP);

    drawerOpen[d] =
      digitalRead(sensorPins[d]) == HIGH;

    rawDrawerOpen[d] = drawerOpen[d];
  }

  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, LOW);

  // Initialize OLED
  Wire.begin(SDA_PIN, SCL_PIN);

  if (!display.begin(
        SSD1306_SWITCHCAPVCC, 0x3C)) {

    Serial.println("OLED connection failed.");

    while (true) {
      delay(1000);
    }
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 20);
  display.println("Starting CareBox...");
  display.display();

  // Load saved medicine settings
  preferences.begin("carebox2", false);

  loadSettings();
  printSavedSettings();

  // Start WiFi
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid, password);

  // Configure Blynk
  Blynk.config(BLYNK_AUTH_TOKEN);

  Serial.println("========================");
  Serial.println("CareBox Ready - 2 Drawers");
  Serial.println("========================");
}

// ==========================================
// Main Loop
// ==========================================

void loop() {

  unsigned long now = millis();

  // Monitor drawer opening and closing
  checkDrawerSensors();

  // Check clock synchronization
  struct tm timeinfo;

  if (!timeWasReady &&
      readCurrentTime(timeinfo)) {

    timeWasReady = true;

    Serial.println("Time synchronized!");
    Serial.println(
      &timeinfo,
      "%d.%m.%Y %H:%M:%S"
    );
  }

  // Check medicine schedules
  if (now - lastScheduleCheck >= 250) {

    lastScheduleCheck = now;

    checkSchedules();
  }

  // Control LEDs and buzzer
  updateAlarmOutputs();

  // Update OLED every second
  if (now - lastDisplay >= 1000) {

    lastDisplay = now;

    updateDisplay();
  }

  // Maintain internet connection
  checkConnection();

  // Update mobile dashboard every second
  if (now - lastBlynkUpdate >= 1000) {

    lastBlynkUpdate = now;

    updateBlynkDashboard();
  }
}
