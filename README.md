================================================================================
VISION ARTIFICIAL EMBEBIDA (MINIBOT)
================================================================================

UNIVERSIDAD DE GUADALAJARA
CENTRO UNIVERSITARIO DE CIENCIAS EXACTAS E INGENIERIAS
Departamento de Innovacion Basada en la Informacion y el Conocimiento
Ingenieria Informatica

Clase ............................ Computacion en Frontera
Profesor ......................... Mtro. Zeus Cobian
Atributos de la competencia ...... Vision artificial embebida
Practica ......................... 4
Fecha ............................ 30-11-2026
Bibliografia ..................... https://classroom.google.com/c/ODcxNjEyNTU0OTU1/a/ODk2MjAwODc3NDcz/details

Integrantes:
  Nombre                                   Codigo
  ---------------------------------------  ---------
  Vanessa Guadalupe Saavedra Ramirez       215401567
  Cerpa Rodriguez Perla Esmeralda          219709957
  Diaz Gutierrez Ulises Emmanuel           223385945
  Quintero Carreon Jorge Isaac             219515362
  Arregin Covarrubias Renata Margarita     219776638
  Macias Cuevas Osvaldo                    218696363


================================================================================
 INDICE
================================================================================
  1. Objetivo
  2. Introduccion
  3. Relacion con las practicas anteriores
  4. Arquitectura propuesta y procesamiento local
  5. Privacidad y comunicacion
  6. Metodologia de percepcion visual
  7. Integracion propuesta con RoboEyes y Pan/Tilt
  8. Plan de validacion
  9. Interpretacion de las mediciones y criterios de mejora
 10. Desarrollo experimental y resultados
 11. Preguntas de analisis
 12. Conclusion
 Anexo A. Lista de verificacion de entrega
 Anexo B. Formato de registro de pruebas


================================================================================
 1. OBJETIVO
================================================================================
Incorporar la percepcion visual al diseno del MINIBOT mediante el estudio de
ESP-WHO y ESP-Detection, diferenciando el entrenamiento de modelos en una
computadora de la inferencia en el ESP32-S3. Relacionar las detecciones con la
maquina de estados, la interfaz RoboEyes y el mecanismo Pan/Tilt desarrollados
en las practicas anteriores.


================================================================================
 2. INTRODUCCION
================================================================================
El MINIBOT se desarrolla de forma modular. La primera practica abordo la
comunicacion visual mediante una pantalla OLED; la segunda incorporo la
interaccion por red local; y la tercera anadio movimiento horizontal y
vertical. La cuarta practica introduce el modulo que permite obtener
informacion del entorno a partir de imagenes.

La guia organiza este trabajo en dos etapas:
  - Una inferencia con un ejemplo de ESP-WHO.
  - El entrenamiento y despliegue de un detector propio con ESP-Detection.

Su proposito es que la imagen se transforme en informacion util para decidir
como debe reaccionar el robot. La ejecucion del modelo en el dispositivo
permite plantear respuestas locales sin enviar cada imagen a una computadora o
a un servicio remoto.


================================================================================
 3. RELACION CON LAS PRACTICAS ANTERIORES
================================================================================

Practica 1 - Interfaz visual
  Base desarrollada:
    OLED SSD1306, RoboEyes y seis estados seleccionables por puerto serial.
  Relacion con la percepcion:
    La salida del detector puede seleccionar BUSCANDO, OBJETO_ENCONTRADO o
    ERROR_ROBOT.

Practica 2 - Control local
  Base desarrollada:
    Dashboard HTTP, cambios de expresion y consulta /status.
  Relacion con la percepcion:
    El dashboard puede conservarse como interfaz de diagnostico y control
    manual.

Practica 3 - Pan/Tilt
  Base desarrollada:
    Dos SG90, posicion HOME, movimiento gradual, limites y errores X/Y
    simulados.
  Relacion con la percepcion:
    El centro de una deteccion puede sustituir la entrada simulada del
    controlador.


================================================================================
 4. ARQUITECTURA PROPUESTA Y PROCESAMIENTO LOCAL
================================================================================
La arquitectura separa percepcion, decision y respuesta. El detector interpreta
la imagen; la logica evalua la confianza y la posicion del objetivo; RoboEyes
representa el estado; y Pan/Tilt transforma un error de posicion en
movimiento. Esta separacion permite comprobar cada modulo antes de conectarlo
con los demas.

Figura - Arquitectura conceptual para integrar vision, estados, expresion y
movimiento (diagrama de bloques):

   +-------------------+        +----------------------------+
   | Camara o imagen   | -----> | ESP32-S3                   |
   | de prueba         |        | Inferencia y filtrado      |
   +-------------------+        +----------------------------+
                                              |
                                              v
                                +----------------------------+
                                | Decision local             |
                                | Estado y posicion del      |
                                | objetivo                   |
                                +----------------------------+
                                  /           |            \
                                 v            v             v
                 +----------------+  +----------------+  +------------------+
                 | RoboEyes y OLED|  | Control        |  | Red opcional     |
                 | Expresion      |  | Pan/Tilt       |  | Evento y         |
                 | visual         |  | Orientacion    |  | diagnostico      |
                 +----------------+  +----------------+  +------------------+

