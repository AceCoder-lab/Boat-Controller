# PondCleaner IoT

A semi-automatic floating pond cleaner that collects leaves and debris from the water surface. It can be driven from a smartphone over the robot's own Wi-Fi, or it can run on its own by avoiding obstacles and repeating its turning pattern.

Built by **Agrinovators**, Mabini Colleges Inc.

## Features

- **Manual control:** Hold the arrow buttons on the phone dashboard to drive forward, reverse, left, or right.
- **Auto mode:** Drives forward, backs up when it sees an obstacle, turns, and continues.
- **Turn memory:** Repeats the length of its last turn, or alternates direction (ZIGZAG) to sweep the pond.
- **Speed control:** Slider from 80 to 255, with a MAX button.
- **Live sonar chart:** Shows the last 5 seconds of distance readings.
- **Battery protection:** Shows battery percentage and locks the motors below 9.6 V.
- **Captive portal:** The phone opens the dashboard automatically when it joins the robot's Wi-Fi.

## Hardware

| Part | Description |
|---|---|
| Microcontroller | ESP32 Dev Module |
| Motor driver | L293D dual H-bridge |
| Motors | 2 × 9 V DC brushed motors |
| Obstacle sensor | HC-SR04 ultrasonic |
| Battery | 3 × 18650 Li-ion, 3S1P (11.1 V nominal) |
| Battery protection | HC-5526 3S BMS, 20 A |
| Voltage regulator | MP1584 buck converter, 5.1 V output |
| Power switch | KCD1-101 rocker switch |
| Charger | 12.6 V, 2 A Li-ion |
| Filter capacitor | 1000 µF, 16 V |
| Status LED | Blinks in manual and auto mode |

## ESP32 Pin Plan

| Function | GPIO |
|---|---|
| Motor A: enable / IN1 / IN2 | 27 / 26 / 25 |
| Motor B: enable / IN1 / IN2 | 14 / 33 / 32 |
| Sonar TRIG / ECHO | 5 / 18 (ECHO through a 1 kΩ and 2 kΩ divider) |
| Battery sense | 34 (10 kΩ over 3.3 kΩ divider) |
| Status LED | 23 (through 220 Ω) |

Avoid GPIO 0, 2, 6 to 11, 12, and 15.

## Firmware

1. Open the sketch in the Arduino IDE (core 3.x).
2. Select **Tools > Board > ESP32 Dev Module**.
3. Set **Upload Speed** to 115200.
4. Connect the ESP32 over USB, with the battery power disconnected.
5. Click **Upload**. If the upload stalls at "Connecting...", hold the **BOOT** button until it starts.
6. Open the Serial Monitor at 115200 baud to see status lines.

## Using the Robot

1. Power on the robot.
2. On your phone, connect to Wi-Fi network **FishpondBot** (password `12345678`).
3. Turn off mobile data so the phone stays on the robot's network.
4. Open `http://192.168.4.1` if the dashboard does not open automatically.
5. Use the arrows to drive, or press **AUTOMATIC** to start auto mode. Press **STOP** to stop.

## Safety

- Use only lithium-ion protection and chargers rated for the 3S pack.
- Install an inline fuse (5 to 10 A, rated at least 32 V DC) between the BMS and the switch before using the robot in a pond.
- Never connect P+ or switch terminal B to any ground point.
- Never power the ESP32 from USB and the buck converter at the same time.
- Stop using the robot if the battery, driver, or wiring gets hot or smells.

## Project Status

- [x] ESP32 and LED test
- [x] Battery, BMS, and charging
- [x] Power switch and buck converter
- [ ] Motor driver verification
- [ ] HC-SR04 sensor test
- [ ] Full firmware test
- [ ] Tub test
- [ ] Pond test

## Team

Agrinovators, Mabini Colleges Inc.

## License

[Add your license here, or write "For academic use only."]
