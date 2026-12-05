#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <FluxGarage_RoboEyes.h>
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDRESS 0x3C
// Definición de pines I2C para el ESP32 clásico
#define SDA_PIN 21
#define SCL_PIN 22
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
RoboEyes<Adafruit_SSD1306> roboEyes(display);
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
void limpiarEfectos() {
 roboEyes.setIdleMode(OFF, 2, 2);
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
void setup() {
 Serial.begin(115200);
 delay(500);
 // Inicializar Wire indicando explícitamente los pines del ESP32 clásico
 Wire.begin(SDA_PIN, SCL_PIN);
 if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
 Serial.println("ERROR: OLED no detectado");
 while (true) {}
 }
 roboEyes.begin(SCREEN_WIDTH, SCREEN_HEIGHT, 60);

 // Geometría de los ojos
 roboEyes.setWidth(36, 36);
 roboEyes.setHeight(30, 30);
 roboEyes.setBorderradius(8, 8);
 roboEyes.setSpacebetween(12);

 roboEyes.setAutoblinker(ON, 3, 2);

 Serial.println("RoboEyes listo en ESP32");
 Serial.println("Comandos: 1=IDLE | 2=BUSCANDO | 3=ENCONTRADO | 4=ALERTA | 5=ERROR | 6=PROPIO");

 mostrarEstado(IDLE);
}
void loop() {
 roboEyes.update(); // Mantiene la animación fluida (obligatorio)
 leerComandoSerial(); // Revisa si mandaste un número por el Monitor Serial
}