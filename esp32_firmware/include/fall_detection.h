#ifndef FALL_DETECTION_H
#define FALL_DETECTION_H

#include "imu_sensor.h"

enum FallState {
    IDLE,
    IMPACT_DETECTED,
    STILLNESS_CHECK,
    FALL_CONFIRMED,
    CALIBRATING
};

class FallDetector {
private:
    FallState currentState = IDLE;
    unsigned long impactTime = 0;
    unsigned long stillnessTime = 0;
    float calibrationAccelX = 0.0f;
    float calibrationAccelY = 0.0f;
    float calibrationAccelZ = 0.0f;
    float uprightX = 0.0f;
    float uprightY = 0.0f;
    float uprightZ = 0.0f;
    uint16_t calibrationSampleCount = 0;
    bool postureCalibrated = false;
    bool calibrationMessageLogged = false;

    bool isLegNearGround(const IMUData& data, float& angleDegrees) const;

public:
    FallState update(const IMUData& data, unsigned long currentTime);
    bool getLegGroundAngleDegrees(
        const IMUData& data, float& angleDegrees) const;
    void reset();
};

#endif