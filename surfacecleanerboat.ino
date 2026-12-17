// =====================================================
//  PondCleaner - ESP32 firmware (L293D driver)
//  Board: ESP32 Dev Module   Serial Monitor: 115200 baud
//  Phone: join WiFi "FishpondBot", open http://192.168.4.1
//  Dashboard: speed slider, sonar distance, FORCE STOP,
//             auto mode that remembers and repeats its turn
// =====================================================
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>

// ---------- Pins (same wiring as before) ----------
const int PWMA = 27, AIN1 = 26, AIN2 = 25;   // Motor A (left):  L293D pins 1, 2, 7
const int PWMB = 14, BIN1 = 33, BIN2 = 32;   // Motor B (right): L293D pins 9, 10, 15
const int TRIG_PIN = 5;
const int ECHO_PIN = 18;                     // via 1k, then 2k to GND
const int BATT_PIN = 34;                     // input only, 10k top / 3.3k bottom
const int LED_PIN  = 23;                     // 220 ohm to LED anode

// ---------- WiFi ----------
const char* AP_SSID = "FishpondBot";
const char* AP_PASS = "12345678";

// ---------- Speed ----------
const int SPEED_MIN     = 80;                // lowest slider setting
const int SPEED_MAX     = 255;               // full speed (100 %)
const int SPEED_DEFAULT = 255;               // starts at full speed
int motorSpeed = SPEED_DEFAULT;              // changed live from the dashboard

// ---------- Obstacle and turn tuning ----------
const int   OBSTACLE_CM     = 25;            // obstacle when closer than this
const int   CLEAR_CM        = 40;            // path is clear when farther than this
const int   OBSTACLE_HITS   = 2;             // close readings in a row before reacting
const int   CLEAR_HITS      = 3;             // clear readings in a row before a turn can end
const int   REVERSE_MS      = 800;           // back-up time after an obstacle
const int   TURN_DEFAULT_MS = 700;           // turn length before any memory exists
const int   TURN_MAX_MS     = 3000;          // give up on one direction after this long
const int   SONAR_EVERY_MS  = 60;            // distance reading interval
const unsigned long FAILSAFE_MS = 600;       // manual: stop if no command for this long

// ---------- Battery ----------
const bool  BATT_LOCK_ENABLED = false;
const float BATT_LOCK_V   = 9.6;
const float BATT_UNLOCK_V = 10.2;
const float BATT_EMPTY_V  = 9.0;             // 0 % on the dashboard
const float BATT_FULL_V   = 12.6;            // 100 % on the dashboard
const float BATT_CAL      = 1.00;            // adjust until Batt matches a multimeter
const float DIV_RATIO     = 13.3 / 3.3;      // about 4.03

const int PWM_FREQ = 20000;
const int PWM_RES  = 8;

// ---------- Sonar echo history (kept for serial debugging) ----------
const int ECHO_HIST_N = 90;                  // 90 x 60 ms = about 5.4 seconds
int echoHist[ECHO_HIST_N];
int echoHead = 0;                            // next write slot = oldest sample
unsigned long lastEchoUs = 0;                // raw echo pulse width in microseconds

// ---------- State ----------
WebServer server(80);
DNSServer dnsServer;

enum Mode { MODE_AUTO, MODE_MANUAL };
enum AutoState { A_FWD, A_REV, A_TURN, A_STUCK };
enum Cmd { C_STOP, C_FWD, C_REV, C_LEFT, C_RIGHT };

Mode mode = MODE_MANUAL;
AutoState autoState = A_FWD;
Cmd cmd = C_STOP;
bool forceStop = false;                      // set from the FORCE STOP button
unsigned long lastCmdMs = 0;
unsigned long stateStart = 0;

// Turn memory
bool turnLeft = true;                        // direction of the next turn (true = left)
bool zigzag = false;                         // false = REPEAT, true = ZIGZAG
unsigned long memTurnMs = TURN_DEFAULT_MS;   // rotation length learned from the last turn
unsigned long turnClearMs = 0;               // time into the turn when the path opened
bool turnSawBlocked = false;                 // path was blocked during this turn
bool turnClearSeen = false;                  // turnClearMs has been recorded this turn
int failedTurns = 0;                         // turns that timed out in a row

