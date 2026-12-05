// MINIBOT - Dashboard local + RoboEyes. Basado en el código de Práctica 1.
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <FluxGarage_RoboEyes.h>
#include <WiFi.h>
#include <WebServer.h>
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDRESS 0x3C

// ESP32 clásico: conserva el cableado de la práctica anterior.
// ESP32-S3: sustituye -1 por los GPIO realmente conectados a SDA y SCL.
// No copies 21/22 al S3 sin comprobar los pines disponibles de tu placa.
#if defined(CONFIG_IDF_TARGET_ESP32S3)
#define SDA_PIN -1
#define SCL_PIN -1
#else
#define SDA_PIN 21
#define SCL_PIN 22
#endif

// true: el robot crea su propia red; false: usa una red Wi-Fi de 2.4 GHz.
const bool USAR_RED_PROPIA = true;
const char* AP_SSID = "MINIBOT";
const char* AP_PASSWORD = "Minibot123"; // Cambiar si lo desean; mínimo 8 caracteres.
const char* WIFI_SSID = "NOMBRE_DE_TU_RED";
const char* WIFI_PASSWORD = "CLAVE_DE_TU_RED";
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
RoboEyes<Adafruit_SSD1306> roboEyes(display);
WebServer server(80);
bool oledOk = false;
bool modoAP = USAR_RED_PROPIA;
bool ipAnunciada = false;
unsigned long inicioWifi = 0;

// Máquina de estados del MINIBOT
enum EstadoRobot {
  IDLE,
  BUSCANDO,
  OBJETO_ENCONTRADO,
  ALERTA,
  ERROR_ROBOT,
  ESTADO_PROPIO
};
EstadoRobot estadoActual = IDLE;
void mostrarEstado(EstadoRobot estado); // Prototipo explícito para Arduino IDE.
void limpiarEfectos() {
  roboEyes.setIdleMode(OFF, 2, 2);
  roboEyes.setAutoblinker(ON, 3, 2);
  roboEyes.setHFlicker(OFF, 0);
  roboEyes.setVFlicker(OFF, 0);
  roboEyes.setCuriosity(OFF);
  roboEyes.setMood(DEFAULT);
  roboEyes.setPosition(DEFAULT);
  roboEyes.open();
}
void mostrarEstado(EstadoRobot estado) {
  limpiarEfectos();
  switch (estado) {
    case IDLE:
      roboEyes.setMood(DEFAULT);
      roboEyes.setAutoblinker(ON, 3, 2);
      roboEyes.setIdleMode(ON, 2, 2);
      Serial.println("Estado: IDLE");
      break;
    case BUSCANDO:
      roboEyes.setMood(DEFAULT);
      roboEyes.setCuriosity(ON);
      roboEyes.setIdleMode(ON, 1, 1);
      Serial.println("Estado: BUSCANDO");
      break;
    case OBJETO_ENCONTRADO:
      roboEyes.setMood(HAPPY);
      roboEyes.setPosition(DEFAULT);
      roboEyes.anim_laugh();
      Serial.println("Estado: OBJETO_ENCONTRADO");
      break;
    case ALERTA:
      roboEyes.setMood(ANGRY);
      roboEyes.setHFlicker(ON, 2);
      Serial.println("Estado: ALERTA");
      break;
    case ERROR_ROBOT:
      roboEyes.setMood(TIRED);
      roboEyes.anim_confused();
      Serial.println("Estado: ERROR");
      break;
    case ESTADO_PROPIO:
      roboEyes.setMood(DEFAULT);
      roboEyes.setPosition(NE);
      roboEyes.setVFlicker(ON, 1);
      Serial.println("Estado: PROPIO");
      break;
  }
}
void leerComandoSerial() {
  if (!Serial.available()) return;
  char comando = Serial.read();
  switch (comando) {
    case '1': estadoActual = IDLE; break;
    case '2': estadoActual = BUSCANDO; break;
    case '3': estadoActual = OBJETO_ENCONTRADO; break;
    case '4': estadoActual = ALERTA; break;
    case '5': estadoActual = ERROR_ROBOT; break;
    case '6': estadoActual = ESTADO_PROPIO; break;
    default: return;
  }
  mostrarEstado(estadoActual);
}

