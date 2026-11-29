#include "fall_detection.h"
#include "config.h"

#include <assert.h>
#include <math.h>
#include <stddef.h>

TestSerial Serial;
TestWire Wire;

namespace {
IMUData sample(float ax, float ay, float az)
{
    IMUData data;
    data.ax = ax;
    data.ay = ay;
    data.az = az;
    data.accel_mag = sqrtf(ax * ax + ay * ay + az * az);
    data.valid = true;
    return data;
}

void calibrateUpright(FallDetector& detector)
{
    const IMUData upright = sample(0.0f, 0.0f, 1.0f);
    for (uint16_t i = 0; i < FALL_CALIBRATION_SAMPLES; i++) {
        const FallState state = detector.update(
            upright, (i + 1) * SAMPLE_INTERVAL_MS);
        assert(state == (i + 1 == FALL_CALIBRATION_SAMPLES ? IDLE : CALIBRATING));
    }
}

void testCalibrationAndHorizontalLegAreRequired()
{
    FallDetector detector;
    float angleDegrees = 0.0f;
    const IMUData upright = sample(0.0f, 0.0f, 1.0f);
    const IMUData horizontal = sample(1.0f, 0.0f, 0.0f);
    IMUData invalid;

    assert(detector.update(invalid, 0) == CALIBRATING);
    assert(!detector.getLegGroundAngleDegrees(upright, angleDegrees));
    calibrateUpright(detector);
    assert(detector.getLegGroundAngleDegrees(horizontal, angleDegrees));
    assert(angleDegrees < 1.0f);
    assert(detector.getLegGroundAngleDegrees(upright, angleDegrees));
    assert(angleDegrees > 89.0f);

    assert(detector.update(sample(0.0f, 0.0f, 2.4f), 2050) == IDLE);
    assert(detector.update(sample(0.0f, 0.0f, 2.6f), 2100) ==
           IMPACT_DETECTED);
    assert(detector.update(upright, 2400) == IMPACT_DETECTED);
    assert(detector.update(upright, 4601) == IDLE);
}

void testHorizontalStillnessAfterImpactConfirms()
{
    FallDetector detector;
    const IMUData horizontal = sample(1.0f, 0.0f, 0.0f);

    calibrateUpright(detector);
    assert(detector.update(sample(0.0f, 0.0f, 2.6f), 2100) ==
           IMPACT_DETECTED);
    assert(detector.update(horizontal, 2400) == STILLNESS_CHECK);
    assert(detector.update(horizontal, 7400) == FALL_CONFIRMED);
}

void testMovementRestartsStillnessWindow()
{
    FallDetector detector;
    const IMUData horizontal = sample(1.0f, 0.0f, 0.0f);
    const IMUData moving = sample(0.0f, 0.0f, 1.4f);

    calibrateUpright(detector);
    assert(detector.update(sample(0.0f, 0.0f, 2.6f), 2100) ==
           IMPACT_DETECTED);
    assert(detector.update(horizontal, 2400) == STILLNESS_CHECK);
    assert(detector.update(moving, 3400) == IMPACT_DETECTED);
    assert(detector.update(horizontal, 3700) == STILLNESS_CHECK);
    assert(detector.update(horizontal, 8699) == STILLNESS_CHECK);
    assert(detector.update(horizontal, 8700) == FALL_CONFIRMED);
}
}

int main()
{
    testCalibrationAndHorizontalLegAreRequired();
    testHorizontalStillnessAfterImpactConfirms();
    testMovementRestartsStillnessWindow();
    return 0;
}
