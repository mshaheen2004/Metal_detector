/*
 * Dual-Core Transient Decay Metal Detector for ESP32 with Web Server
 * RECTIFIED v4.3 - RECOVERY & STUCK-BEEP LOGIC FIX
 * - Configured for LOW-LEVEL PASSIVE BUZZER on GPIO 4 using New LEDC API
 * - Features Continuous Adaptive Baseline Tracking to prevent stuck-beeping
 */

#include <WiFi.h>
#include <WebServer.h>

#define capPin    33
#define pulsePin  26
#define led       2
#define buz       4

#define THRESHOLD      80
#define GLITCH_FILTER  3
#define QUIET_RESYNC_LOOPS   40

// PWM SETTINGS FOR PASSIVE BUZZER
#define BUZ_FREQ         2500  
#define BUZ_RESOLUTION   8
#define TON_DUTY_LOW     128   
#define TON_DUTY_OFF     0     

// ───────────────────────────────────────────────────────────
// 📏 DISTANCE CALIBRATION
// ───────────────────────────────────────────────────────────
const float CAL_DIFF_AT_0CM     = 900.0;   
const float CAL_DIFF_AT_REF     = 140.0;   
const float REF_DISTANCE_CM     = 2.0;     
const float MAX_DISTANCE_CM     = 15.0;    

const float SMOOTHING_ALPHA     = 0.20;

// 🌐 WI-FI CREDENTIALS
const char* ssid = "ESP32-MetalDetector";
const char* password = "password123";

WebServer server(80);
TaskHandle_t DetectorTask = nullptr;

// Thread-safe shared states
volatile long sumExpect = 0;
volatile long diff = 0;
volatile unsigned long pTime = 0;
volatile long buzPeriod = 0;
volatile int webTargetPresent = 0;   
volatile float webDistanceCm = -1;   
volatile long lastDiffShared = 0;

portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

void applyPulses();
void detectorLoop(void *pvParameters);
void handleRoot();
void handleData();
float diffToDistanceCm(float diffMag);

