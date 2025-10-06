#include "IRArray16.h"

IRArray16::IRArray16(uint8_t s0, uint8_t s1, uint8_t s2, uint8_t s3, uint8_t out) {
    setMuxPins(s0, s1, s2, s3);
    setOutputPin(out);
    resetCalibration();
}

void IRArray16::setMuxPins(uint8_t s0, uint8_t s1, uint8_t s2, uint8_t s3) {
    _muxPins[0] = s0; _muxPins[1] = s1; _muxPins[2] = s2; _muxPins[3] = s3;
    for (uint8_t i = 0; i < 4; i++) pinMode(_muxPins[i], OUTPUT);
}

void IRArray16::setOutputPin(uint8_t pin) {
    _outputPin = pin;
    pinMode(_outputPin, INPUT);
}

void IRArray16::setSamplesPerSensor(uint8_t samples) {
    _samplesPerSensor = constrain(samples, 1, 32);
}

void IRArray16::setDigitalThreshold(uint16_t threshold) {
    _digitalThreshold = threshold;
}

void IRArray16::enableMedianFilter(bool enable) {
    _useMedian = enable;
}

inline void IRArray16::selectMuxChannel(uint8_t ch) {
#if defined(__IMXRT1062__)
    digitalWriteFast(_muxPins[0], (ch >> 0) & 1);
    digitalWriteFast(_muxPins[1], (ch >> 1) & 1);
    digitalWriteFast(_muxPins[2], (ch >> 2) & 1);
    digitalWriteFast(_muxPins[3], (ch >> 3) & 1);
#else
    for (uint8_t i = 0; i < 4; i++)
        digitalWrite(_muxPins[i], (ch >> i) & 1);
#endif
}

uint16_t IRArray16::medianOfSamples(uint16_t *arr, uint8_t n) {
    for (uint8_t i = 1; i < n; i++) {
        uint16_t key = arr[i];
        int j = i - 1;
        while (j >= 0 && arr[j] > key) {
            arr[j + 1] = arr[j];
            j--;
        }
        arr[j + 1] = key;
    }
    return arr[n / 2];
}

uint16_t IRArray16::readSingleSensor() {
    return analogRead(_outputPin);
}

void IRArray16::readSensors() {
    for (uint8_t i = 0; i < 16; i++) {
        selectMuxChannel(i);
        delayMicroseconds(3);

        uint16_t samples[32];
        uint32_t total = 0;

        for (uint8_t s = 0; s < _samplesPerSensor; s++) {
            samples[s] = readSingleSensor();
            total += samples[s];
        }

        uint16_t value = _useMedian ? medianOfSamples(samples, _samplesPerSensor)
                                    : (total / _samplesPerSensor);

        _sensorValues[i] = value;

        uint16_t calVal = value;
        if (_calMax[i] > _calMin[i])
            calVal = constrain(map(value, _calMin[i], _calMax[i], 0, 1000), 0, 1000);

        _sensorDigital[i] = (calVal > _digitalThreshold) ? 1 : 0;
    }
}

void IRArray16::readDigitalSensors(uint16_t threshold) {
    _digitalThreshold = threshold;
    readSensors();
}

uint16_t IRArray16::getSensorValue(uint8_t index) const { return (index < 16) ? _sensorValues[index] : 0; }
uint8_t IRArray16::getSensorDigital(uint8_t index) const { return (index < 16) ? _sensorDigital[index] : 0; }

void IRArray16::calibrateWhiteLine() {
    readSensors();
    for (uint8_t i = 0; i < 16; i++)
        _calMax[i] = max(_calMax[i], _sensorValues[i]);
}

void IRArray16::calibrateBlackLine() {
    readSensors();
    for (uint8_t i = 0; i < 16; i++)
        _calMin[i] = min(_calMin[i], _sensorValues[i]);
}

void IRArray16::resetCalibration() {
    for (uint8_t i = 0; i < 16; i++) {
        _calMin[i] = 1023;
        _calMax[i] = 0;
    }
}

void IRArray16::saveCalibration() {
    int addr = 0;
    for (uint8_t i = 0; i < 16; i++) {
        EEPROM.put(addr, _calMin[i]); addr += 2;
        EEPROM.put(addr, _calMax[i]); addr += 2;
    }
}