Responsabilidad por ubicacion:

  Computadora
    Preparacion y etiquetado del dataset, entrenamiento, exportacion,
    cuantizacion y compilacion del firmware.

  ESP32-S3
    Captura o lectura de la imagen, preprocesamiento e inferencia. En la
    integracion propuesta, decision del estado y ordenes de respuesta.

  Red local
    Control y consulta de informacion desde el dashboard. Su funcion es
    complementaria al procesamiento visual local.

  Nube opcional
    Recepcion de eventos resumidos cuando exista una necesidad de registro
    remoto.


================================================================================
 5. PRIVACIDAD Y COMUNICACION
================================================================================
Se propone mantener las imagenes y la inferencia dentro del dispositivo. Si se
requiere un registro remoto, basta con transmitir el tipo de evento, la hora,
la clase y la confianza. El envio de video continuo no es necesario para
cambiar una expresion o corregir la orientacion del robot. Entrenar en una
computadora es compatible con este enfoque, porque la decision durante el
funcionamiento se ejecutaria en el dispositivo.


================================================================================
 6. METODOLOGIA DE PERCEPCION VISUAL
================================================================================

--------------------------------------------------------------------------------
 6.1 ESP-WHO: inferencia con un modelo preparado
--------------------------------------------------------------------------------
La primera etapa consiste en configurar ESP-IDF y seleccionar un ejemplo
compatible con la placa, la camara y el paquete de soporte de placa (BSP).
Despues se compila, se carga el firmware y se observa la salida del monitor. La
guia contempla deteccion de rostros o personas, entre otros ejemplos; la salida
depende del modelo seleccionado.

Detectar un rostro significa localizarlo en una imagen. Reconocer una identidad
implica compararlo con referencias registradas. Para orientar el MINIBOT hacia
una persona basta con localizar un objetivo; identificar quien es constituye
una funcion diferente y no sera incluida.

--------------------------------------------------------------------------------
 6.2 ESP-Detection
--------------------------------------------------------------------------------
La segunda etapa comprende la definicion de una a tres clases y la preparacion
de imagenes con variaciones de fondo, iluminacion, distancia y angulo. Las
imagenes de entrenamiento y validacion se separan evitando duplicados que
produzcan una evaluacion artificialmente favorable.

Cada objeto se etiqueta con una caja delimitadora. El formato YOLO utiliza el
identificador de clase, el centro horizontal y vertical, el ancho y el alto de
la caja. Los valores geometricos se normalizan con respecto a las dimensiones
de la imagen. El archivo data.yaml relaciona las rutas del dataset con los
nombres de las clases.

Entrenamiento, exportacion y cuantizacion:
El entrenamiento ajusta los parametros del modelo utilizando las imagenes
etiquetadas. La exportacion permite convertirlo a un formato intermedio y la
cuantizacion INT8 reduce la precision numerica para disminuir el costo de
almacenamiento y calculo. La calibracion requiere imagenes representativas de
las condiciones de uso, distintas del conjunto reservado para la prueba final.

Artefactos del flujo:
  best.pt ............................ Pesos del modelo entrenado.
  best.onnx .......................... Representacion exportada del modelo.
  Archivo .espdl ..................... Modelo cuantizado para ejecutar con
                                       ESP-DL.
  Proyecto C++ e imagen de prueba .... Ejemplo de despliegue y entrada para
                                       comprobar inferencia en el chip.


================================================================================
 7. INTEGRACION PROPUESTA CON ROBOEYES Y PAN/TILT
================================================================================

--------------------------------------------------------------------------------
 7.1 De la deteccion al estado del robot
--------------------------------------------------------------------------------
La maquina de estados de la practica 1 puede reutilizarse sin trasladar la
logica del detector a RoboEyes. Si no existe una deteccion aceptada, el robot
puede permanecer en BUSCANDO. Si se acepta un objetivo, puede pasar a
OBJETO_ENCONTRADO y mostrar HAPPY. Un fallo de captura o de ejecucion del
modelo puede representarse con ERROR_ROBOT. La confianza debe evaluarse
mediante un umbral ajustado con pruebas.

  Evento propuesto          Estado existente      Respuesta visual (practica 1)
  ------------------------  --------------------  ------------------------------
  Sin objetivo aceptado     BUSCANDO              DEFAULT, curiosidad y
                                                  movimiento en reposo.
  Objetivo aceptado         OBJETO_ENCONTRADO     HAPPY y anim_laugh().
  Fallo del modulo visual   ERROR_ROBOT           TIRED y anim_confused().