const char DASHBOARD_HTML[] PROGMEM = R"MINIBOT(
<!DOCTYPE html>
<html lang="es"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>MINIBOT · Control</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#f3f5f8;color:#182438;font:16px system-ui,sans-serif}main{max-width:820px;margin:48px auto;padding:0 20px}header{display:flex;justify-content:space-between;align-items:center;gap:12px}h1{margin:4px 0;font-size:32px}p{color:#586477;line-height:1.6}.tag{font-size:12px;letter-spacing:2px;font-weight:700;color:#5468d4}.badge{padding:9px 14px;border-radius:24px;background:#e7ebf1;font-size:14px}.online{background:#d8f5e8;color:#146746}.panel{background:white;border:1px solid #e0e5ed;border-radius:22px;padding:24px;margin-top:24px}.summary{display:flex;align-items:center;gap:24px}.eyes{background:#111c30;border-radius:18px;width:150px;height:90px;display:flex;align-items:center;justify-content:center;gap:18px;flex-shrink:0}.eyes i{display:block;width:34px;height:38px;background:#74e7ed;border-radius:10px}.eyes.happy i{height:24px;border-radius:8px 8px 20px 20px}.eyes.tired i{height:13px}.eyes.angry i:first-child{transform:rotate(15deg)}.eyes.angry i:last-child{transform:rotate(-15deg)}h2{font-size:23px;margin:5px 0}.grid{display:grid;grid-template-columns:repeat(3,1fr);gap:12px}button{font:inherit;text-align:left;border:1px solid #dce2ec;background:#fff;padding:18px;border-radius:14px;cursor:pointer;color:inherit}button:hover{border-color:#596cdf;background:#f5f6ff}button:focus-visible{outline:3px solid #7687fa;outline-offset:2px}button[aria-pressed=true]{border-color:#596cdf;background:#edf0ff;box-shadow:inset 0 0 0 1px #596cdf}button:disabled{opacity:.5;cursor:wait}button strong,button small{display:block}button small{color:#626f82;margin-top:7px;line-height:1.4}.meta{display:flex;gap:28px;flex-wrap:wrap;margin-top:22px;font-size:14px;color:#586477}.meta b{display:block;color:#182438;margin-top:4px}#notice{min-height:26px;font-size:14px;color:#586477}a{color:#425ac2}footer{font-size:13px;margin:20px 2px;color:#586477}@media(max-width:580px){main{margin:24px auto}.grid{grid-template-columns:repeat(2,1fr)}.summary{gap:16px}.eyes{width:110px}.panel{padding:18px}header{align-items:flex-start}.badge{font-size:12px}}
</style></head><body><main><header><div><div class="tag">MINIBOT / CONTROL LOCAL</div><h1>Hola, MINIBOT</h1></div><span id="connection" class="badge" role="status">Conectando…</span></header>
<p>Cambia la expresión de tu robot desde el navegador.</p>
<section class="panel"><div class="summary"><div class="eyes" id="eyes" aria-hidden="true"><i></i><i></i></div><div><div class="tag">ESTADO DEL ROBOT</div><h2 id="state" aria-live="polite">Consultando…</h2><small>Ilustración del estado; no es una cámara.</small></div></div><div class="meta"><span>Dirección IP<b id="ip">—</b></span><span>Tiempo encendido<b id="uptime">—</b></span><span>Pantalla OLED<b id="oled">—</b></span></div></section>
<section class="panel"><h2>Expresiones</h2><p>Selecciona un estado para mostrarlo en la pantalla OLED.</p><div class="grid">
<button data-state="1" aria-pressed="false"><strong>Reposo</strong><small>IDLE · Parpadeo y mirada libre</small></button>
<button data-state="2" aria-pressed="false"><strong>Buscando</strong><small>Exploración y curiosidad</small></button>
<button data-state="3" aria-pressed="false"><strong>Encontrado</strong><small>Alegría y animación de risa</small></button>
<button data-state="4" aria-pressed="false"><strong>Alerta</strong><small>Enojo y vibración horizontal</small></button>
<button data-state="5" aria-pressed="false"><strong>Error</strong><small>Cansancio y confusión</small></button>
<button data-state="6" aria-pressed="false"><strong>Estado propio</strong><small>Mirada NE y vibración vertical</small></button>
</div><p id="notice" role="status">Esperando respuesta del robot.</p></section>
<footer>Control por Wi-Fi local · <a href="/status" target="_blank" rel="noopener">Ver /status (JSON)</a></footer></main>
<script>
const $=id=>document.getElementById(id);
const buttons=[...document.querySelectorAll('button[data-state]')];
let busy=false;
async function request(path,options={}){const c=new AbortController();const t=setTimeout(()=>c.abort(),4000);try{const r=await fetch(path,{...options,cache:'no-store',signal:c.signal});const d=await r.json();if(!r.ok){const e=Error(d.error||'No se pudo enviar el comando.');e.http=true;throw e;}return d;}finally{clearTimeout(t)}}
function render(s){$('connection').textContent='Robot conectado';$('connection').className='badge online';$('state').textContent=s.state;$('ip').textContent=s.ip;$('uptime').textContent=Math.floor(s.uptime_ms/60000)+' min '+Math.floor(s.uptime_ms/1000)%60+' s';$('oled').textContent=s.oled_ok?'Disponible':'No detectada';buttons.forEach(b=>b.setAttribute('aria-pressed',String(Number(b.dataset.state)===s.state_id)));$('eyes').className='eyes '+({3:'happy',4:'angry',5:'tired'}[s.state_id]||'')}
function failed(){ $('connection').textContent='Sin respuesta';$('connection').className='badge';$('state').textContent='Sin confirmar';buttons.forEach(b=>b.setAttribute('aria-pressed','false'));$('notice').textContent='No se pudo confirmar el estado. Comprueba la red Wi-Fi y la alimentación.';}
async function refresh(){if(busy)return;busy=true;try{render(await request('/status'));$('notice').textContent='Estado confirmado por el robot.';}catch(e){if(e.http){$('notice').textContent=e.message;}else{failed()}}finally{busy=false}}
buttons.forEach(b=>b.addEventListener('click',async()=>{if(busy)return;busy=true;buttons.forEach(x=>x.disabled=true);$('notice').textContent='Enviando comando…';try{render(await request('/state',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'id='+b.dataset.state}));$('notice').textContent='Estado confirmado por el robot.';}catch(e){if(e.http){$('notice').textContent=e.message;}else{failed()}}finally{buttons.forEach(x=>x.disabled=false);busy=false}}));
refresh();setInterval(refresh,2000);
</script></body></html>
)MINIBOT";

