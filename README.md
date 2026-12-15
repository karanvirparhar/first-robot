# First Robot

This is my first robotics project — a 3D-printed biped robot based on [Otto DIY](https://www.ottodiy.com/). I printed all the parts myself and assembled the electronics. It's been a fun learning experience in 3D printing, wiring, and embedded programming.

## Overview

All parts were 3D printed in PLA. The robot walks using an obstacle-avoidance sketch.

## Hardware

- **3D printed parts** — All body [parts printed](https://www.printables.com/model/31955-otto-diy-build-your-own-robot/files) in PLA (head, body, legs, feet)
- **Microcontroller** — Arduino Nano 
- **Servos** — 4 SG90 micro servos (2 per leg)
- **Ultrasonic sensor** — HC-SR04 (obstacle avoidance)
- **Power** — 4 AA batteries


## Software

- `otto-obstacle-steps.ino` — The robot walks forward continuously. When an obstacle is detected within 15 cm, it steps backward (1 step at 10–15 cm, 2 steps if < 10 cm). After the path clears, it waits 3 seconds, then returns to the start position one step at a time.

## Getting Started

```bash
# Clone the repo
git clone https://github.com/karanvirparhar/first-robot.git
cd first-robot
```

### 1. Set up Arduino IDE

1. **Install Arduino IDE** — Download from [arduino.cc](https://www.arduino.cc/en/software)
2. **Select board** — `Tools` → `Board` → `Arduino AVR Boards` → `Arduino Nano`
3. **Select port** — `Tools` → `Port` → Choose your Nano port (e.g. `COM3`)


### 2. Connect to the Robot

- Connect Arduino Nano to your computer via mini USB cable
- Ensure the robot is powered on

### 3. Install OttoDIY Library (in Arduino IDE)

1. Open Sketch → Include Library → Manage Libraries...
2. Search for "OttoDIY"
3. Click Install on OttoDIYLib by OttoDIY

### 4. Configure Servo Motors (Calibration)

The OttoDIY library includes a calibration sketch to set servo zero positions:

1. Open `File` → `Examples` → `OttoDIYLib` → `Otto_calibration`
2. Upload to Arduino Nano
3. After uploading, open Tools → Serial Monitor. Set baud rate to 9600 (bottom-right dropdown)
4. The sketch will print a menu and wait for keystrokes. Use the listed keys listed to adjust each servo such that the robot stands upright on a flat surface.
5. Save trim values to EEPROM

### 5. Use the Sketch

**Walk (obstacle avoidance):**
1. Open `otto-obstacle-steps.ino` in Arduino IDE (`File` → `Open`)
2. Click **Upload** (→ button)

The robot will start executing the uploaded sketch immediately after upload completes.

---

## My robot

![Dobby 1](images/dobby1.jpg) | ![Dobby 2](images/dobby2.jpg) | ![Dobby 3](images/dobby3.jpg) 