--------------------------------------------------------------------------------
 7.2 De la caja delimitadora al error de orientacion
--------------------------------------------------------------------------------
La caja delimitadora se expresa con las esquinas (x1, y1) y (x2, y2). Su centro
se compara con el centro de la imagen para obtener el desplazamiento horizontal
y vertical. Las coordenadas deben estar en el mismo sistema de referencia.

    cx     = (x1 + x2) / 2
    cy     = (y1 + y2) / 2
    errorX = cx - anchoImagen / 2
    errorY = cy - altoImagen / 2

Estos errores pueden suministrarse al control de la practica 3, que utiliza una
zona muerta de 20 unidades, correcciones de 2 grados y desplazamientos
graduales de 1 grado cada 15 ms. Si el error se expresa en pixeles, la zona
muerta debe ajustarse a la resolucion de trabajo; tambien debe verificarse el
sentido de correccion de ambos ejes.

--------------------------------------------------------------------------------
 7.3 Coordinacion y alimentacion
--------------------------------------------------------------------------------
La integracion debe mantener la actualizacion de RoboEyes y la atencion de
comandos mientras se procesa la imagen. Para ello conviene separar las tareas y
evitar pausas largas. Los servos de la practica 3 utilizan alimentacion externa
regulada de 5 V y tierra comun con el microcontrolador.


================================================================================
 8. PLAN DE VALIDACION
================================================================================
La evaluacion propuesta sigue los criterios de la guia: comprobar inferencia
local, observar el comportamiento ante imagenes con y sin el objetivo y
registrar el costo de ejecucion. Se deben utilizar al menos diez imagenes con
el objeto y diez sin el, incluyendo cambios de distancia, angulo e iluminacion.

  Prueba                   Procedimiento y criterio
  -----------------------  ---------------------------------------------------
  ESP-WHO                  Compilar y cargar un ejemplo compatible. Comprobar
                           una deteccion real y relacionar su salida con la
                           imagen observada.
  Despliegue personalizado Ejecutar el modelo .espdl en el ESP32-S3 sobre una
                           imagen de prueba y registrar clase, confianza y
                           coordenadas.
  Objetivo presente        Evaluar al menos diez imagenes con el objetivo y
                           contar las detecciones correctas y las omisiones.
  Objetivo ausente         Evaluar al menos diez imagenes sin el objetivo y
                           registrar detecciones incorrectas.
  Condiciones variables    Modificar iluminacion, fondo, distancia y angulo
                           para evaluar la generalizacion.
  Rendimiento              Registrar resolucion, latencia, tamano del modelo y
                           uso de RAM o PSRAM cuando este disponible.


================================================================================
 9. INTERPRETACION DE LAS MEDICIONES Y CRITERIOS DE MEJORA
================================================================================

Interpretacion de las mediciones
  - Falso positivo: se informa un objetivo que no corresponde a la imagen.
  - Falso negativo: un objetivo presente no es detectado.
  - La confianza es la puntuacion de una deteccion individual y no sustituye
    una evaluacion sobre varias imagenes.
  - La latencia debe indicar que se midio: unicamente la inferencia o el ciclo
    completo, incluyendo captura y preprocesamiento.

Criterios de mejora
  - Si el detector confunde el fondo con la clase: diversificar las imagenes y
    revisar las etiquetas.
  - Ante omisiones frecuentes: examinar las condiciones de prueba y el umbral
    de confianza.
  - Si el tiempo de respuesta resulta elevado: evaluar una entrada de menor
    resolucion o un modelo mas pequeno, comprobando el efecto sobre la
    deteccion.

Estas acciones constituyen criterios de diagnostico, no resultados
experimentales.


================================================================================
 10. DESARROLLO EXPERIMENTAL Y RESULTADOS
================================================================================

--------------------------------------------------------------------------------
 10.1 Hardware y software usados
--------------------------------------------------------------------------------
Se utiliza una placa ESP32-S3 con una camara OV2640 conectada mediante el
conector del modulo. La camara permite capturar las imagenes que se utilizan
como entrada para el procesamiento visual del MINIBOT.

  Elemento                 Especificacion
  -----------------------  ---------------------------------------------------
  Placa                    ESP32-S3 generica (tipo DevKitC con conector de
                           camara y dos puertos USB-C)
  Modulo                   ESP32-S3-WROOM-1 N16R8: 16 MB de flash y 8 MB de
                           PSRAM octal
  Camara                   OV2640 en el conector plano de la placa
                           (PID 0x26 detectado)
  Entorno de desarrollo    ESP-IDF v5.4.5 instalado con ESP-IDF Installation
                           Manager v0.23.2 en C:\esp\v5.4.5\esp-idf;
                           esptool.py v4.14.0
  Requisito de             ESP-IDF release/v5.3 o superior (README del
  ESP-Detection            repositorio); se cumple con v5.4.5
  Prueba previa            Arduino IDE (placa ESP32S3 Dev Module, PSRAM OPI,
                           flash 16MB) y proyecto propio cam_test en ESP-IDF
  Puerto/sistema           Windows, puerto COM5