// Los números coinciden con los comandos seriales de la práctica 1.
const char* nombreEstado() {
  switch (estadoActual) {
    case IDLE: return "IDLE";
    case BUSCANDO: return "BUSCANDO";
    case OBJETO_ENCONTRADO: return "OBJETO_ENCONTRADO";
    case ALERTA: return "ALERTA";
    case ERROR_ROBOT: return "ERROR";
    case ESTADO_PROPIO: return "ESTADO_PROPIO";
  }
  return "DESCONOCIDO";
}
void enviarEstado() {
  String ip = modoAP ? WiFi.softAPIP().toString() : WiFi.localIP().toString();
  String json = "{\"state_id\":";
  json += String(static_cast<int>(estadoActual) + 1);
  json += ",\"state\":\""; json += nombreEstado();
  json += "\",\"ip\":\""; json += ip;
  json += "\",\"mode\":\""; json += modoAP ? "AP" : "STA";
  json += "\",\"uptime_ms\":"; json += String(millis());
  json += ",\"oled_ok\":"; json += oledOk ? "true" : "false";
  json += "}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", json);
}
void recibirEstado() {
  String id = server.arg("id");
  if (id.length() != 1 || id[0] < '1' || id[0] > '6') {
    server.send(400, "application/json", "{\"error\":\"id debe ser un entero entre 1 y 6\"}");
    return;
  }
  if (!oledOk) {
    server.send(503, "application/json", "{\"error\":\"OLED no disponible; revisa pines y cableado\"}");
    return;
  }
  estadoActual = static_cast<EstadoRobot>(id[0] - '1');
  mostrarEstado(estadoActual);
  enviarEstado();
}
void iniciarAP() {
  modoAP = true;
  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(AP_SSID, AP_PASSWORD)) {
    Serial.println("ERROR: no se pudo crear la red MINIBOT.");
    return;
  }
  Serial.print("Red Wi-Fi: "); Serial.println(AP_SSID);
  Serial.print("Dashboard: http://"); Serial.println(WiFi.softAPIP());
}
void actualizarWifi() {
  if (modoAP) return;
  if (WiFi.status() == WL_CONNECTED) {
    if (!ipAnunciada) {
      Serial.print("Dashboard: http://"); Serial.println(WiFi.localIP());
      ipAnunciada = true;
    }
    inicioWifi = millis();
  } else {
    ipAnunciada = false;
    if (millis() - inicioWifi >= 15000UL) {
      Serial.println("Sin conexión a la red configurada. Activando red MINIBOT.");
      iniciarAP();
    }
  }
}
void setup() {
  Serial.begin(115200);
  // El S3 requiere definir primero los dos pines de su montaje.
  if (SDA_PIN >= 0 && SCL_PIN >= 0) {
    Wire.begin(SDA_PIN, SCL_PIN);
    // Comprueba ACK antes de inicializar: display.begin no detecta todos los fallos de cableado.
    Wire.beginTransmission(OLED_ADDRESS);
    bool responde = Wire.endTransmission() == 0;
    oledOk = responde && display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS);
  }
  if (oledOk) {
    roboEyes.begin(SCREEN_WIDTH, SCREEN_HEIGHT, 60);
    roboEyes.setWidth(36, 36);
    roboEyes.setHeight(30, 30);
    roboEyes.setBorderradius(8, 8);
    roboEyes.setSpacebetween(12);
    mostrarEstado(IDLE);
  } else {
    Serial.println("OLED no disponible. Revisa SDA_PIN, SCL_PIN, 0x3C y cableado.");
  }
  if (USAR_RED_PROPIA) iniciarAP();
  else {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    inicioWifi = millis();
    Serial.println("Conectando a Wi-Fi (sin detener la animación)...");
  }
  server.on("/", HTTP_GET, []() {
    server.sendHeader("Cache-Control", "no-store");
    server.send_P(200, "text/html; charset=utf-8", DASHBOARD_HTML);
  });
  server.on("/status", HTTP_GET, enviarEstado);
  server.on("/state", HTTP_POST, recibirEstado);
  server.onNotFound([]() {
    server.send(404, "application/json", "{\"error\":\"Ruta no encontrada\"}");
  });
  server.begin();
  Serial.println("1=IDLE 2=BUSCANDO 3=ENCONTRADO 4=ALERTA 5=ERROR 6=PROPIO");
}
void loop() {
  if (oledOk) {
    roboEyes.update();
    leerComandoSerial();
  }
  server.handleClient();
  actualizarWifi();
}
