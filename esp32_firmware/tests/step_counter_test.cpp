#include "step_counter.h"

#include <assert.h>

namespace {
IMUData sample(float accelerationMagnitude)
{
    IMUData data;
    data.az = accelerationMagnitude;
    data.accel_mag = accelerationMagnitude;
    data.valid = true;
    return data;
}

void testPauseStopsCountingAndResumePreservesCount()
{
    StepCounter counter;
    assert(!counter.processSample(sample(1.0f), 1000));
    assert(counter.processSample(sample(1.3f), 1600));
    assert(counter.getStepCount() == 1);

    counter.setCountingEnabled(false);
    assert(!counter.processSample(sample(1.6f), 2200));
    assert(counter.getStepCount() == 1);

    counter.setCountingEnabled(true);
    assert(!counter.processSample(sample(1.0f), 3000));
    assert(counter.processSample(sample(1.4f), 3600));
    assert(counter.getStepCount() == 2);
}
}

int main()
{
    testPauseStopsCountingAndResumePreservesCount();
    return 0;
}