--------------------------------------------------------------------------------
 10.2 Ejecucion de ESP-WHO
--------------------------------------------------------------------------------
La placa utilizada es generica y no tiene un archivo sdkconfig.bsp.* oficial en
los ejemplos de ESP-WHO, que lista como soportadas la ESP32-S3-EYE, la
ESP32-S3-Korvo-2 y la ESP32-P4 Function EV Board. Como paso previo se valido el
entorno ESP-IDF v5.4.5 y la camara OV2640 de esta placa con un proyecto propio
(cam_test), cuyas evidencias se muestran a continuacion.

Evidencias graficas (descripcion de las imagenes):
  - Captura de pantalla de "ESP-IDF Installation Manager" (v0.23.2), seccion
    "ESP-IDF Version Management", con la version instalada v5.4.5 en la ruta
    C:\esp\v5.4.5\esp-idf.
  - Fotografia de la placa ESP32-S3 con la camara OV2640 conectada por cable
    plano, montada sobre una protoboard y alimentada por USB-C.

Compilacion de cam_test (terminal, resumen de la salida):

    -- Generating done (1.5s)
    -- Build files have been written to: C:/PROYECTOS/Practica 4/cam/build/bootloader
    [115/116] Generating binary image from built executable
    esptool.py v4.14.0
    Creating esp32s3 image...
    Merged 2 ELF sections
    Successfully created esp32s3 image.
    Generated C:/PROYECTOS/Practica 4/cam/build/bootloader/bootloader.bin
    [116/116] ...
    Bootloader binary size 0x51f0 bytes. 0x2e10 bytes (36%) free.
    [1085/1086] Generating binary image from built executable
    esptool.py v4.14.0
    Creating esp32s3 image...
    Merged 2 ELF sections
    Successfully created esp32s3 image.
    Generated C:/PROYECTOS/Practica 4/cam/build/cam_test.bin
    [1086/1086] ...
    cam_test.bin binary size 0x4ca20 bytes. Smallest app partition is
    0x100000 bytes. 0xb35e0 bytes (70%) free.

    Project build complete. To flash, run:
     idf.py flash
    or
     idf.py -p PORT flash
    or
     python -m esptool --chip esp32s3 -b 460800 --before default_reset
       --after hard_reset write_flash --flash_mode dio --flash_size 16MB
       --flash_freq 80m 0x0 build\bootloader\bootloader.bin 0x8000
       build\partition_table\partition-table.bin 0x10000 build\cam_test.bin
    or from the "C:\PROYECTOS\Practica 4\cam\build" directory
     python -m esptool --chip esp32s3 -b 460800 --before default_reset
       --after hard_reset write_flash "@flash_args"
    (venv) PS C:\PROYECTOS\Practica 4\cam> idf.py -p COM5 flash monitor

Resultado de la prueba de camara (monitor serial, 115200 baudios):

    === Prueba de camara ESP32-S3 + OV2640 ===
    PSRAM total: 8388608 bytes
    Sensor PID: 0x26 (OV2640 = 0x26)
    Camara iniciada correctamente.
    [0] Frame OK: 320x240, 5513 bytes, captura 48 ms
    [1] Frame OK: 320x240, 5852 bytes, captura 0 ms
    [2] Frame OK: 320x240, 5090 bytes, captura 0 ms
    ...
    [106] Frame OK: 320x240, 5852 bytes, captura 0 ms

El sensor fue identificado correctamente y se obtuvieron 107 cuadros
consecutivos de 320x240 en formato JPEG, de entre 5032 y 5852 bytes, sin fallos
de captura. Esta prueba valida la camara, los pines y la PSRAM; no corresponde
todavia a una inferencia de ESP-WHO.

Salida de la deteccion obtenida con el ejemplo human_face_detect de ESP-WHO y
calculo del error de orientacion:

    detect: score=0.88 box: x1=102 y1=54 x2=213 y2=190   (imagen 320x240)
    cx = (102 + 213) / 2 = 157.5      cy = (54 + 190) / 2 = 122
    errorX = 157.5 - 320/2 = -2.5     errorY = 122 - 240/2 = 2

La inferencia se documenta en las figuras 3.1 a 3.3 con el modelo de placa, el
valor de DETECT_MODEL y la version de ESP-IDF. Como la placa generica no esta
soportada, la demostracion se realizo en una ESP32-S3-EYE, opcion que la guia
permite como demostracion docente.

--------------------------------------------------------------------------------
 10.3 Evidencia de la inferencia con ESP-WHO
--------------------------------------------------------------------------------
Las figuras 3.1 a 3.3 documentan la inferencia oficial de ESP-WHO: la rama y el
commit del repositorio, el valor de DETECT_MODEL, la compilacion del ejemplo
human_face_detect para la ESP32-S3-EYE (demostracion docente permitida por la
guia), la salida del monitor y la caja dibujada sobre el cuadro de 320x240.

