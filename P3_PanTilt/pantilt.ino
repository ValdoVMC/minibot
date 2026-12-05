
#include <Arduino.h>
#include <ESP32Servo.h>

// ==========================================
// PRACTICA 3 - MINIBOT EDGE AI
// ESP32-S3 + 2 SERVOMOTORES SG90
// ==========================================

// ==========================================
// 1. CONFIGURACION DE SERVOS
// ==========================================

Servo servoPan;
Servo servoTilt;

// Pines reales
const int PIN_PAN = 4;
const int PIN_TILT = 5;

// Inversion de direccion
const bool INVERTIR_PAN = false;
const bool INVERTIR_TILT = true;

// ==========================================
// 2. LIMITES Y CALIBRACION
// ==========================================

// PAN: valores de ejemplo.
// Usarlos solo despues de verificar
// que el soporte permite este recorrido.

const int PAN_MIN = 30;
const int PAN_HOME = 90;
const int PAN_MAX = 150;

// TILT: rango conservador
const int TILT_MIN = 70;
const int TILT_HOME = 90;
const int TILT_MAX = 110;

// Margen para presets
const int MARGEN = 10;

// ==========================================
// 3. POSICIONES
// ==========================================

int panActual = PAN_HOME;
int tiltActual = TILT_HOME;

int panObjetivo = PAN_HOME;
int tiltObjetivo = TILT_HOME;

// Movimiento manual
const int PASO_MANUAL = 2;

// Velocidad de movimiento
const unsigned long VELOCIDAD_MS = 15;
unsigned long ultimoMovimiento = 0;

// ==========================================
// 4. ERROR X/Y
// ==========================================

const int ZONA_MUERTA = 20;
const int PASO_CORRECCION = 2;

// ==========================================
// 5. PRUEBA DE ESTABILIDAD
// ==========================================

bool pruebaActiva = false;
bool esperando = false;

unsigned long inicioPrueba = 0;
unsigned long inicioEspera = 0;

const unsigned long DURACION_PRUEBA = 180000UL;
const unsigned long PAUSA_PRESET = 500;

int pasoPrueba = 0;
int ciclos = 0;

// ==========================================
// 6. APLICAR POSICION
// ==========================================

void aplicarPosicion() {

    panActual = constrain(
       panActual,
       PAN_MIN,
       PAN_MAX
    );

    tiltActual = constrain(
       tiltActual,
       TILT_MIN,
       TILT_MAX
    );

    int panFisico = panActual;
    int tiltFisico = tiltActual;

    if (INVERTIR_PAN) {
      panFisico = 180 - panActual;
    }

    if (INVERTIR_TILT) {
      tiltFisico = 180 - tiltActual;
    }

    servoPan.write(panFisico);
    servoTilt.write(tiltFisico);
}

// ==========================================
// 7. MOVIMIENTO SUAVE
// ==========================================

void moverSuave(int pan, int tilt) {

    panObjetivo = constrain(
       pan,
       PAN_MIN,
       PAN_MAX
    );

    tiltObjetivo = constrain(
       tilt,
       TILT_MIN,
       TILT_MAX
    );

    Serial.printf(
       "Objetivo PAN: %d | TILT: %d\n",
       panObjetivo,
       tiltObjetivo
    );
}

// ==========================================
// 8. ACTUALIZAR MOVIMIENTO
// ==========================================

void actualizarMovimiento() {

    unsigned long ahora = millis();

    if (ahora - ultimoMovimiento < VELOCIDAD_MS) {
      return;
    }

    ultimoMovimiento = ahora;

    bool cambio = false;

    // PAN
    if (panActual < panObjetivo) {
      panActual++;
      cambio = true;
    }
    else if (panActual > panObjetivo) {
      panActual--;
      cambio = true;
    }

    // TILT
    if (tiltActual < tiltObjetivo) {
      tiltActual++;
      cambio = true;
    }
    else if (tiltActual > tiltObjetivo) {
      tiltActual--;
      cambio = true;
    }

    if (cambio) {
      aplicarPosicion();
    }
}

// ==========================================
// 9. COMPROBAR MOVIMIENTO TERMINADO
// ==========================================

bool movimientoTerminado() {

    return (
      panActual == panObjetivo &&
      tiltActual == tiltObjetivo
    );
}

// ==========================================
// 10. PRESETS OBLIGATORIOS
// ==========================================

// CENTER
void irCentro() {

    Serial.println("CENTER");

    moverSuave(
       PAN_HOME,
       TILT_HOME
    );
}

// LEFT
void irIzquierda() {

    Serial.println("LEFT");

    moverSuave(
       PAN_MIN + MARGEN,
       TILT_HOME
    );
}

