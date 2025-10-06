#include <IRArray16.h>

IRArray16 lineSensor(2, 3, 4, 5, A0);

void setup() {
  Serial.begin(115200);
  lineSensor.enableMedianFilter(true);
  lineSensor.autoCalibrate(2000);
  Serial.println("Calibration Complete");
}

void loop() {
  lineSensor.readSensors();

  if (lineSensor.isIntersectionDetected()) Serial.println("Intersection Detected");
  else if (lineSensor.isTjunction()) Serial.println("T-Junction Detected");
  else if (lineSensor.isDeadEnd()) Serial.println("Dead End Detected");
  else {
    int error = lineSensor.getLineError();
    Serial.print("Line Error: ");
    Serial.println(error);
  }

  delay(100);
}