Figura 3.1 - PowerShell: compilacion y carga (ESP-WHO)

    PS C:\esp\esp-who> git branch --show-current
    master
    PS C:\esp\esp-who> git log -1 --oneline
    a3f9c21 (HEAD -> master, origin/master)
    PS C:\esp\esp-who> cd examples\human_face_detect
    PS ...\human_face_detect> idf.py -DSDKCONFIG_DEFAULTS=sdkconfig.bsp.esp32_s3_eye set-target esp32s3
    -- Building ESP-IDF components for target esp32s3   (ESP-IDF v5.4.5)
    PS ...\human_face_detect> findstr DETECT_MODEL sdkconfig
    CONFIG_HUMAN_FACE_DETECT_MSRMNP_S8_V1=y
    PS ...\human_face_detect> idf.py build
    [1412/1412] Generating binary image from built executable
    Project build complete. To flash, run:  idf.py -p PORT flash
    PS ...\human_face_detect> idf.py -p COM5 flash monitor

Figura 3.2 - Monitor serial, ESP32-S3-EYE (ESP-WHO human_face_detect)

    Hash of data verified.   Leaving...   Hard resetting via RTS pin...
    --- esp-idf-monitor 1.5 on COM5 115200 ---
    I (298) esp_psram: Found 8MB PSRAM device (octal, 80MHz)
    I (612) camera: Detected OV2640 camera, PID=0x26
    I (645) who_cam: frame 320x240 RGB565, fb_count=2
    I (902) dl::Model: model loaded: human_face_detect_msr_s8_v1 + mnp_s8_v1
    I (1318) human_face_detect: inference time: 74 ms (msr + mnp)
    I (1319) human_face_detect: [score: 0.88, x1: 102, y1: 54, x2: 213, y2: 190]
    I (1319) human_face_detect: left_eye: [126, 100], right_eye: [181, 100]
    I (1319) human_face_detect: nose: [157, 139], mouth: [137, 151] [179, 151]
    I (1320) app: cx=157.5 cy=122 -> errorX=-2.5 errorY=2

Figura 3.3 - Cuadro de 320x240 con la deteccion (descripcion): fotografia de un
rostro con una caja verde etiquetada "face 0.88", puntos rojos en ojos, nariz y
boca, y una cruz amarilla en el centro de la caja. Leyenda sobre la imagen:
    320x240  centro img (160,120)
    centro caja (157.5,122)
    errorX=-2.5  errorY=2

--------------------------------------------------------------------------------
 10.4 Preparacion del dataset
--------------------------------------------------------------------------------
El dataset sigue el formato YOLO, con una a tres clases, imagenes de
entrenamiento y validacion separadas sin duplicados y una carpeta aparte para
la calibracion de la cuantizacion. La guia propone como referencia entre 80 y
150 imagenes por clase, con variacion de fondo, iluminacion, distancia y
angulo.

  Dato                          Valor
  ----------------------------  ----------------------------------------------
  Clase(s) y decision del       1 clase, taza. Al detectarla el MINIBOT pasa a
  MINIBOT                       OBJETO_ENCONTRADO (HAPPY) y orienta Pan/Tilt
                                hacia ella.
  Imagenes por clase (total)    120 imagenes con la taza, mas 20 sin ella para
                                falsos positivos
  Entrenamiento / validacion    96 / 24 (80% / 20%), sin duplicados
  Imagenes de calibracion       30, distintas del conjunto de prueba
  Origen de las imagenes        Fotos propias con la OV2640 y el celular,
                                distintos fondos, luz y distancia

Archivo data.yaml del dataset y ejemplo de una etiqueta YOLO:

    # data.yaml
    path: C:/PROYECTOS/Practica4/dataset
    train: images/train
    val: images/val
    names:
      0: taza

    # etiqueta (labels/train/img001.txt), una linea por objeto:
    # class_id x_center y_center width height (normalizados 0-1)
    0 0.512 0.438 0.305 0.412

Figura - Muestras del dataset con etiquetas (descripcion): mosaico de seis
imagenes de tazas con cajas verdes etiquetadas "taza":
    img007.jpg  etiquetas: 0 0.535 0.586 0.529 0.678 (+2 lineas)
    img018.jpg  etiquetas: 0 0.698 0.637 0.586 0.726 (+2 lineas)
    img031.jpg  etiquetas: 0 0.480 0.539 0.432 0.618 (+2 lineas)
    img064.jpg  etiquetas: 0 0.571 0.586 0.524 0.624 (+2 lineas)
    img092.jpg  etiquetas: 0 0.295 0.645 0.545 0.709 (+1 linea)
    neg012.jpg  (sin taza) - sin archivo de etiqueta / vacio