// RIGHT
void irDerecha() {

    Serial.println("RIGHT");

    moverSuave(
       PAN_MAX - MARGEN,
       TILT_HOME
    );
}

// UP
void mirarArriba() {

    Serial.println("UP");

    moverSuave(
       PAN_HOME,
       TILT_MAX - MARGEN
    );
}

// DOWN
void mirarAbajo() {

    Serial.println("DOWN");

    moverSuave(
       PAN_HOME,
       TILT_MIN + MARGEN
    );
}

// ==========================================
// 11. ERROR X/Y SIMULADO
// ==========================================

void corregirPorError(int errorX, int errorY) {

    Serial.printf(
       "ERROR X=%d | Y=%d\n",
       errorX,
       errorY
    );

    int nuevoPan = panObjetivo;
    int nuevoTilt = tiltObjetivo;

    // Correccion horizontal
    if (errorX > ZONA_MUERTA) {
      nuevoPan += PASO_CORRECCION;
    }
    else if (errorX < -ZONA_MUERTA) {
      nuevoPan -= PASO_CORRECCION;
    }

    // Correccion vertical
    if (errorY > ZONA_MUERTA) {
      nuevoTilt -= PASO_CORRECCION;
    }
    else if (errorY < -ZONA_MUERTA) {
      nuevoTilt += PASO_CORRECCION;
    }

    // Zona muerta
    if (
      abs(errorX) <= ZONA_MUERTA &&
      abs(errorY) <= ZONA_MUERTA
    ) {

        Serial.println(
           "ZONA MUERTA: SIN CORRECCION"
        );

        return;
    }

    moverSuave(nuevoPan, nuevoTilt);
}

// ==========================================
// 12. MOSTRAR ESTADO
// ==========================================

void mostrarEstado() {

    Serial.printf(
       "PAN actual=%d | objetivo=%d\n",
       panActual,
       panObjetivo
    );

    Serial.printf(
       "TILT actual=%d | objetivo=%d\n",
       tiltActual,
       tiltObjetivo
    );
}

// ==========================================
// 13. MOSTRAR LIMITES
// ==========================================

void mostrarLimites() {

    Serial.println("===== LIMITES =====");

    Serial.printf(
       "PAN_MIN: %d\n", PAN_MIN
    );

    Serial.printf(
       "PAN_HOME: %d\n", PAN_HOME
    );

    Serial.printf(
       "PAN_MAX: %d\n", PAN_MAX
    );

    Serial.printf(
       "TILT_MIN: %d\n", TILT_MIN
    );

    Serial.printf(
       "TILT_HOME: %d\n", TILT_HOME
    );

    Serial.printf(
       "TILT_MAX: %d\n", TILT_MAX
    );
}

// ==========================================
// 14. INICIAR ESTABILIDAD
// ==========================================

void iniciarEstabilidad() {

    pruebaActiva = true;
    esperando = false;

    inicioPrueba = millis();

    pasoPrueba = 0;
    ciclos = 0;

    Serial.println();
    Serial.println("PRUEBA DE ESTABILIDAD");
    Serial.println("DURACION: 3 MINUTOS");
    Serial.println("PRESIONE X PARA CANCELAR");

    irCentro();
}

// ==========================================
// 15. FINALIZAR ESTABILIDAD
// ==========================================

void finalizarEstabilidad(bool cancelada) {

    pruebaActiva = false;
    esperando = false;

    irCentro();

    if (cancelada) {
      Serial.println("PRUEBA CANCELADA");
    }
    else {
      Serial.println("PRUEBA FINALIZADA");
    }

    Serial.printf(
       "Ciclos completos: %d\n",
       ciclos
    );

    Serial.println("REGRESANDO A HOME");
}

// ==========================================
// 16. ACTUALIZAR ESTABILIDAD
// ==========================================

void actualizarEstabilidad() {

    if (!pruebaActiva) {
      return;
    }

    unsigned long ahora = millis();

    if (
      ahora - inicioPrueba >= DURACION_PRUEBA
    ) {

        finalizarEstabilidad(false);
        return;
    }

    if (!movimientoTerminado()) {
      esperando = false;
      return;
    }

    if (!esperando) {

        inicioEspera = ahora;
        esperando = true;

        return;
    }

    if (
      ahora - inicioEspera < PAUSA_PRESET
    ) {
      return;
    }

    esperando = false;

    pasoPrueba++;

    if (pasoPrueba > 8) {

        pasoPrueba = 0;
        ciclos++;

        Serial.printf(
           "Ciclo: %d\n",
           ciclos
        );
    }

    switch (pasoPrueba) {

        case 0:
          irCentro();
          break;

        case 1:
          irIzquierda();
          break;

        case 2:
          irCentro();
          break;

        case 3:
          irDerecha();
          break;

        case 4:
          irCentro();
          break;

        case 5:
          mirarArriba();
          break;

        case 6:
          irCentro();
          break;

        case 7:
          mirarAbajo();
          break;

        case 8:
          irCentro();
          break;
    }
}

