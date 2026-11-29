#include "config.h"
#include "fall_detection.h"

#include <math.h>

namespace {
constexpr float RADIANS_TO_DEGREES = 57.2957795f;

float gyroMagnitude(const IMUData& data)
{
    return sqrtf(data.gx * data.gx + data.gy * data.gy + data.gz * data.gz);
}

bool isStill(const IMUData& data)
{
    return data.accel_mag >= FALL_STILLNESS_ACCEL_MIN &&
           data.accel_mag <= FALL_STILLNESS_ACCEL_MAX &&
           gyroMagnitude(data) <= FALL_STILLNESS_GYRO_MAX;
}
}

FallState FallDetector::update(const IMUData& data, unsigned long currentTime) {
    if (!data.valid) {
        return postureCalibrated ? currentState : CALIBRATING;
    }

    if (!postureCalibrated) {
        if (!calibrationMessageLogged) {
            Serial.println(
                "[FALL] Stand upright and still for about 2 seconds to calibrate leg angle.");
            calibrationMessageLogged = true;
        }

        const bool calibrationSampleIsStable =
            data.accel_mag >= FALL_STILLNESS_ACCEL_MIN &&
            data.accel_mag <= FALL_STILLNESS_ACCEL_MAX &&
            gyroMagnitude(data) <= FALL_CALIBRATION_GYRO_MAX_DPS;
        if (!calibrationSampleIsStable) {
            calibrationAccelX = 0.0f;
            calibrationAccelY = 0.0f;
            calibrationAccelZ = 0.0f;
            calibrationSampleCount = 0;
            return CALIBRATING;
        }

        calibrationAccelX += data.ax;
        calibrationAccelY += data.ay;
        calibrationAccelZ += data.az;
        calibrationSampleCount++;
        if (calibrationSampleCount < FALL_CALIBRATION_SAMPLES) {
            return CALIBRATING;
        }

        const float meanX = calibrationAccelX / calibrationSampleCount;
        const float meanY = calibrationAccelY / calibrationSampleCount;
        const float meanZ = calibrationAccelZ / calibrationSampleCount;
        const float meanMagnitude =
            sqrtf(meanX * meanX + meanY * meanY + meanZ * meanZ);
        if (meanMagnitude <= 0.0f) {
            calibrationAccelX = 0.0f;
            calibrationAccelY = 0.0f;
            calibrationAccelZ = 0.0f;
            calibrationSampleCount = 0;
            return CALIBRATING;
        }

        uprightX = meanX / meanMagnitude;
        uprightY = meanY / meanMagnitude;
        uprightZ = meanZ / meanMagnitude;
        postureCalibrated = true;
        currentState = IDLE;
        Serial.println(
            "[FALL] Upright leg-angle calibration complete; fall detection enabled.");
        return currentState;
    }

    switch (currentState) {
        case IDLE:
            if (data.accel_mag > ACCEL_THRESHOLD_HIGH) {
                Serial.printf(
                    "[FALL] NORMAL -> IMPACT: accel_mag=%.2f g vuot nguong %.2f g.\n",
                    data.accel_mag, ACCEL_THRESHOLD_HIGH);
                currentState = IMPACT_DETECTED;
                impactTime = currentTime;
            }
            break;

        case IMPACT_DETECTED:
            if (currentTime - impactTime > FALL_IMPACT_SETTLE_MAX_MS) {
                Serial.printf(
                    "[FALL] IMPACT -> NORMAL: het cua so cho; accel_mag=%.2f g.\n",
                    data.accel_mag);
                reset();
            } else if (currentTime - impactTime >= FALL_IMPACT_SETTLE_MIN_MS &&
                       isStill(data)) {
                float legAngleDegrees = 0.0f;
                if (isLegNearGround(data, legAngleDegrees)) {
                    Serial.printf(
                        "[FALL] IMPACT -> STILLNESS: leg angle %.1f deg <= %.1f deg; "
                        "starting 5-second stillness check.\n",
                        legAngleDegrees,
                        FALL_LEG_GROUND_MAX_ANGLE_DEG);
                    currentState = STILLNESS_CHECK;
                    stillnessTime = currentTime;
                }
            }
            break;

        case STILLNESS_CHECK:
            if (!isStill(data)) {
                Serial.printf(
                    "[FALL] STILLNESS -> IMPACT: chuyen dong tro lai; "
                    "accel_mag=%.2f g, gyroMagnitude=%.2f dps.\n",
                    data.accel_mag, gyroMagnitude(data));
                currentState = IMPACT_DETECTED;
            } else {
                float legAngleDegrees = 0.0f;
                if (!isLegNearGround(data, legAngleDegrees)) {
                    Serial.printf(
                        "[FALL] STILLNESS -> IMPACT: leg angle %.1f deg is above "
                        "%.1f deg; restarting posture check.\n",
                        legAngleDegrees,
                        FALL_LEG_GROUND_MAX_ANGLE_DEG);
                    currentState = IMPACT_DETECTED;
                    break;
                }

                if (currentTime - stillnessTime < FALL_STILLNESS_DURATION_MS) {
                    break;
                }

                Serial.printf(
                    "[FALL] STILLNESS -> FALL_CONFIRMED: leg angle %.1f deg; "
                    "still for %lu ms; "
                    "accel_mag=%.2f g, gyroMagnitude=%.2f dps.\n",
                    legAngleDegrees,
                    static_cast<unsigned long>(FALL_STILLNESS_DURATION_MS),
                    data.accel_mag, gyroMagnitude(data));
                currentState = FALL_CONFIRMED;
            }
            break;

        case FALL_CONFIRMED:
            break;

        case CALIBRATING:
            break;
    }
    return currentState;
}

bool FallDetector::isLegNearGround(
    const IMUData& data, float& angleDegrees) const
{
    if (data.accel_mag <= 0.0f) {
        return false;
    }

    const float verticalGravityComponent = fabsf(
        (data.ax * uprightX + data.ay * uprightY + data.az * uprightZ) /
        data.accel_mag);
    const float clampedComponent =
        verticalGravityComponent > 1.0f ? 1.0f : verticalGravityComponent;
    angleDegrees = asinf(clampedComponent) * RADIANS_TO_DEGREES;
    return angleDegrees <= FALL_LEG_GROUND_MAX_ANGLE_DEG;
}

bool FallDetector::getLegGroundAngleDegrees(
    const IMUData& data, float& angleDegrees) const
{
    if (!postureCalibrated || !data.valid || data.accel_mag <= 0.0f) {
        return false;
    }

    isLegNearGround(data, angleDegrees);
    return true;
}

void FallDetector::reset()
{
    currentState = IDLE;
    impactTime = 0;
    stillnessTime = 0;
}