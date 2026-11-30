#include "config.h"
#include "test_server.h"

#include <ArduinoJson.h>
#include <LittleFS.h>
#include <WiFi.h>

namespace {
constexpr char LOG_PATH[] = "/imu_test.csv";
constexpr size_t MAX_LOG_BYTES = 280000;
constexpr char TEST_PAGE[] PROGMEM = R"rawliteral(
<!doctype html><html lang="vi"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>GaitWatch | Kiểm thử</title>
<style>
body{font-family:Arial,sans-serif;max-width:680px;margin:24px auto;padding:0 16px;color:#1d2738;background:#f5f7fb}
.card{background:#fff;border:1px solid #e5eaf2;border-radius:14px;padding:20px;box-shadow:0 5px 20px #263b6610}
h1{margin-top:0;font-size:25px}.grid{display:grid;grid-template-columns:1fr 1fr;gap:12px}
label{display:block;color:#637087;font-size:13px;margin:14px 0 6px}
select,button{width:100%;min-height:44px;border:1px solid #dbe3ef;border-radius:8px;padding:9px;font:inherit;background:#fff}
button{cursor:pointer;background:#5278f4;color:#fff;border:0;font-weight:700}button.secondary{background:#64748b}button.danger{background:#d9534f}
.metric{font-size:30px;font-weight:800;margin:6px 0}.muted{color:#7f8ba0;font-size:13px}
.status{margin:14px 0;padding:11px;border-radius:8px;background:#f1f5ff;color:#425b9d}.error{background:#fff0f0;color:#a33}
a{display:block;text-align:center;margin-top:16px;color:#4268de}
@media(max-width:500px){.grid{grid-template-columns:1fr}}
</style></head><body><section class="card">
<h1>Kiểm thử GaitWatch</h1><p class="muted" id="ip"></p>
<p class="muted">CSV có cột leg_ground_angle_deg sau khi hiệu chuẩn đứng thẳng; cột sẽ để trống trước khi hiệu chuẩn hoàn tất.</p>
<div class="grid"><div><div class="muted">Số bước</div><div class="metric" id="steps">0</div></div>
<div><div class="muted">Trạng thái</div><div class="metric" id="state">Sẵn sàng</div></div></div>
<label for="test">Bài kiểm tra</label><select id="test">
<option value="WALK_10_RIGHT_NORMAL_START_RIGHT">Đi 10 bước — chân phải bước đầu — tốc độ bình thường</option>
<option value="WALK_20_RIGHT_NORMAL_START_RIGHT">Đi 20 bước — chân phải bước đầu — tốc độ bình thường</option>
<option value="WALK_50_RIGHT_NORMAL_START_RIGHT">Đi 50 bước — chân phải bước đầu — tốc độ bình thường</option>
<option value="STANDING_SHAKE_RIGHT_NORMAL">Đứng rung chân phải — rung bình thường</option>
<option value="SITTING_SHAKE_RIGHT_NORMAL">Ngồi rung chân phải — rung bình thường</option>
<option value="SITTING_SHAKE_RIGHT_CROSSED_NORMAL">Ngồi gác chân rồi rung chân phải — rung bình thường</option>
<option value="LEG_SWING_RIGHT_NORMAL">Vung/vơ chân phải — bình thường</option>
<option value="SITTING_STILL_RIGHT">Ngồi yên không rung — chân phải</option>
<option value="STANDING">Đứng yên</option>
<option value="SITTING">Ngồi xuống/đứng lên</option>
<option value="LYING">Nằm xuống/ngồi dậy</option>
<option value="FALL_TEST">Mô phỏng té có an toàn</option></select>
<div class="grid" style="margin-top:14px"><button id="start">Bắt đầu</button>
<button id="stop" class="secondary">Dừng</button></div>
<label>Chế độ đếm trong lúc test</label>
<div class="grid"><button id="walkingMode">Đang đi bộ</button>
<button id="pauseMode" class="secondary">Rung/ngồi — tạm dừng</button></div>
<div class="grid" style="margin-top:12px"><button id="clear" class="danger">Xóa log</button>
<a href="/api/test/download" target="_blank">Tải CSV</a></div>
<div class="status" id="message">Chưa bắt đầu bài test.</div></section>
<script>
const $=id=>document.getElementById(id);
function message(text,error){$('message').textContent=text;$('message').className=error?'status error':'status'}
async function call(path){const r=await fetch(path,{cache:'no-store'});if(!r.ok)throw Error(await r.text());return r.json()}
async function refresh(){try{const s=await call('/api/test/status');$('steps').textContent=s.steps;
$('state').textContent=s.active?'Đang ghi':'Sẵn sàng';$('ip').textContent='IP: '+s.ip+(s.test_id?' · '+s.test_id:'')}
catch(e){message(e.message,true)}} 
$('start').onclick=async()=>{try{const id=$('test').value;await call('/api/test/start?id='+encodeURIComponent(id));
message('Đang ghi '+id+'. Hãy thực hiện bài test.');refresh()}catch(e){message(e.message,true)}};
$('stop').onclick=async()=>{try{await call('/api/test/stop');message('Đã dừng và đóng file log.');refresh()}catch(e){message(e.message,true)}};
$('walkingMode').onclick=async()=>{try{await call('/api/test/mode?value=walk');message('Chế độ đếm: đang đi bộ.')}catch(e){message(e.message,true)}};
$('pauseMode').onclick=async()=>{try{await call('/api/test/mode?value=pause');message('Đã tạm dừng đếm: rung/ngồi.')}catch(e){message(e.message,true)}};
$('clear').onclick=async()=>{if(!confirm('Xóa file log hiện tại?'))return;try{await call('/api/test/clear');message('Đã xóa log.')}catch(e){message(e.message,true)}};
setInterval(refresh,1000);refresh();
</script></body></html>
)rawliteral";
}

bool TestServer::begin()
{
    if (serverStarted) {
        return true;
    }
    if (!mountAttempted) {
        mountAttempted = true;
        filesystemReady = LittleFS.begin(true);
        if (!filesystemReady) {
            Serial.println("[TEST] Could not mount LittleFS.");
            return false;
        }
    } else if (!filesystemReady) {
        return false;
    }
    registerRoutes();
    server.begin();
    serverStarted = true;
    Serial.printf("[TEST] Web test server: http://%s/\n",
                  WiFi.localIP().toString().c_str());
    return true;
}

void TestServer::registerRoutes()
{
    server.on("/", HTTP_GET, [this]() { handleRoot(); });
    server.on("/api/test/status", HTTP_GET, [this]() { handleStatus(); });
    server.on("/api/test/start", HTTP_GET, [this]() { handleStart(); });
    server.on("/api/test/stop", HTTP_GET, [this]() { handleStop(); });
    server.on("/api/test/download", HTTP_GET, [this]() { handleDownload(); });
    server.on("/api/test/clear", HTTP_GET, [this]() { handleClear(); });
    server.on("/api/test/mode", HTTP_GET, [this]() { handleMode(); });
    server.onNotFound([this]() { server.send(404, "text/plain", "Not found"); });
}

void TestServer::handleClient()
{
    if (WiFi.status() == WL_CONNECTED) {
        server.handleClient();
    }
}

void TestServer::handleRoot()
{
    server.send_P(200, "text/html; charset=utf-8", TEST_PAGE);
}

void TestServer::sendStatus(int statusCode)
{
    JsonDocument document;
    document["active"] = testActive;
    document["test_id"] = testId;
    document["samples"] = loggedSamples;
    document["steps"] = currentSteps;
    document["counting"] = countingEnabled;
    document["ip"] = WiFi.localIP().toString();
    String body;
    serializeJson(document, body);
    server.send(statusCode, "application/json", body);
}

void TestServer::handleStatus()
{
    sendStatus();
}

bool TestServer::startTest(const String& requestedTestId)
{
    if (testActive) {
        return false;
    }
    if (requestedTestId.isEmpty() || requestedTestId.length() > 32) {
        return false;
    }
    if (LittleFS.exists(LOG_PATH)) {
        LittleFS.remove(LOG_PATH);
    }
    logFile = LittleFS.open(LOG_PATH, FILE_WRITE);
    if (!logFile) {
        return false;
    }
    logFile.println("test_id,timestamp_ms,ax,ay,az,gx,gy,gz,accel_mag,leg_ground_angle_deg,step_event,step_count,fall_state,ankle_side,speed,starting_foot,expected_steps");
    logFile.flush();
    testId = requestedTestId;
    loggedSamples = 0;
    currentSteps = 0;
    resetRequested = true;
    countingEnabled = true;
    testActive = true;
    return true;
}

void TestServer::stopTest()
{
    if (logFile) {
        logFile.flush();
        logFile.close();
    }
    testActive = false;
}

void TestServer::handleStart()
{
    if (!server.hasArg("id") || !startTest(server.arg("id"))) {
        server.send(409, "application/json",
                    "{\"error\":\"Không thể bắt đầu; hãy dừng test trước và kiểm tra bộ nhớ.\"}");
        return;
    }
    sendStatus();
}

void TestServer::handleStop()
{
    stopTest();
    sendStatus();
}

void TestServer::handleDownload()
{
    if (testActive) {
        server.send(409, "text/plain", "Hãy dừng bài test trước khi tải log.");
        return;
    }
    if (!LittleFS.exists(LOG_PATH)) {
        server.send(404, "text/plain", "Chưa có file log.");
        return;
    }
    File file = LittleFS.open(LOG_PATH, FILE_READ);
    server.sendHeader("Content-Disposition", "attachment; filename=imu_test.csv");
    server.streamFile(file, "text/csv");
    file.close();
}

void TestServer::setCountingEnabled(bool enabled)
{
    countingEnabled = enabled;
}

void TestServer::handleMode()
{
    if (!server.hasArg("value") ||
        (server.arg("value") != "walk" && server.arg("value") != "pause")) {
        server.send(400, "application/json",
                    "{\"error\":\"Mode must be walk or pause.\"}");
        return;
    }
    countingEnabled = server.arg("value") == "walk";
    sendStatus();
}

void TestServer::handleClear()
{
    stopTest();
    if (LittleFS.exists(LOG_PATH)) {
        LittleFS.remove(LOG_PATH);
    }
    testId = "";
    loggedSamples = 0;
    currentSteps = 0;
    sendStatus();
}

bool TestServer::takeResetRequest()
{
    const bool requested = resetRequested;
    resetRequested = false;
    return requested;
}

const char* TestServer::fallStateName(FallState state) const
{
    switch (state) {
        case IDLE: return "IDLE";
        case IMPACT_DETECTED: return "IMPACT_DETECTED";
        case STILLNESS_CHECK: return "STILLNESS_CHECK";
        case FALL_CONFIRMED: return "FALL_CONFIRMED";
        case CALIBRATING: return "CALIBRATING";
    }
    return "UNKNOWN";
}

void TestServer::logSample(const IMUData& data, bool stepDetected,
                           uint32_t stepCount, FallState fallState,
                           bool angleValid, float legGroundAngleDegrees)
{
    if (!testActive || !logFile || !data.valid) {
        return;
    }
    currentSteps = stepCount;
    if (logFile.size() >= MAX_LOG_BYTES) {
        stopTest();
        Serial.println("[TEST] Log reached its size limit; test stopped.");
        return;
    }
    const uint16_t expectedSteps =
        testId.startsWith("WALK_10") ? 10U :
        testId.startsWith("WALK_20") ? 20U :
        testId.startsWith("WALK_50") ? 50U : 0U;
    const char* startingFoot =
        testId.indexOf("RIGHT") >= 0 ? "RIGHT" : "N/A";
    logFile.printf("%s,%lu,%.6f,%.6f,%.6f,%.3f,%.3f,%.3f,%.6f,",
                   testId.c_str(), millis(), data.ax, data.ay, data.az,
                   data.gx, data.gy, data.gz, data.accel_mag);
    if (angleValid) {
        logFile.printf("%.2f", legGroundAngleDegrees);
    }
    logFile.printf(",%u,%lu,%s,RIGHT,NORMAL,%s,%u\n",
                   stepDetected ? 1U : 0U,
                   static_cast<unsigned long>(stepCount),
                   fallStateName(fallState), startingFoot, expectedSteps);
    loggedSamples++;
    if ((loggedSamples % 25U) == 0U) {
        logFile.flush();
    }
}