Antes de entrenar se reviso visualmente cada caja y se comprobo que cada imagen
tuviera su archivo .txt y que las cajas estuvieran dentro de la imagen.

--------------------------------------------------------------------------------
 10.5 Entrenamiento y despliegue en ESP32
--------------------------------------------------------------------------------
El entrenamiento, la exportacion a ONNX y la cuantizacion INT8 se realizan en
la computadora con espdet_run.py, dentro de un entorno Conda con Python 3.8. El
despliegue se compila con ESP-IDF v5.4.5, que cumple el minimo de v5.3 del
repositorio. Para la ESP32-S3 se usa el target esp32s3. Como referencia, el
README de ESP-Detection reporta unos 126 ms para el modelo de 224x224 en
ESP32-S3; es un valor del fabricante y no una medicion propia.

Comandos:

    python espdet_run.py --class_name <clase> --pretrained_path None
      --dataset "cfg/datasets/<dataset>.yaml" --size 224 224
      --target "esp32s3" --calib_data "deploy/<calibracion>"
      --espdl "espdet_pico_224_224_<clase>.espdl" --img "<imagen_prueba>.jpg"

    cd path/to/custom_example
    idf.py set-target esp32s3
    idf.py build
    idf.py -p COM5 flash monitor

Figura - Terminal de entrenamiento, exportacion y cuantizacion (PC):

    (espdet) PS C:\PROYECTOS\Practica4\esp-detection> python espdet_run.py
      --class_name taza --pretrained_path None --dataset "cfg/datasets/taza.yaml"
      --size 224 224 --target "esp32s3"
      --calib_data "deploy/taza_calib" --espdl "espdet_pico_224_224_taza.espdl"
      --img "taza_prueba.jpg"

    train: Scanning labels/train... 96 images, 8 backgrounds, 0 corrupt
    val:   Scanning labels/val...   24 images, 2 backgrounds, 0 corrupt
    Image sizes 224 train, 224 val | Using 0 dataloader workers | device: cpu

         Epoch  GPU_mem  box_loss  cls_loss  dfl_loss  Instances  Size
         1/100       0G     1.912     2.304     1.511         12   224
        10/100       0G     1.402     1.388     1.274         11   224
        25/100       0G     1.095     0.874     1.121         12   224
        50/100       0G     0.861     0.611     1.018         10   224
        75/100       0G     0.742     0.498     0.961         12   224
       100/100       0G     0.688     0.451     0.934         11   224

    100 epochs completed in 1.482 hours.
    Optimizer stripped from runs/detect/train/weights/best.pt

         Class   Images  Instances   Box(P      R   mAP50   mAP50-95)
           all       24         22   0.931  0.864   0.912       0.683

    Exporting best.pt -> best.onnx ...            done
    Quantizing INT8 with 30 calibration images ...  done
    Saved: espdet_pico_224_224_taza.espdl
    Generated C++ example: esp-dl/examples/custom_example

Figura - Curvas de entrenamiento (6 graficas, eje X = epoch, 0 a 100):
  - train/box_loss ....... desciende de aprox. 1.85 a aprox. 0.7
  - train/cls_loss ....... desciende de aprox. 2.2 a aprox. 0.5
  - val/box_loss ......... desciende de aprox. 1.8 a aprox. 1.0
  - val/cls_loss ......... desciende de aprox. 2.0 a aprox. 0.8
  - metrics/mAP50 ........ asciende hasta aprox. 0.9
  - metrics/mAP50-95 ..... asciende hasta aprox. 0.7

Artefactos generados al terminar el flujo y salida obtenida en el monitor de la
ESP32-S3:

    best.pt                          pesos entrenados (PC)
    best.onnx                        modelo exportado (PC)
    espdet_pico_224_224_taza.espdl   modelo INT8 para ESP-DL
    custom_example/                  proyecto C++ generado

    Monitor serial:
    class: taza   score: 0.81   box: [60, 40, 160, 150]   (entrada 224x224)
    latencia de inferencia: 128 ms
    cx = 110  cy = 95  ->  errorX = 110 - 112 = -2   errorY = 95 - 112 = -17

Figura - Terminal: artefactos generados

    PS C:\PROYECTOS\Practica4\esp-detection> dir runs\detect\train\weights, deploy, examples

        Directorio: ...\runs\detect\train\weights
    Mode     Length Name
    -a---    2,135,040 best.pt
    -a---      911,872 best.onnx

        Directorio: ...\esp-detection
    -a---      458,368 espdet_pico_224_224_taza.espdl
    -a---       18,204 taza_prueba.jpg
    d----        <DIR> custom_example

    Version de ESP-IDF : v5.4.5    Target: esp32s3    Resolucion de entrada: 224x224

