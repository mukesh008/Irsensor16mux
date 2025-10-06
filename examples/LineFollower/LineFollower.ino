#include <IRArray16.h>

IRArray16 lineSensor(2, 3, 4, 5, A0);

void setup() {
  Serial.begin(115200);
  lineSensor.setSamplesPerSensor(5);
  lineSensor.enableMedianFilter(true);
  lineSensor.setDigitalThreshold(600);
  lineSensor.autoCalibrate(2000);
}

void loop() {
  lineSensor.readSensors();
  int pos = lineSensor.getPosition();
  Serial.print("Position: ");
  Serial.println(pos);
  lineSensor.printLinePattern();
  delay(100);
}