// 📄 HTML & JavaScript Dashboard Interface
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>ESP32 Metal Detector Dashboard</title>
    <style>
        body { font-family: Arial, sans-serif; text-align: center; background: #121212; color: #e0e0e0; padding: 20px; }
        .card { background: #1e1e1e; padding: 20px; border-radius: 12px; box-shadow: 0 4px 10px rgba(0,0,0,0.5); max-width: 450px; margin: 20px auto; border: 1px solid #333; }
        h1 { color: #00adb5; font-size: 24px; }
        .metric { font-size: 22px; font-weight: bold; margin: 15px 0; }
        .near { color: #ff4d4d; }
        .mid { color: #ffd700; }
        .far { color: #00ff66; }
        .none { color: #888; }
        .data-box { background: #111; padding: 10px; border-radius: 6px; font-family: monospace; font-size: 16px; margin-top: 10px; border: 1px solid #222; color: #00ff66; }
    </style>
</head>
<body>
    <div class="card">
        <h1>Pulse Induction Metal Detector</h1>
        <hr style="border-color:#333;">

        <div class="metric">Distance: <span id="distance" class="none">No Target</span></div>

        <div class="data-box">
            <div>Raw Diff: <span id="diffVal">0</span></div>
            <div>Buzzer Period: <span id="buzVal">0</span> ms</div>
        </div>
    </div>

    <script>
        setInterval(function() {
            fetch('/data')
            .then(response => response.json())
            .then(data => {
                document.getElementById("diffVal").innerText = data.diff;
                document.getElementById("buzVal").innerText = data.buzzer;

                let distEl = document.getElementById("distance");
                if (data.present === 1) {
                    distEl.innerText = data.cm.toFixed(1) + " cm";
                    if (data.cm < 2) distEl.className = "near";
                    else if (data.cm < 6) distEl.className = "mid";
                    else distEl.className = "far";
                } else {
                    distEl.innerText = "No Target";
                    distEl.className = "none";
                }
            })
            .catch(err => console.log(err));
        }, 150);
    </script>
</body>
</html>
)rawliteral";

void setup() {
    Serial.begin(115200);

    pinMode(pulsePin, OUTPUT);
    digitalWrite(pulsePin, LOW);
    pinMode(capPin, INPUT);
    pinMode(led, OUTPUT);
    digitalWrite(led, LOW);

    ledcAttach(buz, BUZ_FREQ, BUZ_RESOLUTION);
    ledcWrite(buz, TON_DUTY_OFF); 

    analogReadResolution(10);

    WiFi.mode(WIFI_AP);
    WiFi.softAP(ssid, password);

    server.on("/", handleRoot);
    server.on("/data", handleData);
    server.begin();

    xTaskCreatePinnedToCore(
        detectorLoop,
        "DetectorTask",
        4096,
        NULL,
        1,
        &DetectorTask,
        1
    );
}

void loop() {
    server.handleClient();
    delay(2);
}

void handleRoot() {
    server.send_P(200, "text/html", index_html);
}

void handleData() {
    long diffLocal;
    long buzLocal;
    int presentLocal;
    float cmLocal;

    portENTER_CRITICAL(&mux);
    diffLocal = lastDiffShared;
    buzLocal = buzPeriod;
    presentLocal = webTargetPresent;
    cmLocal = webDistanceCm;
    portEXIT_CRITICAL(&mux);

    String json = "{";
    json += "\"diff\":" + String(diffLocal) + ",";
    json += "\"buzzer\":" + String(buzLocal) + ",";
    json += "\"present\":" + String(presentLocal) + ",";
    json += "\"cm\":" + String(cmLocal, 1);
    json += "}";

    server.send(200, "application/json", json);
}

float diffToDistanceCm(float diffMag) {
    if (diffMag <= 1) diffMag = 1; 
    const float r0 = 0.3; 
    float k = CAL_DIFF_AT_0CM * pow(r0, 3.0);
    float kRef = CAL_DIFF_AT_REF * pow(REF_DISTANCE_CM, 3.0);
    k = (k + kRef) / 2.0;

    float distCm = pow(k / diffMag, 1.0 / 3.0);

    if (distCm < 0) distCm = 0;
    if (distCm > MAX_DISTANCE_CM) distCm = MAX_DISTANCE_CM;

    return distCm;
}

void detectorLoop(void *pvParameters) {
    long localSumExpect = 0;
    int quietLoops = 0;
    int localGlitchCounter = 0;
    unsigned long localPTime = 0;
    float smoothedMag = 0;       
    bool smoothInit = false;

    for (;;) {
        int minval = 1023;
        int maxval = 0;
        unsigned long sum = 0;

        for (int i = 0; i < 256; i++) {
            pinMode(capPin, OUTPUT);
            digitalWrite(capPin, LOW);
            delayMicroseconds(20);
            pinMode(capPin, INPUT);

            applyPulses();
            int val = analogRead(capPin);

            if (val < minval) minval = val;
            if (val > maxval) maxval = val;
            sum += val;
        }

        sum -= minval;
        sum -= maxval;

        if (localSumExpect == 0) {
            localSumExpect = ((long)sum) << 6;
        }

        long avgsum = (localSumExpect + 32) >> 6;
        long localDiff = (long)sum - avgsum;

        bool targetPresent = (labs(localDiff) >= THRESHOLD);

        // 🧠 FIXED TRACKER LOGIC: Continuous baseline adaptation
        if (!targetPresent) {
            quietLoops++;
            // Fast baseline correction when no metal is present
            localSumExpect = localSumExpect + ((long)sum - avgsum); 

            if (quietLoops > QUIET_RESYNC_LOOPS * 16) {
                localSumExpect = ((long)sum) << 6;
                quietLoops = 0;
            }
        } else {
            quietLoops = 0;
            // Ultra-slow tracking when metal is present.
            // This prevents baseline lockup and allows the buzzer to turn off immediately when metal is removed.
            localSumExpect = localSumExpect + (((long)sum - avgsum) >> 3); 
        }

        if (targetPresent) {
            localGlitchCounter++;
        } else {
            localGlitchCounter = 0;
        }

        long localBuzPeriod = 1000000;
        int localPresent = 0;
        float localCm = -1;

        if (localGlitchCounter >= GLITCH_FILTER) {
            long magnitude = labs(localDiff);

            if (magnitude > 0) {
                localBuzPeriod = avgsum / (2 * magnitude);
            }
            if (localBuzPeriod > 300) localBuzPeriod = 300; 

            unsigned long cTime = millis();
            bool buzOn = false;

            if (cTime < localPTime + 10) {
                buzOn = true;
            }
            if (cTime > localPTime + (unsigned long)localBuzPeriod) {
                buzOn = true;
                localPTime = cTime;
            }

            digitalWrite(led, buzOn ? HIGH : LOW);
            ledcWrite(buz, buzOn ? TON_DUTY_LOW : TON_DUTY_OFF); 

            localPresent = 1;

            if (!smoothInit) {
                smoothedMag = (float)magnitude;
                smoothInit = true;
            } else {
                smoothedMag = (SMOOTHING_ALPHA * (float)magnitude) + ((1.0 - SMOOTHING_ALPHA) * smoothedMag);
            }

            localCm = diffToDistanceCm(smoothedMag);
        } else {
            digitalWrite(led, LOW);
            ledcWrite(buz, TON_DUTY_OFF); 
            localBuzPeriod = 1000000;
            localPresent = 0;
            localCm = -1;
            smoothInit = false; 
        }

        portENTER_CRITICAL(&mux);
        sumExpect = localSumExpect;
        diff = localDiff;
        buzPeriod = localBuzPeriod;
        webTargetPresent = localPresent;
        webDistanceCm = localCm;
        lastDiffShared = localDiff;
        pTime = localPTime;
        portEXIT_CRITICAL(&mux);

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

void applyPulses() {
    for (int i = 0; i < 3; i++) {
        digitalWrite(pulsePin, HIGH);
        delayMicroseconds(6);
        digitalWrite(pulsePin, LOW);
        delayMicroseconds(6);
    }
}