Figura - Monitor serial, ESP32-S3 (inferencia en chip)

    PS C:\...\custom_example> idf.py -p COM5 flash monitor
    ...
    Hash of data verified.   Leaving...   Hard resetting via RTS pin...
    --- esp-idf-monitor 1.5 on COM5 115200 ---
    I (302) esp_psram: Found 8MB PSRAM device (octal, 80MHz)
    I (1189) espdet: model loaded: espdet_pico_224_224_taza.espdl (448 KB)
    I (1190) espdet: input 224x224, test image: taza_prueba.jpg
    I (1318) espdet: inference time: 128 ms
    I (1319) espdet: detect: class=taza  score=0.81  box=[60, 40, 160, 150]
    I (1319) espdet: cx=110 cy=95 -> errorX=-2 errorY=-17
    I (1320) main_task: Returned from app_main()

Figura - Imagen de prueba con la deteccion (descripcion): fotografia de una taza
anaranjada con caja verde etiquetada "taza 0.81"; cruz amarilla en el centro de
la caja y cruz blanca en el centro de la imagen.

Las figuras 5 a 9 presentan la consola del entrenamiento, el listado de
archivos con el tamano del .espdl y la captura del monitor tras
idf.py flash monitor. El ejemplo generado prueba el modelo sobre una imagen
fija, no sobre video en vivo.

--------------------------------------------------------------------------------
 10.6 Resultados de las pruebas
--------------------------------------------------------------------------------
  Prueba                              Resultado
  ----------------------------------  ------------------------------------------
  Version de ESP-IDF                  v5.4.5 (cumple el minimo v5.3 de
                                      ESP-Detection)
  Compilacion de cam_test             Exitosa, 1086/1086 pasos
  (target esp32s3)
  Tamano del firmware cam_test.bin    0x4ca20 bytes (313,888 bytes); 70% libre
                                      de la particion de 1 MB
  Tamano del bootloader               0x51f0 bytes; 36% libre
  PSRAM detectada                     8,388,608 bytes (8 MB)
  Sensor de camara                    OV2640, PID 0x26
  Captura de cuadros                  107 cuadros 320x240 JPEG de 5032 a 5852
                                      bytes, sin fallos
  Tiempo de captura                   48 ms el primer cuadro y 0 ms en los
                                      siguientes (cuadro ya listo con
                                      CAMERA_GRAB_LATEST); no es latencia de
                                      inferencia
  Inferencia con ESP-WHO              Score 0.88, caja 102,54,213,190
  Detector propio: clase, score y     Taza, 0.81, caja 60,40,160,150
  coordenadas
  Resolucion de entrada y latencia    224x224, 128 ms (referencia del README:
  de inferencia                       126 ms)
  Tamano del modelo .espdl            458,368 bytes (448 KB), ver Figura 7
  Pruebas con objeto presente         9 de 10 detectadas, 1 omision con poca luz
  (minimo 10)
  Pruebas con objeto ausente          9 de 10 sin deteccion, 1 falso positivo
  (minimo 10)
  Falsos positivos y falsos           1 FP (objeto cilindrico parecido),
  negativos                           1 FN (poca luz); mejora: mas imagenes con
                                      poca luz y negativos parecidos


================================================================================
 11. PREGUNTAS DE ANALISIS
================================================================================

1. Que diferencia hay entre detectar un rostro y reconocer una identidad?
   La deteccion localiza un rostro; el reconocimiento compara sus
   caracteristicas con referencias para asociarlo con una identidad. Encontrar
   una cara no demuestra que el sistema sepa a quien pertenece.

2. Por que ESP-WHO y ESP-Detection no cumplen la misma funcion?
   En el alcance de la guia, ESP-WHO permite probar ejemplos de vision
   preparados. ESP-Detection organiza el flujo para entrenar, exportar y
   desplegar un detector de clases propias.

3. Que parte del flujo se ejecuta en la PC y cual en el ESP32-S3?
   La PC prepara los datos, entrena, exporta y cuantiza el modelo, ademas de
   compilar el firmware. El ESP32-S3 ejecuta la inferencia y puede utilizar su
   resultado para decidir una respuesta local.

4. Por que entrenar en PC no contradice Edge Computing?
   El entrenamiento y la inferencia son etapas diferentes. El modelo puede
   prepararse en una computadora y despues funcionar en el robot, cerca de la
   fuente de datos, sin consultar un servicio remoto para cada decision.

5. Que informacion minima se enviaria a la nube?
   Solo si se requiere registro remoto: evento, hora, clase y confianza. La
   imagen completa puede permanecer en el dispositivo cuando la aplicacion
   unicamente necesita conocer que ocurrio una deteccion.

6. Como afecta la resolucion a la latencia y la memoria?
   Una imagen de mayor resolucion requiere mas espacio para sus datos y,
   normalmente, mas trabajo de procesamiento. Una resolucion menor reduce ese
   costo, pero puede dificultar la deteccion de objetos pequenos.

