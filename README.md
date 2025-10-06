# IRArray16 Library

A robust, Teensy 4.1 compatible library for 16-channel IR sensor arrays (8mm pitch) using a multiplexer.

## ✨ Features
- Compatible with **Arduino** and **Teensy 4.1**
- Supports **analog + digital** readings
- **Median filtering** (toggleable)
- **Calibration** (save/load/auto)
- **Maze solver helpers**:
  - Intersection / T-junction / Dead-end detection
  - Left / Right turn detection
  - Line error for PID
  - Real-world line offset in millimeters
- Debug helpers for serial visualization

## 🧭 Typical Use
Perfect for **line following** and **line maze solving robots**.

## 🧰 Example
```cpp
#include <IRArray16.h>

IRArray16 lineSensor(2, 3, 4, 5, A0);

void setup() {
  Serial.begin(115200);
  lineSensor.enableMedianFilter(true);
  lineSensor.autoCalibrate(2000);
}

void loop() {
  lineSensor.readSensors();
  lineSensor.printLinePattern();

  if (lineSensor.isIntersectionDetected()) Serial.println("Intersection!");
  else if (lineSensor.isTjunction()) Serial.println("T-Junction!");
  else if (lineSensor.isDeadEnd()) Serial.println("Dead End!");
  else {
    Serial.print("Error: ");
    Serial.println(lineSensor.getLineError());
  }

  delay(100);
}
```

## 📦 Installation
1. Download `IRArray16.zip`
2. In Arduino IDE: **Sketch → Include Library → Add .ZIP Library...**
3. Select `IRArray16.zip`
4. Open examples: **File → Examples → IRArray16**

## 🧠 Notes
- Sensor pitch: **8mm**
- Recommended height above surface: **3–5 mm**
- Works with Pololu-style reflectance sensors or custom PCBs
