$dir = "$env:USERPROFILE\Documents\Arduino\petfinal"
New-Item -ItemType Directory -Force -Path $dir | Out-Null
$p = "$dir\petfinal.ino"

$codigo = @'
#include "esp_camera.h"
#include <WiFi.h>
#include "esp_http_server.h"
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

// ============================================================================
// 1. MAPEO DE PINES (ESP32-S3)
// ============================================================================
#define PWDN_GPIO_NUM     -1
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM     15
#define SIOD_GPIO_NUM      4
#define SIOC_GPIO_NUM      5
#define Y9_GPIO_NUM       16
#define Y8_GPIO_NUM       17
#define Y7_GPIO_NUM       18
#define Y6_GPIO_NUM       12
#define Y5_GPIO_NUM       10
#define Y4_GPIO_NUM        8
#define Y3_GPIO_NUM        9
#define Y2_GPIO_NUM       11
#define VSYNC_GPIO_NUM     6
#define HREF_GPIO_NUM      7
#define PCLK_GPIO_NUM     13

// OLED SH1106 (I2C)
#define OLED_SDA_PIN       1
#define OLED_SCL_PIN       2
Adafruit_SH1106G display(128, 64, &Wire, -1);

// LED RGB HXJ (Cátodo común)
#define LED_R_PIN         14
#define LED_G_PIN         41
#define LED_B_PIN         42

// Servos SG90 en canales LEDC dedicados 6 y 7 (12 bits)
#define SERVO_PAN_PIN     47
#define SERVO_TILT_PIN    21
#define SERVO_PAN_CH       6
#define SERVO_TILT_CH      7

// Buzzer y HC-SR04
#define BUZZER_PIN        38
#define HCSR04_TRIG_PIN   39
#define HCSR04_ECHO_PIN   40
const bool BUZZER_ES_ACTIVO = false;

// Red Wi-Fi AP
const char* AP_SSID = "MINIBOT-EDGE";
const char* AP_PASS = "minibot123";

// ============================================================================
// 2. VARIABLES DE ESTADO
// ============================================================================
enum EstadoMascota { NORMAL, FELIZ, ASUSTADO };
EstadoMascota estadoActual = NORMAL;
EstadoMascota estadoAnterior = NORMAL;

int panActual = 90, panObjetivo = 90;
int tiltActual = 90, tiltObjetivo = 90;
float distanciaCm = -1.0;
bool ladoEvasionIzq = true;

unsigned long tSensor = 0, tServo = 0, tOled = 0, tParpadeo = 0;
bool ojosCerrados = false, turnoServoPan = true;
httpd_handle_t web_httpd = NULL;

// ============================================================================
// 3. FUNCIONES DE HARDWARE (12 BITS EN SERVOS)
// ============================================================================
void moverServoCanal(int canal, int angulo) {
  angulo = constrain(angulo, 0, 180);
  uint32_t pulsoUs = map(angulo, 0, 180, 500, 2400);
  uint32_t duty = (pulsoUs * 4095UL) / 20000UL;
  ledcWriteChannel(canal, duty);
}

void setRGB(uint8_t r, uint8_t g, uint8_t b) {
  analogWrite(LED_R_PIN, r);
  analogWrite(LED_G_PIN, g);
  analogWrite(LED_B_PIN, b);
}

void tonoBuzzer(int freq, int duracionMs) {
  if (BUZZER_ES_ACTIVO) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(duracionMs);
    digitalWrite(BUZZER_PIN, LOW);
  } else {
    tone(BUZZER_PIN, freq, duracionMs);
  }
}

