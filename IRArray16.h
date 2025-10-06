#ifndef IRARRAY16_H
#define IRARRAY16_H

#include <Arduino.h>
#include <EEPROM.h>

class IRArray16 {
public:
    IRArray16(uint8_t muxS0, uint8_t muxS1, uint8_t muxS2, uint8_t muxS3, uint8_t outputPin);

    void setSamplesPerSensor(uint8_t samples);
    void setDigitalThreshold(uint16_t threshold);
    void setMuxPins(uint8_t s0, uint8_t s1, uint8_t s2, uint8_t s3);
    void setOutputPin(uint8_t pin);
    void enableMedianFilter(bool enable);

    void readSensors();
    void readDigitalSensors(uint16_t threshold = 500);
    uint16_t getSensorValue(uint8_t index) const;
    uint8_t getSensorDigital(uint8_t index) const;

    void calibrateWhiteLine();
    void calibrateBlackLine();
    void resetCalibration();
    void saveCalibration();
    void loadCalibration();
    void autoCalibrate(uint16_t duration_ms);
    void printCalibrationData();

    int getPosition();
    float getLineOffsetMM();
    int getLineError();
    float getNormalizedError();
    uint8_t leftSideSensorCount();
    uint8_t rightSideSensorCount();

    bool isLineDetected();
    bool isLineLost();
    bool isIntersectionDetected();
    bool isTjunction();
    bool isCrossIntersection();
    bool isDeadEnd();
    bool detectLeftTurn();
    bool detectRightTurn();
    bool detectStraight();

    void printRawData();
    void printDigitalData();
    void printLinePattern();

private:
    void selectMuxChannel(uint8_t ch);
    uint16_t readSingleSensor();
    uint16_t medianOfSamples(uint16_t *arr, uint8_t n);

    uint8_t  _muxPins[4];
    uint8_t  _outputPin;
    uint8_t  _samplesPerSensor = 4;
    uint16_t _digitalThreshold = 500;
    bool     _useMedian = false;

    uint16_t _sensorValues[16];
    uint8_t  _sensorDigital[16];
    uint16_t _calMin[16];
    uint16_t _calMax[16];
};

#endif