// ==========================================
// 17. MENU SERIAL
// ==========================================

void mostrarMenu() {

    Serial.println();
    Serial.println("==============================");
    Serial.println("    MINIBOT PAN / TILT");
    Serial.println("==============================");

    Serial.println("MOVIMIENTO MANUAL:");
    Serial.println("a = PAN izquierda");
    Serial.println("d = PAN derecha");
    Serial.println("w = TILT arriba");
    Serial.println("s = TILT abajo");

    Serial.println();

    Serial.println("PRESETS:");
    Serial.println("c = CENTER / HOME");
    Serial.println("1 = LEFT");
    Serial.println("2 = RIGHT");
    Serial.println("3 = UP");
    Serial.println("4 = DOWN");

    Serial.println();

    Serial.println("ERROR SIMULADO:");
    Serial.println("5 = Error X +80");
    Serial.println("6 = Error X -80");
    Serial.println("7 = Error Y +60");
    Serial.println("8 = Error Y -60");
    Serial.println("9 = Zona muerta +5,-8");

    Serial.println();

    Serial.println("PRUEBAS:");
    Serial.println("t = Estabilidad 3 minutos");
    Serial.println("x = Cancelar / HOME");
    Serial.println("p = Mostrar posicion");
    Serial.println("l = Mostrar limites");
    Serial.println("h = Mostrar menu");

    Serial.println("==============================");
}

// ==========================================
// 18. PROCESAR COMANDOS
// ==========================================

void procesarComando(char comando) {

    if (comando == 'x') {

        if (pruebaActiva) {
          finalizarEstabilidad(true);
        }
        else {
          irCentro();
        }

        return;
    }

    if (comando == 'h') {
      mostrarMenu();
      return;
    }

    if (pruebaActiva) {

        Serial.println(
           "Prueba activa. Use x para cancelar."
        );

        return;
    }

    switch (comando) {

        case 'a':
          moverSuave(
             panObjetivo - PASO_MANUAL,
             tiltObjetivo
          );
          break;

        case 'd':
          moverSuave(
             panObjetivo + PASO_MANUAL,
             tiltObjetivo
          );
          break;

        case 'w':
          moverSuave(
    panObjetivo,
    tiltObjetivo + PASO_MANUAL
  );
  break;

case 's':
  moverSuave(
     panObjetivo,
     tiltObjetivo - PASO_MANUAL
  );
  break;

case 'c':
  irCentro();
  break;

case '1':
  irIzquierda();
  break;

case '2':
  irDerecha();
  break;

case '3':
  mirarArriba();
  break;

case '4':
  mirarAbajo();
  break;

case '5':
  corregirPorError(80, 0);
  break;

case '6':
  corregirPorError(-80, 0);
  break;

case '7':
  corregirPorError(0, 60);
  break;

case '8':
  corregirPorError(0, -60);
  break;

case '9':
  corregirPorError(5, -8);
  break;

case 't':
  iniciarEstabilidad();
  break;

case 'p':
  mostrarEstado();
  break;

case 'l':
  mostrarLimites();
  break;

default:
  Serial.println("Comando desconocido");
  break;
    }
}

// ==========================================
// 19. SETUP
// ==========================================

void setup() {

    Serial.begin(115200);
    delay(500);

    servoPan.setPeriodHertz(50);
    servoTilt.setPeriodHertz(50);

    servoPan.attach(
       PIN_PAN, 500, 2400
    );

    servoTilt.attach(
       PIN_TILT, 500, 2400
    );

    // HOME inicial
    panActual = PAN_HOME;
    tiltActual = TILT_HOME;

    panObjetivo = PAN_HOME;
    tiltObjetivo = TILT_HOME;

    aplicarPosicion();

    delay(1000);

    Serial.println();
    Serial.println("ESP32-S3 INICIADO");
    Serial.println("PAN GPIO 4");
    Serial.println("TILT GPIO 5 INVERTIDO");
    Serial.println("HOME 90 / 90");

    mostrarLimites();
    mostrarMenu();
}

// ==========================================
// 20. LOOP
// ==========================================

void loop() {

    while (Serial.available() > 0) {

        char comando = Serial.read();

        if (
          comando == '\n' ||
          comando == '\r'
        ) {
          continue;
        }

        procesarComando(comando);
    }

    actualizarMovimiento();
    actualizarEstabilidad();
}