float leerDistanciaCm() {
  digitalWrite(HCSR04_TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(HCSR04_TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(HCSR04_TRIG_PIN, LOW);

  unsigned long duracion = pulseIn(HCSR04_ECHO_PIN, HIGH, 20000);
  if (duracion == 0) return -1.0;
  return (duracion * 0.0343f) / 2.0f;
}

void dibujarOjos() {
  display.clearDisplay();
  int offsetX = map(panActual, 30, 150, 10, -10);
  int offsetY = map(tiltActual, 50, 130, -6, 6);
  int ojoIzqX = 42 + offsetX;
  int ojoDerX = 86 + offsetX;
  int ojoY    = 32 + offsetY;

  if (ojosCerrados) {
    display.fillRoundRect(ojoIzqX - 14, ojoY - 2, 28, 4, 2, SH110X_WHITE);
    display.fillRoundRect(ojoDerX - 14, ojoY - 2, 28, 4, 2, SH110X_WHITE);
  } else if (estadoActual == FELIZ) {
    display.fillCircle(ojoIzqX, ojoY + 2, 15, SH110X_WHITE);
    display.fillCircle(ojoIzqX, ojoY + 9, 14, SH110X_BLACK);
    display.fillCircle(ojoDerX, ojoY + 2, 15, SH110X_WHITE);
    display.fillCircle(ojoDerX, ojoY + 9, 14, SH110X_BLACK);
  } else if (estadoActual == ASUSTADO) {
    display.fillCircle(ojoIzqX, ojoY, 17, SH110X_WHITE);
    display.fillCircle(ojoIzqX, ojoY, 5, SH110X_BLACK);
    display.fillCircle(ojoDerX, ojoY, 17, SH110X_WHITE);
    display.fillCircle(ojoDerX, ojoY, 5, SH110X_BLACK);
  } else {
    display.fillRoundRect(ojoIzqX - 13, ojoY - 15, 26, 30, 8, SH110X_WHITE);
    display.fillCircle(ojoIzqX - 4, ojoY - 6, 3, SH110X_BLACK);
    display.fillRoundRect(ojoDerX - 13, ojoY - 15, 26, 30, 8, SH110X_WHITE);
    display.fillCircle(ojoDerX - 4, ojoY - 6, 3, SH110X_BLACK);
  }

  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(2, 0);
  if (distanciaCm > 0) {
    display.print(distanciaCm, 0);
    display.print("cm");
  } else {
    display.print("--");
  }
  display.setCursor(76, 0);
  if (estadoActual == ASUSTADO) display.print("EVITAR");
  else if (estadoActual == FELIZ) display.print("FELIZ");
  else display.print("CALMA");
  display.display();
}

// ============================================================================
// 4. SERVIDOR WEB ESTILO TAMAGOTCHI RETRO 90s
// ============================================================================
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="es">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>MINIBOT Tamagotchi</title>
  <style>
    * { box-sizing: border-box; user-select: none; -webkit-tap-highlight-color: transparent; }
    body {
      margin: 0;
      min-height: 100vh;
      display: flex;
      flex-direction: column;
      align-items: center;
      justify-content: center;
      padding: 16px 12px;
      font-family: "Courier New", Courier, monospace;
      background: radial-gradient(circle at top, #ffe6f2 0%, #c8f4f9 55%, #b8e1ff 100%);
      color: #2d1b36;
    }

    .ring {
      width: 34px;
      height: 22px;
      border: 6px solid #cbd5e1;
      border-bottom: none;
      border-radius: 18px 18px 0 0;
      margin-bottom: -4px;
      box-shadow: inset 0 2px 3px rgba(0,0,0,0.2);
    }

    .shell {
      width: 100%;
      max-width: 390px;
      background: linear-gradient(145deg, #ff7eb9 0%, #ff5ca8 60%, #e03e8c 100%);
      border-radius: 48% 48% 44% 44% / 38% 38% 34% 34%;
      padding: 26px 22px 28px;
      border: 4px solid #b8256c;
      box-shadow:
        0 18px 35px rgba(184, 37, 108, 0.35),
        inset 0 8px 14px rgba(255, 255, 255, 0.45),
        inset 0 -10px 18px rgba(145, 20, 80, 0.45);
      text-align: center;
      position: relative;
    }

    .logo {
      font-weight: 900;
      font-size: 20px;
      letter-spacing: 3px;
      color: #fff3b0;
      text-shadow: 2px 2px 0 #9d174d, -1px -1px 0 #9d174d;
      margin: 2px 0 12px;
    }

    .bezel {
      background: #4cc9f0;
      border: 4px solid #2b7a9b;
      border-radius: 26px;
      padding: 12px;
      box-shadow: inset 0 4px 8px rgba(0,0,0,0.25);
    }

    .lcd {
      background-color: #9bbc0f;
      background-image:
        linear-gradient(rgba(15, 56, 15, 0.08) 1px, transparent 1px),
        linear-gradient(90deg, rgba(15, 56, 15, 0.08) 1px, transparent 1px);
      background-size: 4px 4px;
      border: 4px solid #306230;
      border-radius: 14px;
      padding: 8px;
      box-shadow: inset 0 4px 10px rgba(15, 56, 15, 0.45);
      color: #0f380f;
    }

    .lcd-icons {
      display: flex;
      justify-content: space-around;
      font-size: 15px;
      padding-bottom: 6px;
      border-bottom: 2px dashed rgba(15, 56, 15, 0.35);
      margin-bottom: 6px;
    }
    .icon { opacity: 0.25; transition: opacity 0.2s, transform 0.2s; }
    .icon.active { opacity: 1; transform: scale(1.18); }

    .cam-wrap {
      position: relative;
      border: 3px solid #306230;
      border-radius: 8px;
      overflow: hidden;
      background: #8bac0f;
    }
    img {
      width: 100%;
      display: block;
      filter: contrast(1.08) sepia(0.18) hue-rotate(25deg);
    }

    .lcd-status {
      display: flex;
      justify-content: space-between;
      align-items: center;
      margin-top: 7px;
      font-size: 13px;
      font-weight: 900;
      letter-spacing: 0.5px;
    }

    #subtitulo {
      margin-top: 6px;
      padding: 5px 6px;
      background: rgba(15, 56, 15, 0.12);
      border-radius: 6px;
      font-size: 12px;
      font-weight: 700;
      min-height: 28px;
      display: flex;
      align-items: center;
      justify-content: center;
    }

    .abc-row {
      display: flex;
      justify-content: center;
      gap: 22px;
      margin-top: 16px;
    }
    .abc-wrap {
      display: flex;
      flex-direction: column;
      align-items: center;
      gap: 4px;
    }
    .btn-round {
      width: 48px;
      height: 48px;
      border-radius: 50%;
      border: 3px solid #b45309;
      background: radial-gradient(circle at 35% 30%, #fde047, #f59e0b);
      box-shadow: 0 5px 0 #92400e, 0 8px 12px rgba(0,0,0,0.3);
      cursor: pointer;
      font-size: 18px;
      display: flex;
      align-items: center;
      justify-content: center;
      transition: transform 0.08s, box-shadow 0.08s;
    }
    .btn-round:active {
      transform: translateY(4px);
      box-shadow: 0 1px 0 #92400e, 0 3px 6px rgba(0,0,0,0.3);
    }
    .abc-wrap:nth-child(2) { margin-top: 10px; }
    .btn-label {
      font-size: 11px;
      font-weight: 900;
      color: #fff3b0;
      text-shadow: 1px 1px 0 #9d174d;
    }

    .extras {
      margin-top: 14px;
      display: flex;
      justify-content: center;
      gap: 8px;
      flex-wrap: wrap;
    }
    .pill {
      border: 2px solid #9d174d;
      background: #fff3b0;
      color: #831843;
      font-family: inherit;
      font-weight: 900;
      font-size: 12px;
      padding: 6px 11px;
      border-radius: 99px;
      box-shadow: 0 3px 0 #9d174d;
      cursor: pointer;
    }
    .pill:active { transform: translateY(2px); box-shadow: 0 1px 0 #9d174d; }
    .pill.off { background: #e2e8f0; color: #475569; border-color: #475569; box-shadow: 0 3px 0 #475569; }
  </style>
</head>
<body>
  <div class="ring"></div>
  <div class="shell">
    <div class="logo">MINIBOT-97</div>

    <div class="bezel">
      <div class="lcd">
        <div class="lcd-icons">
          <span id="ic-calma" class="icon active" title="Calma">&#9786;</span>
          <span id="ic-feliz" class="icon" title="Feliz">&#9829;</span>
          <span id="ic-juego" class="icon" title="Juego">&#9834;</span>
          <span id="ic-alerta" class="icon" title="Alerta">&#9888;</span>
        </div>

        <div class="cam-wrap">
          <img id="stream" src="">
        </div>

        <div class="lcd-status">
          <span>DIST:<span id="dist">--</span>cm</span>
          <span>EST:<span id="est">NORMAL</span></span>
        </div>

        <div id="subtitulo">PRESIONA UN BOTON AMARILLO</div>
      </div>
    </div>

    <div class="abc-row">
      <div class="abc-wrap">
        <button class="btn-round" onclick="accionSaludar()" aria-label="Saludar">&#128075;</button>
        <span class="btn-label">HOLA</span>
      </div>
      <div class="abc-wrap">
        <button class="btn-round" onclick="accionMimo()" aria-label="Mimos">&#10084;</button>
        <span class="btn-label">MIMO</span>
      </div>
      <div class="abc-wrap">
        <button class="btn-round" onclick="accionRisa()" aria-label="Cosquillas">&#10024;</button>
        <span class="btn-label">JUGAR</span>
      </div>
    </div>

    <div class="extras">
      <button class="pill" onclick="accionBostezo()">&#128164; BOSTEZAR</button>
      <button id="btnAuto" class="pill" onclick="toggleAuto()">&#128266; VOZ AUTO: ON</button>
    </div>
  </div>

  <script>
    document.getElementById('stream').src = window.location.protocol + '//' + window.location.hostname + ':81/stream';

    let audioCtx = null;
    let vozAuto = true;
    let ultimoEstado = 'NORMAL';

    function initAudio() {
      if (!audioCtx) audioCtx = new (window.AudioContext || window.webkitAudioContext)();
      if (audioCtx.state === 'suspended') audioCtx.resume();
    }

    function iluminarIcono(id) {
      document.querySelectorAll('.icon').forEach(el => el.classList.remove('active'));
      const el = document.getElementById(id);
      if (el) el.classList.add('active');
    }

    function tocarNotas(notas) {
      initAudio();
      let t = audioCtx.currentTime;
      notas.forEach(n => {
        const osc = audioCtx.createOscillator();
        const gain = audioCtx.createGain();
        osc.type = n.tipo || 'square';
        osc.frequency.setValueAtTime(n.f1, t);
        if (n.f2) osc.frequency.exponentialRampToValueAtTime(n.f2, t + n.dur);
        gain.gain.setValueAtTime(0.001, t);
        gain.gain.exponentialRampToValueAtTime(0.16, t + 0.015);
        gain.gain.exponentialRampToValueAtTime(0.001, t + n.dur);
        osc.connect(gain);
        gain.connect(audioCtx.destination);
        osc.start(t);
        osc.stop(t + n.dur + 0.01);
        t += n.dur + (n.pausa || 0.025);
      });
    }

    function decirTierno(texto, notas, iconoId) {
      if (iconoId) iluminarIcono(iconoId);
      document.getElementById('subtitulo').innerText = '"' + texto.toUpperCase() + '"';
      tocarNotas(notas);
      if ('speechSynthesis' in window) {
        try {
          window.speechSynthesis.cancel();
          const u = new SpeechSynthesisUtterance(texto);
          u.lang = 'es-MX';
          u.pitch = 1.8;
          u.rate = 1.15;
          window.speechSynthesis.speak(u);
        } catch(e) {}
      }
    }

    function accionSaludar() {
      fetch('/cmd?greet=1');
      decirTierno('¡Hola! Qué gusto verte', [
        { f1: 523, f2: 784, dur: 0.11 },
        { f1: 784, f2: 1046, dur: 0.15, pausa: 0.03 },
        { f1: 880, f2: 1175, dur: 0.19 }
      ], 'ic-feliz');
    }

    function accionMimo() {
      fetch('/cmd?greet=1');
      decirTierno('Mmm, qué bonito se siente', [
        { f1: 440, f2: 587, dur: 0.18, tipo: 'triangle' },
        { f1: 587, f2: 523, dur: 0.20, tipo: 'triangle' },
        { f1: 523, f2: 698, dur: 0.24, tipo: 'triangle' }
      ], 'ic-feliz');
    }

    function accionRisa() {
      decirTierno('¡Jijiji, me haces cosquillas!', [
        { f1: 700, f2: 950, dur: 0.07 },
        { f1: 780, f2: 1050, dur: 0.07 },
        { f1: 850, f2: 1180, dur: 0.07 },
        { f1: 950, f2: 1320, dur: 0.11 }
      ], 'ic-juego');
    }

    function accionBostezo() {
      decirTierno('Uaaah... tengo sueño', [
        { f1: 660, f2: 330, dur: 0.38, tipo: 'triangle' },
        { f1: 330, f2: 260, dur: 0.28, tipo: 'triangle' }
      ], 'ic-calma');
    }

    function toggleAuto() {
      initAudio();
      vozAuto = !vozAuto;
      const b = document.getElementById('btnAuto');
      b.innerHTML = vozAuto ? '&#128266; VOZ AUTO: ON' : '&#128263; VOZ AUTO: OFF';
      b.classList.toggle('off', !vozAuto);
    }

    setInterval(() => {
      fetch('/status').then(r => r.json()).then(d => {
        document.getElementById('dist').innerText = d.dist > 0 ? d.dist.toFixed(0) : '--';
        document.getElementById('est').innerText = d.state;

        if (d.state === 'EVITANDO') iluminarIcono('ic-alerta');
        else if (d.state === 'FELIZ') iluminarIcono('ic-feliz');
        else iluminarIcono('ic-calma');

        if (vozAuto && d.state !== ultimoEstado) {
          ultimoEstado = d.state;
          if (d.state === 'EVITANDO') {
            decirTierno('¡Ay! Muy cerca, espacio por favor', [
              { f1: 980, f2: 520, dur: 0.12 },
              { f1: 760, f2: 380, dur: 0.16 }
            ], 'ic-alerta');
          } else if (d.state === 'FELIZ') {
            decirTierno('¡Hola amiguito!', [
              { f1: 600, f2: 900, dur: 0.12 },
              { f1: 900, f2: 1150, dur: 0.16 }
            ], 'ic-feliz');
          }
        }
      }).catch(()=>{});
    }, 500);
  </script>
</body>
</html>
)rawliteral";

static esp_err_t index_handler(httpd_req_t *req) {
  httpd_resp_set_type(req, "text/html");
  return httpd_resp_send(req, INDEX_HTML, HTTPD_RESP_USE_STRLEN);
}

static esp_err_t cmd_handler(httpd_req_t *req) {
  char buf[64];
  if (httpd_req_get_url_query_str(req, buf, sizeof(buf)) == ESP_OK) {
    char val[16];
    if (httpd_query_key_value(buf, "greet", val, sizeof(val)) == ESP_OK) {
      estadoActual = FELIZ;
      setRGB(0, 180, 40);
      tonoBuzzer(1200, 90);
      tiltObjetivo = 105;
      panObjetivo = 90;
    }
  }
  httpd_resp_send(req, "OK", 2);
  return ESP_OK;
}

static esp_err_t status_handler(httpd_req_t *req) {
  char json[64];
  const char* nombreEstado = (estadoActual == FELIZ) ? "FELIZ" : (estadoActual == ASUSTADO ? "EVITANDO" : "NORMAL");
  snprintf(json, sizeof(json), "{\"dist\":%.1f,\"state\":\"%s\"}", distanciaCm, nombreEstado);
  httpd_resp_set_type(req, "application/json");
  return httpd_resp_send(req, json, HTTPD_RESP_USE_STRLEN);
}

static esp_err_t stream_handler(httpd_req_t *req) {
  camera_fb_t *fb = NULL;
  esp_err_t res = ESP_OK;
  char part_buf[64];
  res = httpd_resp_set_type(req, "multipart/x-mixed-replace;boundary=frame");
  if (res != ESP_OK) return res;

  while (true) {
    fb = esp_camera_fb_get();
    if (!fb) { res = ESP_FAIL; }
    else {
      size_t hlen = snprintf(part_buf, 64, "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n", fb->len);
      res = httpd_resp_send_chunk(req, "--frame\r\n", 9);
      if (res == ESP_OK) res = httpd_resp_send_chunk(req, part_buf, hlen);
      if (res == ESP_OK) res = httpd_resp_send_chunk(req, (const char *)fb->buf, fb->len);
      if (res == ESP_OK) res = httpd_resp_send_chunk(req, "\r\n", 2);
      esp_camera_fb_return(fb);
    }
    if (res != ESP_OK) break;
  }
  return res;
}

void iniciarServidores() {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.server_port = 80;
  httpd_uri_t u_idx = { "/", HTTP_GET, index_handler, NULL };
  httpd_uri_t u_cmd = { "/cmd", HTTP_GET, cmd_handler, NULL };
  httpd_uri_t u_sts = { "/status", HTTP_GET, status_handler, NULL };
  if (httpd_start(&web_httpd, &config) == ESP_OK) {
    httpd_register_uri_handler(web_httpd, &u_idx);
    httpd_register_uri_handler(web_httpd, &u_cmd);
    httpd_register_uri_handler(web_httpd, &u_sts);
  }

  httpd_handle_t stream_httpd = NULL;
  httpd_config_t s_config = HTTPD_DEFAULT_CONFIG();
  s_config.server_port = 81;
  s_config.ctrl_port = 32769;
  httpd_uri_t u_str = { "/stream", HTTP_GET, stream_handler, NULL };
  if (httpd_start(&stream_httpd, &s_config) == ESP_OK) {
    httpd_register_uri_handler(stream_httpd, &u_str);
  }
}

// ============================================================================
// 5. SETUP Y LOOP PRINCIPAL
// ============================================================================
void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("\n[1/5] Iniciando LED, Buzzer y OLED...");

  pinMode(LED_R_PIN, OUTPUT);
  pinMode(LED_G_PIN, OUTPUT);
  pinMode(LED_B_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  setRGB(0, 30, 120);

  pinMode(HCSR04_TRIG_PIN, OUTPUT);
  pinMode(HCSR04_ECHO_PIN, INPUT_PULLDOWN);

  Wire.begin(OLED_SDA_PIN, OLED_SCL_PIN);
  if (display.begin(0x3C, true)) {
    dibujarOjos();
  }

  Serial.println("[2/5] Iniciando Camara OV2640...");
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer   = LEDC_TIMER_0;
  config.pin_d0       = Y2_GPIO_NUM;
  config.pin_d1       = Y3_GPIO_NUM;
  config.pin_d2       = Y4_GPIO_NUM;
  config.pin_d3       = Y5_GPIO_NUM;
  config.pin_d4       = Y6_GPIO_NUM;
  config.pin_d5       = Y7_GPIO_NUM;
  config.pin_d6       = Y8_GPIO_NUM;
  config.pin_d7       = Y9_GPIO_NUM;
  config.pin_xclk     = XCLK_GPIO_NUM;
  config.pin_pclk     = PCLK_GPIO_NUM;
  config.pin_vsync    = VSYNC_GPIO_NUM;
  config.pin_href     = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn     = PWDN_GPIO_NUM;
  config.pin_reset    = RESET_GPIO_
