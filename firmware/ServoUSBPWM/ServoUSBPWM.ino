#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>

const char* ssid     = "ServoC3";
const char* password = "ServoTest1";

WebServer server(80);
Servo myServo;
const int SERVO_PIN = 2;

// Значения ШИМ в микросекундах
int minPWM = 600, maxPWM = 2000, centerPWM = 1520, currentPWM = 1520;

// Напряжение питания сервы (ADC)
float busVoltage = 0.0;
const int VOLT_PIN = 3;          // GPIO3 — поддерживает ADC на ESP32-C3
const float VOLT_DIVIDER = 2.0;  // 10кОм + 10кОм. Под свои резисторы: (R1+R2)/R2
unsigned long lastRead = 0;

const char PAGE[] = R"rawliteral(
<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
<title>Servo PWM Tester</title>
<style>
:root{--bg:#0f172a;--card:#1e293b;--txt:#f8fafc;--acc:#38bdf8;--btn:#334155}
*{box-sizing:border-box;margin:0;padding:0}
body{background:var(--bg);color:var(--txt);font-family:system-ui,sans-serif;display:flex;justify-content:center;min-height:100vh;padding:16px}
.wrap{width:100%;max-width:400px;display:flex;flex-direction:column;gap:14px}
.card{background:var(--card);padding:18px;border-radius:16px;text-align:center;box-shadow:0 4px 14px rgba(0,0,0,.4)}
h1{font-size:1.1rem;margin-bottom:6px;opacity:.9}
.ang{font-size:3.4rem;font-weight:800;color:var(--acc);margin:6px 0;line-height:1.2}
.ang span{font-size:1.2rem;opacity:.7}
.meter{font-size:1rem;color:#94a3b8;margin-bottom:10px;font-weight:500}
.meter b{color:#e2e8f0}
input[type=range]{width:100%;margin:12px 0;accent-color:var(--acc);height:24px}
.btns{display:flex;gap:8px;margin-top:10px}
.btn{flex:1;padding:13px;border:none;border-radius:10px;background:var(--btn);color:var(--txt);font-size:.95rem;font-weight:600;cursor:pointer}
.btn:active{transform:scale(.97)}
.cfg{display:grid;gap:10px;text-align:left}
.cfg label{font-size:.8rem;color:#94a3b8;display:block;margin-bottom:3px}
.cfg input{width:100%;padding:10px;background:#0f172a;border:1px solid #334155;color:#fff;border-radius:8px;font-size:1.1rem;text-align:center}
.save{background:var(--acc);color:#0f172a;margin-top:6px}
.msg{color:#f87171;font-size:.75rem;margin-top:6px;min-height:1.2em}
</style>
</head>
<body>
<div class="wrap">
  <div class="card">
    <h1>🎛️ СЕРВОТЕСТЕР (PWM)</h1>
    <div class="ang" id="cur">1520<span> мкс</span></div>
    <div class="meter">🔋 <b id="volt">--.- V</b></div>
    <input type="range" id="sl" min="600" max="2000" value="1520" step="1">
    <div class="btns">
      <button class="btn" onclick="go('min')">MIN</button>
      <button class="btn" onclick="go('center')">CENTR</button>
      <button class="btn" onclick="go('max')">MAX</button>
    </div>
  </div>
  <div class="card cfg">
    <div><label>MIN PWM (мкс)</label><input type="number" id="inMin" min="400" max="2400"></div>
    <div><label>CENTR PWM (мкс)</label><input type="number" id="inC" min="500" max="2500"></div>
    <div><label>MAX PWM (мкс)</label><input type="number" id="inMax" min="600" max="2600"></div>
    <button class="btn save" onclick="save()">💾 ПРИМЕНИТЬ</button>
    <div class="btns" style="margin-top:8px">
      <button class="btn" onclick="step(-1)">− 1 мкс</button>
      <button class="btn" onclick="step(1)">+ 1 мкс</button>
    </div>
    <div class="msg" id="msg"></div>
  </div>
</div>
<script>
let d={min:600,max:2000,center:1520,current:1520,volt:0},t;
function up(){fetch('/status').then(r=>r.json()).then(v=>{
  d=v;
  document.getElementById('cur').innerHTML=d.current+'<span> мкс</span>';
  document.getElementById('volt').textContent=(d.volt>0.05)?d.volt.toFixed(2)+' V':'--.- V';
  let s=document.getElementById('sl');s.value=d.current;s.min=d.min;s.max=d.max;
  document.getElementById('inMin').value=d.min;
  document.getElementById('inC').value=d.center;
  document.getElementById('inMax').value=d.max;
})}
document.getElementById('sl').oninput=function(){
  clearTimeout(t);let val=+this.value;
  document.getElementById('cur').innerHTML=val+'<span> мкс</span>';d.current=val;
  t=setTimeout(()=>fetch('/set?a='+val),80);
}
function go(p){let v=d[p];fetch('/set?a='+v);d.current=v;document.getElementById('cur').innerHTML=v+'<span> мкс</span>';document.getElementById('sl').value=v;}
function step(dir){
  let nv=d.current+dir;
  if(nv<d.min)nv=d.min; if(nv>d.max)nv=d.max;
  d.current=nv;
  fetch('/set?a='+nv);
  document.getElementById('cur').innerHTML=nv+'<span> мкс</span>';
  document.getElementById('sl').value=nv;
}
function save(){
  let m=+document.getElementById('inMin').value,c=+document.getElementById('inC').value,M=+document.getElementById('inMax').value,msg=document.getElementById('msg');
  if(m>=c||c>=M||m<400||M>2600){msg.textContent='❌ MIN < CENTR < MAX';return}
  msg.textContent='⏳ Сохранение...';
  fetch('/cfg?min='+m+'&center='+c+'&max='+M).then(r=>r.text()).then(res=>{
    if(res==='CONFIG_SAVED'){msg.textContent='✅ Применено';setTimeout(up,300)}
    else msg.textContent='❌ Ошибка';
  })
}
up();
setInterval(up,1000);
</script>
</body>
</html>
)rawliteral";

void handleRoot() { server.send(200, "text/html", PAGE); }

void handleStatus() {
  String j = "{\"min\":"+String(minPWM)+",\"max\":"+String(maxPWM)+
             ",\"center\":"+String(centerPWM)+",\"current\":"+String(currentPWM)+
             ",\"volt\":"+String(busVoltage,2)+"}";
  server.send(200, "application/json", j);
}

void handleSet() {
  if (server.hasArg("a")) {
    int us = constrain(server.arg("a").toInt(), minPWM, maxPWM);
    myServo.writeMicroseconds(us);
    currentPWM = us;
    server.send(200, "text/plain", "OK");
  } else server.send(400, "text/plain", "NO_ARG");
}

void handleConfig() {
  if (server.hasArg("min") && server.hasArg("center") && server.hasArg("max")) {
    int m = server.arg("min").toInt(), c = server.arg("center").toInt(), M = server.arg("max").toInt();
    if (m < c && c < M && m >= 400 && M <= 2600) {
      minPWM = m; centerPWM = c; maxPWM = M;
      server.send(200, "text/plain", "CONFIG_SAVED");
    } else server.send(400, "text/plain", "INVALID");
  } else server.send(400, "text/plain", "MISSING");
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("🔋 Boot OK");

  // ADC для вольтметра
  pinMode(VOLT_PIN, INPUT);
  analogSetAttenuation(ADC_11db);  // диапазон примерно 0…3.1 В на пине

  myServo.setPeriodHertz(50);
  myServo.attach(SERVO_PIN, 500, 2600);
  myServo.writeMicroseconds(centerPWM);
  Serial.println("🔧 Servo attached to GPIO2 (PWM mode)");

  WiFi.mode(WIFI_OFF); delay(100);
  WiFi.mode(WIFI_AP);
  WiFi.setSleep(false);

  bool apOk = WiFi.softAP(ssid, password, 6, 0, 4);
  if (apOk) {
    Serial.println("✅ Wi-Fi AP запущен!");
    Serial.println("🔑 Пароль: ServoTest1");
    Serial.printf("📡 IP: %s\n", WiFi.softAPIP().toString().c_str());
  } else {
    Serial.println("❌ AP FAILED.");
  }

  server.on("/", handleRoot);
  server.on("/status", handleStatus);
  server.on("/set", handleSet);
  server.on("/cfg", handleConfig);
  server.begin();
  Serial.println("🌐 Server ready. Open http://192.168.4.1");
}

void loop() {
  server.handleClient();

  // Чтение напряжения каждые 500 мс (не мешает серверу)
  if (millis() - lastRead >= 500) {
    lastRead = millis();
    // analogReadMilliVolts отдаёт уже откалиброванное по eFuse напряжение
    // в милливольтах — точнее, чем сырой analogRead / 4095 * 3.3.
    float pinVolts = analogReadMilliVolts(VOLT_PIN) / 1000.0f;
    busVoltage = pinVolts * VOLT_DIVIDER;
  }
  delay(1);
}
