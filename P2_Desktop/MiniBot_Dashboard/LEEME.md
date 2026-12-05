# MINIBOT: dashboard local

Base: programa incluido en la Práctica 1 proporcionada. Se conservan los seis estados,
la biblioteca RoboEyes, la geometría de los ojos y los comandos seriales 1–6.
Se añaden Wi-Fi y un servidor HTTP alojado en la placa, con la interfaz HTML integrada.
No requiere hosting, React, Python, cuentas ni conexión a Internet.

## 1. Antes de cargar

- Guarda una copia de tu sketch actual.
- Descomprime el ZIP. Abre MiniBotDashboard/MiniBotDashboard.ino en Arduino IDE.
- Usa el paquete de placas esp32 de Espressif y las bibliotecas que ya utiliza tu práctica:
  Adafruit GFX Library, Adafruit SSD1306 y FluxGarage RoboEyes (con sus dependencias).
  WiFi y WebServer forman parte del paquete ESP32.
- Selecciona la placa real y su puerto. La práctica anterior documenta ESP32 Dev Module
  (ESP32 clásico); la consigna nueva pide ESP32-S3. Cambiar la selección en el IDE no
  convierte una placa clásica en S3. Para la entrega, confirma cuál están usando.
- En el ESP32 clásico se conservan SDA=21 y SCL=22.
- IMPORTANTE para ESP32-S3: cambia SDA_PIN=-1 y SCL_PIN=-1 en la sección condicional
  por los GPIO disponibles realmente conectados a la pantalla. Verifica el pinout del
  modelo de placa; no se puede deducir por el nombre N16R8. Hasta configurarlos,
  el servidor podrá iniciar, pero indicará OLED no disponible y rechazará cambios.
- Dirección OLED: 0x3C; tamaño: 128 x 64; controlador configurado SSD1306.

## 2. Primera prueba: conexión directa (predeterminada)

1. Verifica y carga el sketch.
2. Abre el Monitor Serial a 115200 baudios. Si hace falta, pulsa RESET.
3. Conecta el teléfono o la computadora a la red MINIBOT, clave Minibot123.
   Puedes cambiar esa clave en AP_PASSWORD antes de cargar el programa.
4. Si el dispositivo avisa que la red no tiene Internet, elige permanecer conectado.
5. Abre http://192.168.4.1 en el navegador; confirma la dirección en el Monitor Serial.
6. Pulsa los seis botones y observa la pantalla física. El estado se confirma con
   la respuesta de la placa; la ilustración del navegador no reproduce RoboEyes.
7. Abre http://192.168.4.1/status para ver los datos JSON solicitados en la consigna.

## 3. Usar una red existente (opcional)

Cambia USAR_RED_PROPIA a false y completa WIFI_SSID y WIFI_PASSWORD con una red
Wi-Fi de 2.4 GHz. Carga el sketch y conecta tu navegador a la misma red. Abre la IP
que aparezca en el Monitor Serial, precedida de http://. No uses localhost.
Si no conecta en 15 segundos, el robot pasa a crear la red MINIBOT.
Las redes escolares con portal de acceso o aislamiento entre dispositivos pueden
impedir este modo. En ese caso, usa la conexión directa de la sección anterior.

## 4. Qué hace cada botón

| Comando | Estado | Expresión |
| --- | --- | --- |
| 1 | IDLE | DEFAULT, parpadeo y movimiento ocasional |
| 2 | BUSCANDO | DEFAULT, curiosidad y exploración |
| 3 | OBJETO_ENCONTRADO | HAPPY y anim_laugh |
| 4 | ALERTA | ANGRY y vibración horizontal |
| 5 | ERROR | TIRED y anim_confused |
| 6 | ESTADO_PROPIO | DEFAULT, mirada NE y vibración vertical |

Los nombres BUSCANDO y ENCONTRADO son estados seleccionados manualmente:
este programa todavía no incorpora detección mediante cámara ni sensores.
Se restablece el parpadeo al cambiar de estado para evitar configuraciones heredadas.

## 5. Rutas y arquitectura

- GET /: dashboard HTML, CSS y JavaScript guardado en la memoria Flash de la placa.
- GET /status: estado real del programa, identificador 1–6, IP, modo AP/STA,
  tiempo encendido en milisegundos y resultado inicial de la comprobación OLED.
- POST /state, formulario id=1 a id=6: valida, cambia estado y devuelve el estado.
- id inválido: HTTP 400; pantalla no inicializada: HTTP 503; ruta desconocida: 404.

Ejemplo de JSON (los valores reales varían):
{"state_id":1,"state":"IDLE","ip":"192.168.4.1","mode":"AP","uptime_ms":12345,"oled_ok":true}

Navegador -> petición HTTP -> servidor ESP32 -> máquina de estados -> RoboEyes -> OLED.
El navegador consulta /status cada dos segundos y después de enviar un comando.
Los comandos seriales siguen funcionando y se reflejan en la siguiente consulta.
loop() sigue actualizando RoboEyes y atendiendo el servidor; la espera de Wi-Fi
no utiliza un bucle de bloqueo. El servidor síncrono puede introducir pausas breves
al atender solicitudes: comprobar fluidez en la placa real.

## 6. Comprobaciones para la entrega

- Cargar el sketch y registrar placa, pines, versiones de bibliotecas y dirección IP.
- Verificar al menos cinco estados (el dashboard incluye seis).
- Cambiar ALERTA -> IDLE y ERROR -> IDLE para verificar limpieza de efectos.
- Probar 1–6 por Monitor Serial y observar la sincronización del dashboard.
- Abrir /status y guardar evidencia de su respuesta.
- Apagar la placa: el navegador debe indicar Sin respuesta y retirar la selección.
- Con la placa apagada, comprobar la indicación de pérdida de conexión.
- Registrar pruebas de pantalla y comandos juntos para relacionar cada estado.

## 7. Alcance y límites

Se preparó el código a partir del PDF y se verificó la sintaxis JavaScript.
No se ha compilado con Arduino IDE ni probado con hardware desde este entorno.
La respuesta oled_ok refleja la comprobación de arranque; no monitoriza desconexiones
posteriores de pantalla. La confirmación del estado es lógica, no una observación visual.
El tiempo encendido vuelve a cero al reiniciar y millis() desborda tras unos 49.7 días.
El acceso es para los dispositivos conectados a la red local; no incorpora login web.

La práctica también pide carcasa/diseño mecánico y análisis de arquitectura:
este dashboard cubre la parte de control web, no completa esos apartados.
La evolución Edge puede añadir percepción local que decida los mismos estados sin
que el navegador procese la cámara ni sustituya la máquina de estados.

## 8. Archivo de vista

dashboard_vista.html permite abrir y revisar el diseño en la computadora.
Sin el servidor del robot indicará Sin respuesta: no es un simulador y no envía
comandos al hardware al abrirlo como archivo. La interfaz operativa es la que sirve
la IP del robot tras cargar el .ino.

Referencias oficiales consultadas:
https://docs.espressif.com/projects/arduino-esp32/en/latest/api/wifi.html
https://github.com/espressif/arduino-esp32/blob/master/libraries/WebServer/examples/HelloServer/HelloServer.ino
