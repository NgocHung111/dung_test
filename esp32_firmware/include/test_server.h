#ifndef TEST_SERVER_H
#define TEST_SERVER_H

#include "fall_detection.h"
#include "imu_sensor.h"
#include <Arduino.h>
#include <FS.h>
#include <WebServer.h>

class TestServer {
public:
    bool begin();
    void handleClient();
    void logSample(const IMUData& data, bool stepDetected, uint32_t stepCount,
                   FallState fallState, bool angleValid,
                   float legGroundAngleDegrees);
    bool takeResetRequest();
    bool isTestActive() const { return testActive; }
    String getTestId() const { return testId; }
    bool startTest(const String& testId);
    void stopTest();
    void setCountingEnabled(bool enabled);
    bool isCountingEnabled() const { return countingEnabled; }

private:
    void registerRoutes();
    void handleRoot();
    void handleStatus();
    void handleStart();
    void handleStop();
    void handleDownload();
    void handleClear();
    void handleMode();
    void sendStatus(int statusCode = 200);
    const char* fallStateName(FallState state) const;

    WebServer server{80};
    File logFile;
    String testId;
    bool testActive = false;
    bool resetRequested = false;
    bool serverStarted = false;
    bool countingEnabled = true;
    bool mountAttempted = false;
    bool filesystemReady = false;
    uint32_t loggedSamples = 0;
    uint32_t currentSteps = 0;
};

#endif