void IRArray16::loadCalibration() {
    int addr = 0;
    for (uint8_t i = 0; i < 16; i++) {
        EEPROM.get(addr, _calMin[i]); addr += 2;
        EEPROM.get(addr, _calMax[i]); addr += 2;
    }
}

void IRArray16::autoCalibrate(uint16_t duration_ms) {
    uint32_t start = millis();
    while (millis() - start < duration_ms) {
        calibrateWhiteLine();
        calibrateBlackLine();
    }
}

void IRArray16::printCalibrationData() {
    Serial.println("Calibration Data:");
    for (uint8_t i = 0; i < 16; i++) {
        Serial.print(i); Serial.print(": Min="); Serial.print(_calMin[i]);
        Serial.print(" Max="); Serial.println(_calMax[i]);
    }
}

int IRArray16::getPosition() {
    long numerator = 0, denominator = 0;
    for (uint8_t i = 0; i < 16; i++) {
        uint16_t val = constrain(map(_sensorValues[i], _calMin[i], _calMax[i], 0, 1000), 0, 1000);
        numerator += (long)val * (i * 1000);
        denominator += val;
    }
    if (denominator == 0) return -1;
    return numerator / denominator;
}

float IRArray16::getLineOffsetMM() {
    int pos = getPosition();
    if (pos == -1) return 0;
    float center = 7.5f * 1000;
    return ((pos - center) / 1000.0f) * 8.0f;
}

int IRArray16::getLineError() {
    int pos = getPosition();
    if (pos == -1) return 0;
    return pos - 7500;
}

float IRArray16::getNormalizedError() {
    return getLineError() / 7500.0f;
}

bool IRArray16::isLineDetected() {
    for (uint8_t i = 0; i < 16; i++) if (_sensorDigital[i]) return true;
    return false;
}

bool IRArray16::isLineLost() { return !isLineDetected(); }

bool IRArray16::isIntersectionDetected() {
    uint8_t count = 0;
    for (uint8_t i = 0; i < 16; i++) if (_sensorDigital[i]) count++;
    return (count >= 12);
}

bool IRArray16::isTjunction() {
    bool left = false, right = false, center = false;
    for (uint8_t i = 0; i < 5; i++) if (_sensorDigital[i]) left = true;
    for (uint8_t i = 11; i < 16; i++) if (_sensorDigital[i]) right = true;
    for (uint8_t i = 6; i < 10; i++) if (_sensorDigital[i]) center = true;
    return (left && right && center);
}

bool IRArray16::isCrossIntersection() {
    uint8_t count = 0;
    for (uint8_t i = 0; i < 16; i++) if (_sensorDigital[i]) count++;
    return (count >= 14);
}

bool IRArray16::isDeadEnd() {
    uint8_t count = 0;
    for (uint8_t i = 0; i < 16; i++) if (_sensorDigital[i]) count++;
    return (count == 0);
}

bool IRArray16::detectLeftTurn() {
    for (uint8_t i = 0; i < 4; i++) if (_sensorDigital[i]) return true;
    return false;
}

bool IRArray16::detectRightTurn() {
    for (uint8_t i = 12; i < 16; i++) if (_sensorDigital[i]) return true;
    return false;
}

bool IRArray16::detectStraight() {
    for (uint8_t i = 6; i < 10; i++) if (_sensorDigital[i]) return true;
    return false;
}

uint8_t IRArray16::leftSideSensorCount() {
    uint8_t count = 0;
    for (uint8_t i = 0; i < 8; i++) if (_sensorDigital[i]) count++;
    return count;
}

uint8_t IRArray16::rightSideSensorCount() {
    uint8_t count = 0;
    for (uint8_t i = 8; i < 16; i++) if (_sensorDigital[i]) count++;
    return count;
}

void IRArray16::printRawData() {
    for (uint8_t i = 0; i < 16; i++) {
        Serial.print(_sensorValues[i]); Serial.print("\t");
    }
    Serial.println();
}

void IRArray16::printDigitalData() {
    for (uint8_t i = 0; i < 16; i++) {
        Serial.print(_sensorDigital[i]); Serial.print(" ");
    }
    Serial.println();
}

void IRArray16::printLinePattern() {
    for (uint8_t i = 0; i < 16; i++)
        Serial.print(_sensorDigital[i] ? "#" : ".");
    Serial.println();
}
