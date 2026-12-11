# CareBox – Smart Medicine Reminder Box

CareBox is an IoT smart medicine box that helps users take their medicine on time. The final prototype has two medicine drawers. An ESP32-S3 microcontroller controls them and connects to the **Blynk** mobile app, where medicine names and reminder times are set.

The project was developed for the **IoT Project 1** course (Autumn 2026) at **Savonia University of Applied Sciences**, Kuopio, Finland.

---

## Features

- **Two medicine drawers.** Each drawer has its own name and reminder schedule.
- **Three reminders per medicine.** Each one can be set to run on selected weekdays.
- **LED and buzzer alerts.** The LED of the matching drawer lights up and the buzzer sounds when a dose is due.
- **Simultaneous reminders.** Both drawers can alert at the same time.
- **OLED display.** Shows the current time, date, system status and active medicine reminders.
- **Blynk mobile app.** Set medicine names, schedules and weekdays, and stop alarms remotely.
- **Automatic time sync.** Uses NTP with the Finnish time zone and daylight saving time.
- **Local storage.** Settings are saved in non-volatile memory with the Preferences library, so they survive a restart.
- **Duplicate alarm prevention.** The same scheduled reminder does not ring twice.
- **Offline operation.** Reminders keep running without internet once the clock has been synchronised.
- **Automatic Wi-Fi reconnection.**
- **3D-printed enclosure.** A simple, print-friendly box with two sliding drawers and the OLED on top.

---

## Hardware

| Component | Quantity | Purpose |
|---|---|---|
| ESP32-S3-DevKitC-1 | 1 | Main microcontroller (Wi-Fi) |
| OLED display (I2C, address `0x3C`) | 1 | Shows time, date, status and reminders |
| LED | 2 | One reminder light per drawer |
| 220 Ω resistor | 2 | Current limiting for the LEDs |
| Buzzer | 1 | Sound alert |
| Magnetic reed sensor + magnet | 2 | Drawer-open detection (disconnected in the final prototype – see below) |
| Breadboard and jumper wires | 1 set | Prototype connections |
| 5 V USB power bank | 1 | Power supply |
| 3D-printed enclosure | 1 | Box body with two sliding drawers |

### Pin Connections

| Component | ESP32-S3 connection |
|---|---|
| LED 1 (Drawer 1) | GPIO 14 |
| LED 2 (Drawer 2) | GPIO 17 |
| Buzzer | GPIO 7 |
| OLED SDA | GPIO 4 |
| OLED SCL | GPIO 5 |
| OLED VCC | 3.3V |
| OLED GND | GND |
| Reed Sensor 1 *(disconnected)* | GPIO 13 |
| Reed Sensor 2 *(disconnected)* | GPIO 18 |

- Both LEDs use 220 Ω resistors.
- The prototype is powered over USB from a 5 V power bank.

---

## Blynk Configuration

| Virtual Pin | Function |
|---|---|
| V0 | Medicine 1 name |
| V1 | Medicine 2 name |
| V3 – V5 | Medicine 1 reminder schedules |
| V6 – V8 | Medicine 2 reminder schedules |
| V12 | Current reminder status |
| V13 | Current time |
| V14 | Stop Alarm button |

---

## How It Works

1. In the Blynk app, the user sets the medicine name for each drawer, up to three reminder times, and the weekdays they apply to.
2. The ESP32 saves these settings in non-volatile memory and syncs its clock using NTP.
3. When a reminder is due, the LED on the matching drawer turns on, the buzzer sounds, and the OLED shows the medicine name.
4. The user takes the medicine and presses **Stop Alarm** (V14) in the Blynk app. This stops all active alarms, turns off the LEDs and silences the buzzer.
5. The reminder is marked as triggered for that day, so it does not repeat.

---

## Final Hardware Modification

Two magnetic reed sensors were first installed to detect when a drawer was opened and stop its alarm automatically. Both worked during the first tests, but they were damaged during final assembly. They were therefore disconnected from the final prototype.

To keep the main function working, a **Stop Alarm button** was added to the Blynk app on virtual pin **V14**. All other hardware and reminder functions work normally.

---

## Data Storage and Offline Operation

- Medicine names, reminder schedules, selected days and alarm trigger dates are stored in the ESP32's non-volatile memory.
- After the clock has been synchronised, reminders keep running without internet as long as the device stays powered.
- After a full power loss, the saved settings remain, but the device needs internet to sync the clock again.
- Remote control through Blynk needs an active internet connection.

---

## Software

- **Language:** C++
- **IDE:** Arduino IDE
- **Main libraries:** Blynk, WiFi, Preferences, an OLED display library, and NTP time functions

### Getting Started

1. Install the Arduino IDE and add ESP32 board support.
2. Install the required libraries (Blynk and the OLED display library).
3. Clone this repository and open the firmware sketch.
4. Enter your own Wi-Fi name, Wi-Fi password and Blynk authentication token in the sketch.
5. Select the board **ESP32-S3-DevKitC-1** and the correct COM port.
6. Upload the code.
7. In the Blynk app, set up widgets on the virtual pins listed above.

> ⚠️ **Security note:** Do not commit your Wi-Fi credentials or Blynk authentication token to this public repository. Replace them with placeholders before pushing.

---

## Testing

These functions were tested successfully:

- Single medicine reminders
- Simultaneous reminders for both drawers
- LED and buzzer operation
- OLED display updates
- Setting medicine names and schedules
- Weekday selection
- Duplicate alarm prevention
- Settings kept after a restart
- Offline reminder operation
- Automatic Wi-Fi reconnection
- Reed sensor operation (before final assembly)
- Stopping alarms manually from the Blynk app

---

## Team

| Name | Role |
|---|---|
| **Leslie Foncham Mbunda** | Group manager and general coordinator; hardware; 3D design and printing; report writing; software support |
| **Khaled Ahmed** | Software and mobile app |
| **Sudhir Kattel** | Hardware and 3D printing |
| **Ahad** | Report writing |
| **Ragan Dangol** | Report writing |

**Course:** IoT Project 1, Autumn 2026
**Teachers:** Koponen and Matilainen
**School:** Savonia University of Applied Sciences, Kuopio, Finland

---

## Future Improvements

- An RTC module with a backup battery
- Better drawer detection sensors
- A physical Stop Alarm button for offline use
- Remote alarm activation by family members or caregivers
- Mobile notifications for missed reminders
- A built-in rechargeable battery
- A dedicated PCB instead of a breadboard

---

## Project Status

The CareBox prototype was completed and demonstrated successfully. The reed sensors failed during final assembly, but the main medicine reminder functions still work.

---

## License

This project was made for educational purposes as part of a course at Savonia University of Applied Sciences.
