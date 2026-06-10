# Embedded-gaming-console-
Portable cognitive game console built with Arduino Nano ESP32, featuring 5 games, biometric sensors and a custom Hall-effect analog button.

# NOVA Console — ifmLabz 2026

A handmade portable cognitive game console designed to train memory, 
attention, reaction time and coordination. Built from scratch with a 
3D printed case, real biometric sensors and a custom analog input.

---

## Hardware Components

- **Arduino Nano ESP32** — main microcontroller
- **ST7735 LCD (128×96px)** — color display via SPI
- **MAX30105** — optical heart rate sensor
- **BME280** — temperature, humidity and pressure sensor
- **RTC DS1307** — real-time clock module
- **Hall Effect Sensor (A3)** — custom analog button built with 
  a sponge and a small magnet for pressure-sensitive control
- **Analog Joystick** — menu navigation and in-game control
- **4 Push Buttons (SW1–SW4)** — game input
- **Passive Buzzer** — audio feedback
- **PCA9557** — I2C GPIO expander for LEDs
- **3D Printed Case** — pale pink ergonomic shell

---

## Games

### 1. Binary Game
Convert decimal numbers to binary by pressing SW2 (bit 0) 
and SW3 (bit 1). Progressive levels from 4-bit to 5-bit numbers. 
Trains mathematical thinking and reaction under pressure.

### 2. Memory Path
The console displays a sequence of arrows for 3 seconds, 
then hides them. Reproduce the sequence using the joystick. 
Path length increases with each level (3 to 12 arrows). 
Trains short-term visual memory.

### 3. Color Game
A Stroop effect challenge — a color name is displayed in a 
different color on a colored background. Choose the written 
color, not the text color. Time limit decreases per level. 
Trains attention and cognitive flexibility.

### 4. Magnetic Maze
Guide a ball through a sinusoidal tunnel using the Hall effect 
sensor. Press the custom magnetic button to move the ball up; 
release to let it fall. Trains fine motor coordination and precision.

### 5. Catch the Star
Catch falling stars with a paddle controlled by the joystick. 
Speed increases progressively. Trains reaction time and 
hand-eye coordination.

---

## Health Monitor

A dedicated screen displaying real-time biometric and 
environmental data:
- **Time & Date** — from RTC DS1307
- **Temperature** — from BME280
- **Humidity** — from BME280  
- **Atmospheric Pressure** — from BME280
- **Heart Rate (BPM)** — from MAX30105
- **Stress Warning** — automatic popup when BPM exceeds 100

---

## Architecture

- **Cooperative scheduler** — three periodic tasks (10ms, 5ms, 1s) 
  without using delay()
- **Hardware interrupts** — buttons handled via ISR with debounce
- **State machines** — each game has clearly defined states 
  and transitions
- **Partial screen updates** — only changed regions are redrawn 
  to avoid flickering
- **Exponential smoothing** — applied to Hall sensor readings 
  for fluid ball movement

---