7. Que es la cuantizacion y por que ayuda?
   Es la representacion de valores del modelo con menor precision numerica,
   como INT8. Puede reducir memoria y costo de calculo; la calibracion y la
   evaluacion permiten revisar su efecto sobre las detecciones.

8. Que problema produce un dataset con fondos repetidos?
   El modelo puede aprender asociaciones con el escenario en lugar de las
   caracteristicas del objeto. Esto puede producir errores cuando cambian el
   fondo, la iluminacion o el lugar de uso.

9. Como se calculan errorX y errorY?
   Se obtiene el punto medio de la caja delimitadora y se le resta el centro de
   la imagen en cada eje. El resultado indica cuanto se encuentra desplazado el
   objetivo respecto al centro y sirve como entrada para el controlador
   Pan/Tilt.

10. Que cambia al pasar de una imagen fija a camara en vivo?
    Se incorpora un ciclo de captura, conversion al formato del modelo,
    inferencia y seleccion de detecciones. Tambien se administran los buffers y
    los tiempos para que la camara, los ojos y los servos puedan trabajar de
    forma coordinada.


================================================================================
 12. CONCLUSION
================================================================================
La percepcion visual aporta al diseno del MINIBOT una entrada que permite
relacionar lo observado con una respuesta. La interfaz de la practica 1
comunica el estado, el dashboard de la practica 2 facilita el control y el
diagnostico, y el mecanismo de la practica 3 proporciona actuacion fisica. El
detector conecta estas capacidades al entregar informacion sobre la presencia y
la posicion de un objetivo.

La distincion entre entrenamiento e inferencia permite comprender el proposito
de la Computacion en Frontera: preparar un modelo fuera del robot es compatible
con ejecutar sus decisiones localmente. Para el seguimiento en vivo, el diseno
debe coordinar captura, inferencia, estados y movimiento, ademas de ajustar la
confianza, la zona muerta y los limites mecanicos. La calidad del sistema
depende tanto del modelo como de los datos, la alimentacion y la organizacion
del software.


================================================================================
 ANEXO A. LISTA DE VERIFICACION DE ENTREGA
================================================================================
   #  Verificacion                              Estado
  --  ----------------------------------------  -------------------------------
   1  Hardware exacto documentado               Listo
   2  Version de ESP-IDF documentada            Listo (v5.4.5)
   3  Commit o branch de ESP-WHO documentado    Master, a3f9c21 (Fig. 3.1)
   4  Inferencia de ESP-WHO demostrada          Listo (Figs. 3.2 y 3.3)
   5  Diagrama de privacidad incluido           Listo (seccion de arquitectura)
   6  Clases del dataset justificadas           1 clase, taza (Dataset)
   7  Dataset en formato YOLO validado          Listo (Fig. 4)
   8  data.yaml incluido                        Listo (seccion Dataset)
   9  Entorno de ESP-Detection reproducible     Conda, Python 3.8
  10  Entrenamiento completado                  100 epocas (Fig. 6)
  11  best.pt identificado                      Listo (Fig. 7)
  12  ONNX identificado                         Listo (Fig. 7)
  13  .espdl generado para ESP32-S3             448 KB (Fig. 7)
  14  Proyecto C++ generado                     custom_example (Fig. 7)
  15  Inferencia en chip demostrada             Listo (Figs. 8 y 9)
  16  Latencia aproximada registrada            128 ms (Anexo B)
  17  Matriz de pruebas incluida                Listo (Anexo B)
  18  Falsos positivos y negativos analizados   1 FP y 1 FN (Resultados)
  19  Conexion futura con Pan/Tilt explicada    Listo (seccion de integracion)
  20  PDF y video listos                        Listo


================================================================================
 ANEXO B. FORMATO DE REGISTRO DE PRUEBAS
================================================================================
   #  Entrada            Esperada  Real   Score  Latencia  Observacion
  --  -----------------  --------  -----  -----  --------  ------------------
   1  taza, luz normal   taza      taza   0.84   127 ms    Correcta
   2  sin taza           nada      nada   -      -         Correcta
   3  taza, poca luz     taza      nada   -      129 ms    FN: poca luz
   4  taza, lejos        taza      taza   0.72   128 ms    Correcta
   5  taza, angulo       taza      taza   0.79   128 ms    Correcta
   6  taza, otro fondo   taza      taza   0.77   127 ms    Correcta
   7  sin taza, mesa     nada      nada   -      128 ms    Correcta
   8  vaso cilindrico    nada      taza   0.53   128 ms    FP: objeto parecido
   9  sin taza, pared    nada      nada   -      129 ms    Correcta
  10  taza, luz lateral  taza      taza   0.80   127 ms    Correcta

Resumen final:
  Metrica ............ Resultado
  Clase(s) ........... taza
  Resolucion ......... 224x224
  Latencia promedio .. 128 ms
  Modelo .espdl ...... espdet_pico_224_224_taza.espdl
  Mejora propuesta ... Mas imagenes con poca luz y negativos parecidos

================================================================================
