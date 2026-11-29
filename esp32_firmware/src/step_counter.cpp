#include "config.h"
#include "step_counter.h"

#include <math.h>

bool StepCounter::processSample(const IMUData& data, unsigned long currentTime) {
    if (!data.valid || !countingEnabled) {
        return false;
    }

    recentAccelMagnitude[activityWindowIndex] = data.accel_mag;
    const float gyroMagnitude =
        sqrtf(data.gx * data.gx + data.gy * data.gy + data.gz * data.gz);
    recentGyroMagnitude[activityWindowIndex] = gyroMagnitude;
    activityWindowIndex = (activityWindowIndex + 1) % ACTIVITY_WINDOW_SIZE;
    if (activityWindowCount < ACTIVITY_WINDOW_SIZE) {
        activityWindowCount++;
    }

    if (isLikelyNoise()) {
        if (noiseConfirmedSince == 0) {
            noiseConfirmedSince = currentTime;
        } else if (currentTime - noiseConfirmedSince >= 600UL) {
            wasAboveThreshold = false;
            baseline += STEP_BASELINE_ALPHA * (data.accel_mag - baseline);
            return false;
        }
    } else {
        noiseConfirmedSince = 0;
    }

    if (!baselineInitialized) {
        baseline = data.accel_mag;
        baselineInitialized = true;
        return false;
    }

    const float dynamicAcceleration = data.accel_mag - baseline;
    const bool aboveThreshold = dynamicAcceleration >= STEP_DYNAMIC_THRESHOLD;
    bool isStep = false;

    if (aboveThreshold && !wasAboveThreshold &&
        currentTime - last_step_time >= MIN_STEP_INTERVAL) {
        step_count++;
        if (hasPreviousStep) {
            recentIntervals[nextIntervalIndex] =
                static_cast<uint32_t>(currentTime - last_step_time);
            nextIntervalIndex =
                (nextIntervalIndex + 1) % MAX_RECENT_INTERVALS;
            if (recentIntervalCount < MAX_RECENT_INTERVALS) {
                recentIntervalCount++;
            }
        }
        last_step_time = currentTime;
        hasPreviousStep = true;
        isStep = true;
    }

    wasAboveThreshold = aboveThreshold;
    baseline += STEP_BASELINE_ALPHA * (data.accel_mag - baseline);
    return isStep;
}

void StepCounter::setCountingEnabled(bool enabled)
{
    if (countingEnabled == enabled) {
        return;
    }

    const uint32_t currentStepCount = step_count;
    countingEnabled = enabled;
    reset();
    step_count = currentStepCount;
}

bool StepCounter::isLikelyNoise() const
{
    if (activityWindowCount < ACTIVITY_WINDOW_SIZE) {
        return false;
    }

    float gyroValues[ACTIVITY_WINDOW_SIZE];
    float accelValues[ACTIVITY_WINDOW_SIZE];

    for (uint8_t i = 0; i < ACTIVITY_WINDOW_SIZE; i++) {
        gyroValues[i] = recentGyroMagnitude[i];
        accelValues[i] = recentAccelMagnitude[i];
    }

    for (uint8_t i = 0; i < ACTIVITY_WINDOW_SIZE - 1; i++) {
        for (uint8_t j = i + 1; j < ACTIVITY_WINDOW_SIZE; j++) {
            if (gyroValues[j] < gyroValues[i]) {
                const float swap = gyroValues[i];
                gyroValues[i] = gyroValues[j];
                gyroValues[j] = swap;
            }
        }
    }

    const float medianGyro =
        (gyroValues[ACTIVITY_WINDOW_SIZE / 2 - 1] +
         gyroValues[ACTIVITY_WINDOW_SIZE / 2]) / 2.0f;

    float accelMin = accelValues[0];
    float accelMax = accelValues[0];
    for (uint8_t i = 1; i < ACTIVITY_WINDOW_SIZE; i++) {
        if (accelValues[i] < accelMin) accelMin = accelValues[i];
        if (accelValues[i] > accelMax) accelMax = accelValues[i];
    }

    return medianGyro > 160.0f || (accelMax - accelMin) > 1.80f;
}

uint8_t StepCounter::getRecentStepIntervals(
    uint32_t* intervals, uint8_t maxIntervals) const {
    const uint8_t count =
        recentIntervalCount < maxIntervals ? recentIntervalCount : maxIntervals;
    const uint8_t firstIndex =
        (nextIntervalIndex + MAX_RECENT_INTERVALS - recentIntervalCount) %
        MAX_RECENT_INTERVALS;
    const uint8_t skippedIntervals = recentIntervalCount - count;

    for (uint8_t i = 0; i < count; i++) {
        intervals[i] =
            recentIntervals[(firstIndex + skippedIntervals + i) %
                            MAX_RECENT_INTERVALS];
    }
    return count;
}

void StepCounter::reset() {
    step_count = 0;
    baseline = 1.0f;
    baselineInitialized = false;
    wasAboveThreshold = false;
    hasPreviousStep = false;
    last_step_time = 0;
    for (uint8_t i = 0; i < MAX_RECENT_INTERVALS; i++) {
        recentIntervals[i] = 0;
    }
    recentIntervalCount = 0;
    nextIntervalIndex = 0;
    activityWindowIndex = 0;
    activityWindowCount = 0;
    noiseConfirmedSince = 0;
    for (uint8_t i = 0; i < ACTIVITY_WINDOW_SIZE; i++) {
        recentAccelMagnitude[i] = 0.0f;
        recentGyroMagnitude[i] = 0.0f;
    }
}