float batteryV = 0;
bool locked = false;
int distanceCm = 999;
int clearHits = 0;                           // consecutive clear readings
int nearHits = 0;                            // consecutive obstacle readings

unsigned long lastBatt = 0, lastSonar = 0, lastBlink = 0, lastPrint = 0;
bool ledOn = false;

// ---------- Web page ----------
const char PAGE[] = R"rawhtml(
<!DOCTYPE html><html><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<title>Boat Dashboard</title>
<style>
*{box-sizing:border-box;margin:0;padding:0;-webkit-tap-highlight-color:transparent}
body{
  background:radial-gradient(ellipse at top,#0b1d38 0%,#050b18 70%);
  color:#e6f7ff;font-family:-apple-system,Segoe UI,Roboto,sans-serif;
  min-height:100vh;display:flex;flex-direction:column;align-items:center;
  padding:22px 14px 24px;user-select:none;-webkit-user-select:none;touch-action:manipulation
}
h1{font-size:22px;letter-spacing:3px;font-weight:600;color:#dfe9f5;text-align:center}
.sub{font-size:11px;letter-spacing:3px;color:#22d3ee;text-align:center;margin-top:6px;margin-bottom:16px}
.glow{border:1.5px solid #22d3ee;border-radius:12px;background:rgba(8,20,40,.75);
  box-shadow:0 0 10px rgba(34,211,238,.4),inset 0 0 10px rgba(34,211,238,.1)}
.cards{display:grid;grid-template-columns:repeat(3,1fr);gap:8px;width:100%;max-width:360px}
.card{padding:12px 4px;text-align:center}
.card .ico{font-size:16px;color:#22d3ee}
.card .lbl{font-size:9px;letter-spacing:1px;color:#8fa8c0;text-transform:uppercase;margin-top:4px}
.card .val{font-size:14px;font-weight:700;margin-top:6px}
.ok{color:#22c55e}.bad{color:#ef4444}.info{color:#22d3ee}
.panel{margin-top:12px;width:100%;max-width:360px;padding:12px 14px}
.t1{font-size:9px;letter-spacing:1px;color:#22d3ee;text-transform:uppercase}
.t2{font-size:16px;font-weight:700;font-variant-numeric:tabular-nums}
.t3{font-size:10px;color:#8fa8c0;margin-top:6px;line-height:1.4}
.row{display:flex;justify-content:space-between;font-size:11px;color:#8fa8c0;margin-top:8px}
.row b{color:#e6f7ff}
.sonar{text-align:center;padding:16px 14px}
.sonar .big{font-size:52px;font-weight:700;font-variant-numeric:tabular-nums;color:#22d3ee;line-height:1}
.sonar .unit{font-size:14px;color:#8fa8c0;margin-left:6px}
.tbtn{width:100%;margin-top:12px;background:none;border:1.5px solid #22d3ee;color:#22d3ee;
  border-radius:8px;font-size:11px;font-weight:700;letter-spacing:1px;padding:9px}
.maxbtn{background:none;border:1px solid #22d3ee;color:#22d3ee;border-radius:8px;
  font-size:10px;font-weight:700;padding:4px 8px;margin-left:8px}
.panel input[type=range]{width:100%;margin-top:10px;accent-color:#22d3ee}

.pad{position:relative;width:240px;height:240px;margin:26px auto 8px;
  filter:drop-shadow(0 0 10px rgba(34,211,238,.6));transition:opacity .2s}
.pad.dim{opacity:.35}
.cross-o{position:absolute;inset:0;background:#22d3ee;
  clip-path:polygon(35% 0,65% 0,65% 35%,100% 35%,100% 65%,65% 65%,65% 100%,35% 100%,35% 65%,0 65%,0 35%,35% 35%)}
.cross-i{position:absolute;inset:4px;background:#07101f;
  clip-path:polygon(35% 0,65% 0,65% 35%,100% 35%,100% 65%,65% 65%,65% 100%,35% 100%,35% 65%,0 65%,0 35%,35% 35%)}
.arm{position:absolute;z-index:2;display:flex;align-items:center;justify-content:center;
  color:#22d3ee;font-size:22px;border-radius:8px}
.arm.on{background:rgba(34,211,238,.25)}
.up{top:0;left:35%;width:30%;height:35%}
.down{bottom:0;left:35%;width:30%;height:35%}
.left{left:0;top:35%;width:35%;height:30%}
.right{right:0;top:35%;width:35%;height:30%}
.hub{position:absolute;left:50%;top:50%;width:76px;height:76px;margin:-38px 0 0 -38px;
  border-radius:50%;background:#07101f;border:2px solid #22d3ee;z-index:3;
  box-shadow:0 0 10px rgba(34,211,238,.6),inset 0 0 10px rgba(34,211,238,.4)}

#fbtn{width:100%;max-width:360px;height:52px;border-radius:12px;border:1.5px solid #f59e0b;
  color:#f59e0b;background:rgba(8,20,40,.8);font-size:13px;font-weight:700;letter-spacing:1px;
  box-shadow:0 0 12px rgba(245,158,11,.4)}
#fbtn.on{background:#f59e0b;color:#050b18}

.dock{display:flex;gap:10px;width:100%;max-width:360px;margin-top:auto;padding-top:18px}
.dbtn{flex:1;height:64px;border-radius:12px;border:1.5px solid;background:rgba(8,20,40,.8);
  font-size:11px;letter-spacing:1px;font-weight:700;cursor:pointer;
  display:flex;flex-direction:column;align-items:center;justify-content:center;gap:4px}
.dbtn .ic{font-size:16px}
.start{border-color:#22c55e;color:#22c55e;box-shadow:0 0 12px rgba(34,197,94,.5)}
.stop{border-color:#ef4444;color:#ef4444;box-shadow:0 0 12px rgba(239,68,68,.5)}
.auto{border-color:#22d3ee;color:#22d3ee;box-shadow:0 0 12px rgba(34,211,238,.5)}
#hint{font-size:11px;color:#8fa8c0;margin-top:14px;min-height:16px;text-align:center}
</style></head><body>

<h1>BOAT DASHBOARD</h1>
<div class="sub">REMOTE CONTROLLER</div>

<div class="cards">
  <div class="glow card">
    <div class="ico">&#x1F4F6;</div>
    <div class="lbl">Status</div>
    <div class="val ok" id="status">Connecting</div>
  </div>
  <div class="glow card">
    <div class="ico">&#x1F50B;</div>
    <div class="lbl">Battery</div>
    <div class="val ok" id="batt">--%</div>
  </div>
  <div class="glow card">
    <div class="ico">&#x2261;</div>
    <div class="lbl">Mode</div>
    <div class="val info" id="mode">Manual</div>
  </div>
</div>

<div class="glow panel sonar">
  <div class="t1">Sonar distance</div>
  <div style="margin-top:10px"><span class="big" id="dist">--</span><span class="unit">cm</span></div>
  <div class="row">
    <span>Auto state: <b id="autoTxt">--</b></span>
    <span>Turn memory: <b id="memTxt">--</b></span>
  </div>
  <button class="tbtn" id="zzBtn" onclick="toggleZigzag()">TURN: REPEAT</button>
</div>

<div class="glow panel">
  <div class="t1" style="display:flex;justify-content:space-between;align-items:center">
    <span>Motor speed</span>
    <span>
      <span class="t2" id="spv">100%</span><button class="maxbtn" onclick="maxSpeed()">MAX</button>
    </span>
  </div>
  <input type="range" id="spd" min="80" max="255" value="255"
         oninput="onSpeedInput(this.value)" onchange="setSpeed(this.value)">
  <div class="t3">Full speed draws the most current. Drag lower if the driver gets hot.</div>
</div>

<div class="pad" id="pad">
  <div class="cross-o"></div>
  <div class="cross-i"></div>
  <div class="arm up" data-c="f">&#9650;</div>
  <div class="arm down" data-c="b">&#9660;</div>
  <div class="arm left" data-c="l">&#9664;</div>
  <div class="arm right" data-c="r">&#9654;</div>
  <div class="hub"></div>
</div>

<button id="fbtn" onclick="toggleForce()">FORCE STOP</button>
<div id="hint">Hold an arrow to drive in MANUAL mode</div>

<div class="dock">
  <button class="dbtn start" onclick="startAuto()"><span class="ic">&#9654;</span>START</button>
  <button class="dbtn stop" onclick="stopAll()"><span class="ic">&#9632;</span>STOP</button>
  <button class="dbtn auto" onclick="toggleMode()"><span class="ic">&#10227;</span>AUTOMATIC</button>
</div>

<script>
let mode = 'manual', holdTimer = null, cur = 's', spdDragging = false, zigzag = false, forced = false;

function send(c){ fetch('/cmd?d=' + c).catch(()=>{}); }
function hint(t){ document.getElementById('hint').textContent = t; }
function pctOf(v){ return Math.round(v / 255 * 100); }

function startHold(c, el){
  if (mode === 'auto') { hint('Switch to MANUAL to drive'); return; }
  if (forced) { hint('Force stop is on. Press RELEASE first.'); return; }
  el.classList.add('on');
  cur = c; send(c);
  clearInterval(holdTimer);
  holdTimer = setInterval(() => send(cur), 200);
}
function endHold(){
  clearInterval(holdTimer); holdTimer = null;
  send('s');
  document.querySelectorAll('.arm.on').forEach(e => e.classList.remove('on'));
}
document.querySelectorAll('.arm').forEach(el => {
  el.addEventListener('pointerdown', e => { e.preventDefault(); startHold(el.dataset.c, el); });
  el.addEventListener('pointerup', endHold);
  el.addEventListener('pointercancel', endHold);
  el.addEventListener('pointerleave', endHold);
});
document.addEventListener('contextmenu', e => e.preventDefault());

function toggleForce(){
  forced = !forced;
  fetch('/force?on=' + (forced ? 1 : 0)).catch(()=>{});
  if (forced) { endHold(); hint('Force stop ON. Press RELEASE to drive again.'); }
  else hint('Force stop released.');
  renderForce();
}
function renderForce(){
  const b = document.getElementById('fbtn');
  b.textContent = forced ? 'RELEASE FORCE STOP' : 'FORCE STOP';
  b.classList.toggle('on', forced);
}

function startAuto(){ fetch('/mode?m=auto').catch(()=>{}); hint('Auto mode running. Press STOP to end.'); }
function stopAll(){ send('s'); fetch('/mode?m=manual').catch(()=>{}); hint('Stopped. Manual mode.'); }
function toggleMode(){ fetch('/mode?m=' + (mode === 'auto' ? 'manual' : 'auto')).catch(()=>{}); }

function onSpeedInput(v){ spdDragging = true; document.getElementById('spv').textContent = pctOf(v) + '%'; }
function setSpeed(v){ spdDragging = false; fetch('/speed?v=' + v).catch(()=>{}); hint('Speed set to ' + pctOf(v) + '%'); }
function maxSpeed(){
  document.getElementById('spd').value = 255;
  onSpeedInput(255);
  setSpeed(255);
}
function toggleZigzag(){ fetch('/turn?m=' + (zigzag ? 'repeat' : 'zigzag')).catch(()=>{}); }

async function poll(){
  try {
    const r = await fetch('/status', {cache: 'no-store'});
    const j = await r.json();
    mode = j.mode;
    zigzag = !!j.zz;
    forced = !!j.force;

    const st = document.getElementById('status');
    st.textContent = 'Connected'; st.className = 'val ok';

    const b = document.getElementById('batt');
    b.textContent = j.locked ? 'LOW' : j.pct + '%';
    b.className = 'val ' + ((j.locked || j.pct < 20) ? 'bad' : 'ok');

    document.getElementById('mode').textContent = j.mode === 'auto' ? 'Auto' : 'Manual';
    document.getElementById('pad').classList.toggle('dim', j.mode === 'auto');
    document.getElementById('fbtn').style.display = j.mode === 'auto' ? 'none' : 'block';
    renderForce();

    document.getElementById('dist').textContent = j.dist >= 999 ? '--' : j.dist;
    document.getElementById('autoTxt').textContent = j.mode === 'auto' ? j.state : 'off';
    document.getElementById('memTxt').textContent = j.turn + ' ' + (j.memms / 1000).toFixed(1) + ' s';
    document.getElementById('zzBtn').textContent = zigzag ? 'TURN: ZIGZAG' : 'TURN: REPEAT';

    if (!spdDragging) {
      document.getElementById('spd').value = j.speed;
      document.getElementById('spv').textContent = pctOf(j.speed) + '%';
    }
  } catch (e) {
    const st = document.getElementById('status');
    st.textContent = 'Lost'; st.className = 'val bad';
  }
}
setInterval(poll, 250);
poll();
</script>
</body></html>
)rawhtml";

// ---------- Setup ----------
void setup() {
  Serial.begin(115200);

  pinMode(AIN1, OUTPUT); pinMode(AIN2, OUTPUT);
  pinMode(BIN1, OUTPUT); pinMode(BIN2, OUTPUT);
  ledcAttach(PWMA, PWM_FREQ, PWM_RES);
  ledcAttach(PWMB, PWM_FREQ, PWM_RES);
  stopMotors();

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);

  pinMode(LED_PIN, OUTPUT);
  analogSetPinAttenuation(BATT_PIN, ADC_11db);   // full 0-3.3 V range

  for (int i = 0; i < ECHO_HIST_N; i++) echoHist[i] = 999;

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  Serial.print("WiFi AP: "); Serial.println(AP_SSID);
  Serial.print("Open http://"); Serial.println(WiFi.softAPIP());

  dnsServer.start(53, "*", WiFi.softAPIP());     // captive portal

  server.on("/", HTTP_GET, handleRoot);
  server.on("/cmd", HTTP_GET, handleCmd);
  server.on("/mode", HTTP_GET, handleMode);
  server.on("/speed", HTTP_GET, handleSpeed);
  server.on("/turn", HTTP_GET, handleTurn);
  server.on("/force", HTTP_GET, handleForce);
  server.on("/status", HTTP_GET, handleStatus);
  server.onNotFound(handleRedirect);
  server.begin();

  batteryV = readBatteryV();
  updateLock();
  Serial.println("PondCleaner ESP32 ready");
}

// ---------- Main loop ----------
void loop() {
  dnsServer.processNextRequest();
  server.handleClient();
  unsigned long now = millis();

  if (now - lastBatt >= 500) {
    lastBatt = now;
    batteryV = 0.8 * batteryV + 0.2 * readBatteryV();
    updateLock();
  }

  if (now - lastSonar >= SONAR_EVERY_MS) {
    lastSonar = now;
    distanceCm = readDistanceCm();
    pushEcho(distanceCm);
    clearHits = (distanceCm > CLEAR_CM) ? clearHits + 1 : 0;
    nearHits  = (distanceCm <= OBSTACLE_CM) ? nearHits + 1 : 0;
  }

  if (locked) {
    stopMotors();
    cmd = C_STOP;
    autoState = A_FWD;
    failedTurns = 0;
    digitalWrite(LED_PIN, LOW);
  } else if (forceStop) {
    stopMotors();                            // force stop overrides drive commands
    cmd = C_STOP;
    blinkLed(now, 100);                      // fast blink = force stop active
  } else if (mode == MODE_AUTO) {
    blinkLed(now, 150);                      // fast blink in auto
    runAuto(now);
  } else {
    blinkLed(now, 500);                      // slow blink in manual
    runManual(now);
  }

  printStatus(now);
}

// ---------- Manual mode ----------
void runManual(unsigned long now) {
  if (now - lastCmdMs > FAILSAFE_MS) cmd = C_STOP;   // failsafe

  switch (cmd) {
    case C_FWD:
      if (obstacleAhead()) {
        stopMotors();                                 // don't drive into an obstacle
      } else {
        setMotorA(true, motorSpeed);
        setMotorB(true, motorSpeed);
      }
      break;
    case C_REV:
      setMotorA(false, motorSpeed);
      setMotorB(false, motorSpeed);
      break;
    case C_LEFT:
      setMotorA(false, motorSpeed);
      setMotorB(true, motorSpeed);
      break;
    case C_RIGHT:
      setMotorA(true, motorSpeed);
      setMotorB(false, motorSpeed);
      break;
    default:
      stopMotors();
      break;
  }
}

// ---------- Auto mode ----------
// FWD   : drive forward until an obstacle is seen
// REV   : back up for REVERSE_MS
// TURN  : rotate in the remembered direction for at least the remembered
//         length, and stop once the path ahead is clear
// STUCK : both directions blocked, so stop and wait for open water
void runAuto(unsigned long now) {
  switch (autoState) {

    case A_FWD:
      setMotorA(true, motorSpeed);
      setMotorB(true, motorSpeed);
      if (obstacleAhead()) {
        autoState = A_REV;
        stateStart = now;
      }
      break;

    case A_REV:
      setMotorA(false, motorSpeed);
      setMotorB(false, motorSpeed);
      if (now - stateStart >= REVERSE_MS) {
        startTurn(now);
      }
      break;

    case A_TURN: {
      unsigned long t = now - stateStart;
      bool pathClear = (clearHits >= CLEAR_HITS);

      if (turnLeft) {                          // left motor back, right motor forward
        setMotorA(false, motorSpeed);
        setMotorB(true, motorSpeed);
      } else {                                 // left motor forward, right motor back
        setMotorA(true, motorSpeed);
        setMotorB(false, motorSpeed);
      }

      if (!pathClear) turnSawBlocked = true;
      if (pathClear && turnSawBlocked && !turnClearSeen) {
        turnClearSeen = true;                  // the path opened at this moment
        turnClearMs = t;
      }

      if (pathClear && t >= memTurnMs) {       // rotation finished
        if (turnClearSeen) {
          // learn how far it had to turn, and repeat that next time
          memTurnMs = constrain(turnClearMs, 200UL, (unsigned long)TURN_MAX_MS);
        }
        failedTurns = 0;
        if (zigzag) turnLeft = !turnLeft;      // ZIGZAG: next turn goes the other way
        autoState = A_FWD;
        stateStart = now;
      } else if (t >= (unsigned long)TURN_MAX_MS) {   // this way is blocked
        turnLeft = !turnLeft;                  // try the other way
        failedTurns++;
        if (failedTurns >= 2) {
          autoState = A_STUCK;                 // both ways blocked: wait
        } else {
          startTurn(now);
        }
      }
      break;
    }

    case A_STUCK:
      stopMotors();
      if (clearHits >= CLEAR_HITS) {           // open water again
        failedTurns = 0;
        autoState = A_FWD;
        stateStart = now;
      }
      break;
  }
}

void startTurn(unsigned long now) {
  autoState = A_TURN;
  stateStart = now;
  turnSawBlocked = false;
  turnClearSeen = false;
  turnClearMs = 0;
}

// ---------- Sensors ----------
int readDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  lastEchoUs = pulseIn(ECHO_PIN, HIGH, 30000UL);
  if (lastEchoUs == 0) return 999;               // no echo = clear path
  int cm = (int)(lastEchoUs * 0.0343 / 2.0);
  if (cm < 2) return 999;                        // below sensor minimum = noise
  return cm;
}

void pushEcho(int d) {
  echoHist[echoHead] = d;
  echoHead = (echoHead + 1) % ECHO_HIST_N;
}

bool obstacleAhead() {
  return nearHits >= OBSTACLE_HITS;
}

float readBatteryV() {
  long sum = 0;
  for (int i = 0; i < 8; i++) {
    sum += analogReadMilliVolts(BATT_PIN);
  }
  float mv = sum / 8.0;
  return (mv / 1000.0) * DIV_RATIO * BATT_CAL;
}

// ---------- Battery lock ----------
void updateLock() {
  if (!BATT_LOCK_ENABLED) {
    locked = false;
    return;
  }
  if (!locked && batteryV < BATT_LOCK_V) {
    locked = true;
  } else if (locked && batteryV > BATT_UNLOCK_V) {
    locked = false;
  }
}

// ---------- LED ----------
void blinkLed(unsigned long now, unsigned long period) {
  if (now - lastBlink >= period) {
    lastBlink = now;
    ledOn = !ledOn;
    digitalWrite(LED_PIN, ledOn);
  }
}

// ---------- Motor helpers ----------
void setMotorA(bool fwd, int spd) {
  digitalWrite(AIN1, fwd ? HIGH : LOW);
  digitalWrite(AIN2, fwd ? LOW : HIGH);
  ledcWrite(PWMA, spd);
}

void setMotorB(bool fwd, int spd) {
  digitalWrite(BIN1, fwd ? HIGH : LOW);
  digitalWrite(BIN2, fwd ? LOW : HIGH);
  ledcWrite(PWMB, spd);
}

void stopMotors() {
  ledcWrite(PWMA, 0);
  ledcWrite(PWMB, 0);
  digitalWrite(AIN1, LOW); digitalWrite(AIN2, LOW);
  digitalWrite(BIN1, LOW); digitalWrite(BIN2, LOW);
}

// ---------- Web handlers ----------
void handleRoot() {
  server.send(200, "text/html", PAGE);
}

void handleRedirect() {
  server.sendHeader("Location", "http://192.168.4.1/", true);
  server.send(302, "text/plain", "");
}

void handleCmd() {
  String d = server.arg("d");
  lastCmdMs = millis();
  if (d == "f")      cmd = C_FWD;
  else if (d == "b") cmd = C_REV;
  else if (d == "l") cmd = C_LEFT;
  else if (d == "r") cmd = C_RIGHT;
  else               cmd = C_STOP;
  server.send(200, "text/plain", "ok");
}

void handleMode() {
  String m = server.arg("m");
  if (m == "auto") {
    mode = MODE_AUTO;
    autoState = A_FWD;
    stateStart = millis();
    failedTurns = 0;
  } else {
    mode = MODE_MANUAL;
    cmd = C_STOP;
  }
  stopMotors();
  server.send(200, "text/plain", "ok");
}

void handleSpeed() {
  int v = server.arg("v").toInt();
  motorSpeed = constrain(v, SPEED_MIN, SPEED_MAX);
  server.send(200, "text/plain", "ok");
}

void handleTurn() {
  zigzag = (server.arg("m") == "zigzag");
  server.send(200, "text/plain", "ok");
}

void handleForce() {
  forceStop = (server.arg("on") == "1");
  cmd = C_STOP;
  stopMotors();
  server.send(200, "text/plain", "ok");
}

const char* stateName() {
  switch (autoState) {
    case A_FWD:  return "FWD";
    case A_REV:  return "REV";
    case A_TURN: return "TURN";
    default:     return "STUCK";
  }
}

void handleStatus() {
  int pct = (int)((batteryV - BATT_EMPTY_V) / (BATT_FULL_V - BATT_EMPTY_V) * 100.0);
  pct = constrain(pct, 0, 100);

  static char buf[512];
  snprintf(buf, sizeof(buf),
      "{\"batt\":%.2f,\"pct\":%d,\"dist\":%d,"
      "\"mode\":\"%s\",\"state\":\"%s\",\"turn\":\"%s\",\"memms\":%lu,"
      "\"zz\":%d,\"force\":%d,\"locked\":%d,\"speed\":%d}",
      batteryV, pct, distanceCm,
      mode == MODE_AUTO ? "auto" : "manual",
      stateName(),
      turnLeft ? "LEFT" : "RIGHT",
      memTurnMs,
      zigzag ? 1 : 0, forceStop ? 1 : 0, locked ? 1 : 0, motorSpeed);
  server.send(200, "application/json", buf);
}

// ---------- Serial status ----------
void printStatus(unsigned long now) {
  if (now - lastPrint < 500) return;
  lastPrint = now;

  Serial.print("Batt: "); Serial.print(batteryV, 2);
  Serial.print(" V  Dist: "); Serial.print(distanceCm);
  Serial.print(" cm  Echo: "); Serial.print(lastEchoUs);
  Serial.print(" us  Speed: "); Serial.print(motorSpeed);
  Serial.print("  Mode: "); Serial.print(mode == MODE_AUTO ? "AUTO" : "MANUAL");
  if (forceStop) Serial.print("  FORCE STOP");
  if (mode == MODE_AUTO) {
    Serial.print(" ("); Serial.print(stateName()); Serial.print(")");
    Serial.print("  Turn: "); Serial.print(turnLeft ? "LEFT" : "RIGHT");
    Serial.print(" "); Serial.print(memTurnMs); Serial.print(" ms");
    if (zigzag) Serial.print(" zigzag");
  }
  if (locked) Serial.print("  LOCKED");
  Serial.println();
}