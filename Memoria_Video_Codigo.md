
<div align="center">

<img src="https://www.fi.uba.ar/images/logo-fiuba.png" alt="Universidad de Buenos Aires - Facultad de Ingeniería" width="400">

### TA134 - Taller de Sistemas Embebidos

<br>

## Memoria del Trabajo Final

# Prototipo MVP de nodo wearable para espacios confinados

<br>

#### Autores

| Apellido y nombre | Padrón |
| :---------------- | -----: |
| Romero, Jazmin    | 97182  |
| Romero, Federico  | 98214  |
| Santellan, Marino | 104364 |

Docentes: Lutenberg, Ariel; Cruz, Juan Manuel<br>
Cuatrimestre de cursada: segundo cuatrimestre de 2026<br>
Curso-Grupo: 1A-08<br>
Repositorio: [tdse-tf_2026-2doC_1A-08](https://github.com/JazminRo13/tdse-tf_2026-2doC_1A-08)

*Trabajo realizado en la Ciudad Autónoma de Buenos Aires.*

</div>

---


> ⚠️ Nota: esta es una versión preliminar de la memoria. En la versión final se completará o actualizará lo siguiente:
>
> - Placa: terminar el montaje y repetir las pruebas. El código de este repositorio ya tiene los pulsadores activos en bajo.
> - Sección 3.1.6: foto de la placa montada en lugar de la del *protoboard*.
> - Figura 3.12: posible reemplazo por fotos de la pantalla real.
> - Sección 4.1: fotos de las pruebas del hardware.
> - Sección 4.1.1: consumo de 3,3 V y 5 V sobre la placa terminada, con estos pasos:
>   1. Quitar la llamada a `HAL_DBGMCU_EnableDBGSleepMode()` en `app.c`, que mantiene relojes encendidos durante el modo Sleep.
>   2. Poner `LOGGER_CONFIG_USE_SEMIHOSTING` en 0 en `logger.h`, para que la placa funcione sin depurador.
>   3. Con `APP_SLEEP_ENABLE` en 0 (`board.h`), grabar, desconectar y volver a conectar el USB, y medir sin una sesión de depuración abierta.
>   4. Repetir la medición con `APP_SLEEP_ENABLE` en 1. Las interrupciones no se deshabilitan, porque son las que despiertan al microcontrolador.
> - Sección 4.2: capturas de la consola, del *Build Analyzer* y de los tiempos con la versión final del código.
> - Sección 4.3: enlace al video del prototipo funcionando.
> - Sección 4.4: estado de los requisitos de consumo (RNF-07) y de montaje (RNF-10).
> - Resumen y capítulo 5: resultados finales con la placa montada.
> - Capítulo 6: filas de Romero, Jazmin y de Santellan, Marino en la tabla 6.1.
> - Capítulo 7: comprobar en el navegador los enlaces [8], [9], [16] y [17].
> - Entrega: subir el código final y los diagramas de estado (`.ysc`), y borrar esta nota.

## Resumen

En este trabajo se diseñó e implementó el prototipo de un nodo *wearable* para personas que trabajan en espacios confinados, como tanques, cisternas o silos. En esos lugares, la presencia de gases, las temperaturas extremas o una caída pueden poner en riesgo la vida sin que nadie lo advierta a tiempo.

El dispositivo mide la temperatura, detecta gases combustibles y humo, y reconoce la inmovilidad prolongada de la persona. Ante esas condiciones avisa en el lugar con luces y sonido, muestra la información en una pantalla LCD (*Liquid Crystal Display*) y la transmite por BLE (*Bluetooth Low Energy*). Los umbrales se configuran desde un menú con cuatro perfiles de usuario, que se conservan al apagar el equipo.

Se utilizó la placa NUCLEO-F103RB. El firmware se desarrolló en lenguaje C, sin sistema operativo, con tareas no bloqueantes, disparadas por eventos y modeladas con máquinas de estado. El funcionamiento de los sensores, las alarmas, el menú y la comunicación se verificó con el prototipo armado sobre una placa de pruebas.

## Registro de versiones

En la tabla 0.1 se documentan las versiones del presente documento, con la fecha de entrega y una breve descripción de los cambios realizados.

*Tabla 0.1: registro de versiones del documento.*

| Revisión | Cambios realizados | Fecha |
| :------: | :----------------- | :---: |
| 0.1 | Creación del esqueleto y de la estructura base del documento. | 18/11/2026 |
| 0.2 | Redacción de los capítulos 1 a 3 a partir de la propuesta y de las decisiones de diseño. | 18/11/2026 |
| 0.3 | Se agregan la implementación de las tareas del sensor, del sistema, del display y del actuador, los modos INICIO y FALLA, la pantalla de alarmas, el buzzer con PWM y las primeras pruebas en la placa. | 22/11/2026 |
| 0.4 | Se agregan el esquema eléctrico en KiCad, el diseño de la placa de simple faz, los capacitores del MQ-2 y el circuito de los pulsadores, y se actualizan la tabla de pines y la lista de materiales. | 01/12/2026 |
| 0.5 | Se agregan la estructura única de lecturas de los sensores con un solo evento, propuesta por Juan Manuel Cruz, y el Bluetooth por eventos, y se actualiza la descripción de la comunicación entre tareas. | 01/12/2026 |
| 0.6 | Se agregan el resumen, la foto del prototipo, los ensayos y resultados (memoria ocupada, tiempos de ejecución, factor de uso y fotos de las pruebas), las conclusiones y los enlaces de las referencias, y se acortan los capítulos 3 y 6. | 08/12/2026 |

---

# Índice general

- [Capítulo 1: Introducción general](#capítulo-1-introducción-general)
  - [1.1 Análisis de necesidad](#11-análisis-de-necesidad)
  - [1.2 Objetivos y resultados esperados](#12-objetivos-y-resultados-esperados)
  - [1.3 Alcance del prototipo](#13-alcance-del-prototipo)
  - [1.4 Análisis de sistemas similares](#14-análisis-de-sistemas-similares)
- [Capítulo 2: Introducción específica](#capítulo-2-introducción-específica)
  - [2.1 Requisitos](#21-requisitos)
  - [2.2 Casos de uso](#22-casos-de-uso)
  - [2.3 Descripción de los módulos y tecnologías utilizadas](#23-descripción-de-los-módulos-y-tecnologías-utilizadas)
- [Capítulo 3: Diseño e implementación](#capítulo-3-diseño-e-implementación)
  - [3.1 Hardware del sistema](#31-hardware-del-sistema)
    - [3.1.1 Diagrama de módulos de hardware](#311-diagrama-de-módulos-de-hardware)
    - [3.1.2 Elección de los componentes](#312-elección-de-los-componentes)
    - [3.1.3 Esquema de conexiones](#313-esquema-de-conexiones)
    - [3.1.4 Lista de materiales](#314-lista-de-materiales)
    - [3.1.5 Montaje](#315-montaje)
    - [3.1.6 Fotos del montaje](#316-fotos-del-montaje)
  - [3.2 Firmware del sistema](#32-firmware-del-sistema)
    - [3.2.1 Arquitectura y módulos de software](#321-arquitectura-y-módulos-de-software)
    - [3.2.2 Modos de operación](#322-modos-de-operación)
    - [3.2.3 Diagramas de estado](#323-diagramas-de-estado)
    - [3.2.4 Adquisición, interfaz y comunicación](#324-adquisición-interfaz-y-comunicación)
    - [3.2.5 Estrategias de bajo consumo](#325-estrategias-de-bajo-consumo)
- [Capítulo 4: Ensayos y resultados](#capítulo-4-ensayos-y-resultados)
  - [4.1 Pruebas funcionales del hardware](#41-pruebas-funcionales-del-hardware)
  - [4.2 Pruebas funcionales del firmware](#42-pruebas-funcionales-del-firmware)
  - [4.3 Pruebas de integración](#43-pruebas-de-integración)
  - [4.4 Cumplimiento de requisitos](#44-cumplimiento-de-requisitos)
  - [4.5 Comparación con otros sistemas similares](#45-comparación-con-otros-sistemas-similares)
  - [4.6 Documentación del desarrollo realizado](#46-documentación-del-desarrollo-realizado)
- [Capítulo 5: Conclusiones](#capítulo-5-conclusiones)
  - [5.1 Resultados obtenidos](#51-resultados-obtenidos)
  - [5.2 Próximos pasos](#52-próximos-pasos)
- [Capítulo 6: Uso de herramientas de inteligencia artificial](#capítulo-6-uso-de-herramientas-de-inteligencia-artificial)
- [Capítulo 7: Bibliografía y referencias](#capítulo-7-bibliografía-y-referencias)

---

# Capítulo 1: Introducción general

En este capítulo se presenta el tema del trabajo, el motivo por el cual resulta importante y el alcance que se propone para el prototipo.

## 1.1 Análisis de necesidad

Un espacio confinado es un recinto que presenta dificultades para el ingreso y egreso de personas, no está diseñado para la ocupación continua y puede presentar condiciones ambientales peligrosas. Son ejemplos los tanques, las cisternas, las cámaras subterráneas, los pozos, los silos y determinados conductos o recipientes industriales.

Los trabajos en espacios confinados presentan riesgos asociados tanto a las condiciones ambientales como a las características físicas del entorno. Entre los principales peligros se encuentran la exposición a gases tóxicos, las concentraciones inadecuadas de oxígeno y los accidentes físicos que pueden provocar caídas o períodos prolongados de inmovilidad.

La problemática involucra a distintos actores:

- Los operarios están expuestos directamente a los riesgos. Necesitan dispositivos que no dificulten su trabajo y que les adviertan de manera clara ante situaciones potencialmente peligrosas.
- Los responsables de seguridad e higiene y los supervisores necesitan información sobre las condiciones del entorno y el estado del trabajador para mejorar la supervisión durante las tareas.
- Los equipos de rescate pueden beneficiarse de la información sobre las condiciones del entorno y los eventos detectados ante una eventual emergencia.
- Las empresas contratistas deben procurar equipamiento adecuado para sus trabajadores, considerando las restricciones económicas asociadas a su adquisición.

A partir de este análisis se identifica la necesidad de contar con medios que permitan reconocer oportunamente determinadas condiciones potencialmente peligrosas, advertir al trabajador ante ellas y facilitar la disponibilidad de información para el personal responsable de la supervisión. Esta necesidad comprende dos aspectos complementarios:

- La protección del operario, mediante información sobre determinadas condiciones del entorno y del estado de movimiento del trabajador, junto con mecanismos que lo adviertan localmente ante situaciones de alerta.
- La supervisión, mediante el acceso a información sobre las condiciones ambientales y los eventos detectados durante la tarea. Esto resulta especialmente relevante ante una emergencia, ya que conocer las condiciones que originaron el incidente puede contribuir a planificar las acciones de asistencia o rescate antes de ingresar al espacio confinado, evitando exponer a otras personas a riesgos que aún no han sido identificados.

## 1.2 Objetivos y resultados esperados

El objetivo del proyecto es desarrollar un prototipo funcional que permita monitorear determinadas condiciones ambientales y situaciones asociadas al estado de movimiento de un trabajador durante la realización de tareas en espacios confinados. Se busca identificar condiciones potencialmente peligrosas, generar alertas que adviertan sobre ellas y facilitar la disponibilidad de información para el personal responsable de la supervisión.

Como resultado se espera obtener un prototipo integrado que permita:

- Adquirir y procesar información correspondiente a variables ambientales y de movimiento.
- Identificar condiciones que superen determinados umbrales o patrones de funcionamiento establecidos.
- Generar alertas ante las situaciones detectadas.
- Proporcionar información al usuario mediante mecanismos de visualización y señalización.
- Comunicar eventos relevantes a un dispositivo externo.
- Permitir la configuración de parámetros de funcionamiento y conservarlos entre reinicios.

## 1.3 Alcance del prototipo

El prototipo comprende la integración del hardware, el desarrollo del firmware y la verificación funcional de las principales capacidades del sistema. Se incluyen:

- La adquisición de temperatura ambiental mediante un sensor LM35.
- La detección de gases combustibles y humo mediante un sensor MQ-2.
- La adquisición de aceleración y velocidad angular mediante un sensor MPU-6050.
- La detección de inmovilidad prolongada, con un tiempo inicial de 30 s, y la generación de una prealarma cancelable de 15 s.
- La señalización visual mediante LEDs indicadores de estado y la generación de alertas sonoras mediante un buzzer.
- La visualización de información en un display LCD.
- La comunicación Bluetooth de bajo consumo (*Bluetooth Low Energy*, BLE) mediante un módulo HM-10, para transmitir información y eventos a un dispositivo externo.
- La configuración de parámetros de funcionamiento mediante pulsadores y un joystick.
- La selección de perfiles de usuario mediante el menú de configuración, con cuatro perfiles de parámetros independientes.
- El almacenamiento persistente de los parámetros de cada perfil y del perfil activo en la memoria Flash interna del microcontrolador.
  
Quedan fuera del alcance de este prototipo:

- La detección de gases distintos de aquellos a los que responde el sensor MQ-2, incluyendo la medición de concentración de oxígeno.
- La medición precisa y confiable de concentraciones de gases tóxicos.
- La validación del dispositivo para su utilización en operaciones industriales reales.
- La certificación del equipo para atmósferas explosivas.
- La implementación de una estación de supervisión industrial o infraestructura de comunicaciones de largo alcance.
- La implementación de un enlace de comunicación LoRa.
  
## 1.4 Análisis de sistemas similares

En el mercado argentino existen soluciones comerciales orientadas al monitoreo de condiciones ambientales y a la protección de trabajadores en entornos industriales. Entre ellas se encuentran los detectores portátiles multigás, que miden distintas variables atmosféricas y generan alertas ante condiciones potencialmente peligrosas. Algunos equipos incorporan también comunicación inalámbrica y detección de situaciones asociadas a la falta de movimiento del trabajador.

En la tabla 1.1 se resumen dos productos de referencia, el MicroRAE de Honeywell [1] y el GM300 de Hardkraft [2], que se muestran en las figuras 1.1 y 1.2.

*Tabla 1.1: productos comerciales de referencia para el monitoreo en espacios confinados.*

| Producto | Gases que mide | Detección de falta de movimiento | Comunicación | Señalización |
| :------- | :------------- | :------------------------------- | :----------- | :----------- |
| MicroRAE, de Honeywell | Oxígeno, gases combustibles, monóxido de carbono y sulfuro de hidrógeno | Alarma de hombre caído configurable | Opciones de conectividad inalámbrica hacia sistemas externos wifi, red de malla o ble | Visual y sonora ante condiciones de alerta |
| GM300, de Hardkraft | Gases combustibles, monóxido de carbono, sulfuro de hidrógeno y oxígeno | No posee | No posee | Visual, sonora y vibratoria ante condiciones de alerta |

<p align="center">
  <img src="Imagenes/1.4_Sistemas_similares/microRAE_Honeywell.png" alt="Detector MicroRAE de Honeywell" width="25%">
  <br>
  <em>Figura 1.1: detector multigás MicroRAE, de Honeywell. Fuente: [1].</em>
</p>

<p align="center">
  <img src="Imagenes/1.4_Sistemas_similares/GM300_hardkraft.png" alt="Detector GM300 de Hardkraft" width="25%">
  <br>
  <em>Figura 1.2: detector de gases GM300, de Hardkraft. Fuente: [2].</em>
</p>

Estas soluciones presentan funcionalidades similares a algunas de las contempladas en el trabajo y constituyen referencias del equipamiento utilizado en aplicaciones industriales. El prototipo propuesto busca integrar en un único dispositivo wearable sensores y funcionalidades que habitualmente se encuentran distribuidos en equipos independientes. Se plantea así una solución que acompañe al trabajador y combine el monitoreo de variables ambientales, la detección de períodos prolongados de inmovilidad y la generación de alertas locales.

---

# Capítulo 2: Introducción específica

En este capítulo se presentan los requisitos y los casos de uso del sistema, y se describen los módulos y las tecnologías de terceros que se utilizaron.

## 2.1 Requisitos

A partir de las necesidades identificadas y de los actores involucrados se establecieron los requisitos funcionales de la tabla 2.1. Cada requisito tiene un código único para facilitar su referencia durante el desarrollo y la evaluación.

*Tabla 2.1: requisitos funcionales del sistema.*

| ID | Requisito | Descripción |
| :- | :-------- | :---------- |
| RF-01 | Monitoreo de temperatura | El sistema deberá adquirir periódicamente la temperatura del entorno mediante el sensor LM35 y actualizar el valor disponible para su procesamiento. |
| RF-02 | Detección de gases | El sistema deberá adquirir una señal analógica mediante el sensor MQ-2, utilizada para detectar determinados gases combustibles y humo. |
| RF-03 | Detección de temperatura elevada | El sistema deberá comparar la temperatura adquirida con un umbral configurado y generar una condición de alerta cuando se supere dicho valor. |
| RF-04 | Detección de señal de gas elevada | El sistema deberá comparar la señal analógica proveniente del MQ-2 con un umbral configurado y generar una condición de alerta cuando corresponda. |
| RF-05 | Monitoreo inercial | El sistema deberá adquirir datos de aceleración y velocidad angular mediante el módulo MPU-6050. |
| RF-06 | Detección de inmovilidad | El sistema deberá procesar los datos del MPU-6050 para identificar períodos prolongados de inmovilidad. Como parámetro inicial se establece un período de 30 s sin movimiento detectado para iniciar una secuencia de prealarma. La inmovilidad no constituirá por sí sola una confirmación de caída. |
| RF-07 | Prealarma cancelable | Ante la detección de una condición persistente de inmovilidad, el sistema deberá iniciar una prealarma de 15 s que permita al operario cancelar el evento mediante un botón. Si no se recibe una cancelación durante ese intervalo, se generará una alerta de emergencia. |
| RF-08 | Generación de alertas locales | El sistema deberá señalizar visualmente los estados de funcionamiento y las condiciones de alerta mediante LEDs, y generar señales sonoras mediante un buzzer ante las condiciones de alarma definidas. La señalización visual deberá permitir distinguir el funcionamiento normal, las situaciones de prealarma, las alarmas activas y las fallas detectadas. |
| RF-09 | Comunicación Bluetooth | El sistema deberá transmitir información de estado y eventos relevantes mediante el módulo HM-10 hacia una aplicación externa, siempre que exista una conexión Bluetooth disponible. |
| RF-10 | Visualización local | El sistema deberá mostrar información de funcionamiento, mediciones y estados de alerta mediante una pantalla LCD. |
| RF-11 | Selección de perfil de usuario | El sistema deberá permitir seleccionar uno de los perfiles de usuario disponibles mediante el menú de configuración y cargar los parámetros asociados al perfil seleccionado. |
| RF-12 | Configuración | El sistema deberá permitir modificar los umbrales de temperatura y de señal analógica, así como los tiempos de detección de inmovilidad y de prealarma, correspondientes al perfil activo, mediante un menú interactivo accesible desde pulsadores y joystick. |
| RF-13 | Persistencia de configuración | El sistema deberá almacenar en la memoria Flash interna los parámetros de funcionamiento de cada perfil de usuario y el perfil activo, de modo que se conserven ante un reinicio. |
| RF-14 | Gestión de eventos simultáneos | El sistema deberá conservar y procesar los eventos de alerta detectados, evitando que una condición sobrescriba o descarte otra que también requiera atención. |
| RF-15 | Detección de fallas | El sistema deberá identificar las fallas de adquisición o comunicación con los periféricos que puedan ser detectadas por el firmware y señalizar el estado de falla correspondiente. |

Además de las funciones previstas, el prototipo debe cumplir condiciones relacionadas con su arquitectura, su funcionamiento y su integración, derivadas de la consigna de la asignatura. Los requisitos no funcionales se presentan en la tabla 2.2.

*Tabla 2.2: requisitos no funcionales del sistema.*

| ID | Requisito | Descripción |
| :- | :-------- | :---------- |
| RNF-01 | Arquitectura *bare metal* | El firmware deberá ejecutarse sin sistema operativo, mediante una arquitectura basada en eventos. |
| RNF-02 | Ejecución cíclica | El sistema deberá implementar un ejecutor cíclico cuya vuelta principal tenga una duración inferior a 1 ms. |
| RNF-03 | Temporización | Se deberá implementar una base de tiempo de 1 ms mediante SysTick y su correspondiente callback. |
| RNF-04 | No bloqueo | Las tareas de adquisición, procesamiento, visualización y comunicación deberán implementarse de manera no bloqueante. |
| RNF-05 | Modularidad | El firmware deberá organizarse siguiendo la estructura Escrutar, Procesar y Actuar. |
| RNF-06 | Máquinas de estado | El funcionamiento deberá modelarse mediante máquinas de estado con interfaces explícitas para intercambiar información y eventos. |
| RNF-07 | Bajo consumo | El firmware deberá contemplar estrategias de bajo consumo, evitando la ejecución innecesaria del microcontrolador cuando no existan tareas pendientes, siempre que ello sea compatible con los requerimientos de temporización y adquisición del sistema. |
| RNF-08 | Interacción | El sistema deberá contar con un menú interactivo y al menos dos modos de operación diferenciados. |
| RNF-09 | Integración de periféricos | Se deberán utilizar interfaces de comunicación SPI y/o I2C para la conexión y gestión de los periféricos correspondientes. |
| RNF-10 | Montaje | Los componentes deberán integrarse sobre una placa base, sin utilizar protoboard ni cables Dupont. |

Algunas decisiones tomadas durante el desarrollo ampliaron o restringieron en parte los requisitos, y se justifican en el capítulo 3. La principal modificación es en el requisito RF-05: el sensor inercial entrega aceleración y velocidad angular, pero para detectar la inmovilidad alcanzó con medir la aceleración, por lo que el trabajo utilizó solamente el acelerómetro. Además, el módulo adquirido como MPU-6050 trae un MPU-6500, como se explica en la sección 2.3.4.

## 2.2 Casos de uso

Una vez definidos los requisitos se describieron los principales escenarios de interacción mediante cuatro casos de uso: el monitoreo de las condiciones ambientales (tabla 2.3), la detección de inmovilidad prolongada (tabla 2.4), la gestión de perfiles y parámetros de configuración (tabla 2.5) y la recepción de notificaciones (tabla 2.6).

*Tabla 2.3: caso de uso CU-01, monitorear condiciones ambientales.*

| Elemento | Descripción |
| :------- | :---------- |
| Actor principal | Operario. |
| Objetivo | Detectar condiciones ambientales que superen los umbrales definidos para el funcionamiento del prototipo. |
| Precondiciones | a) El dispositivo se encuentra encendido y terminó el precalentamiento del MQ-2, de 30 s, durante el cual se muestra `Iniciando...` y no se mide. b) El sistema se encuentra en modo NORMAL. c) Existe un perfil activo y sus parámetros se encuentran cargados. d) El LM35 y el MQ-2 se encuentran disponibles. |
| Flujo principal | a) Cada 100 ms el sistema promedia las 10 muestras de temperatura y de gas que adquirió el ADC. b) Convierte la temperatura a grados Celsius y el gas a porcentaje de la escala. c) Compara ambos valores con los umbrales del perfil activo, aplicando la histéresis configurada. d) Si ningún valor supera su umbral y no hay otra condición de alerta ni de falla, el sistema se mantiene en modo NORMAL: el LED verde permanece encendido, el LCD muestra la temperatura, el gas, el estado del movimiento y el perfil activo, y cada 1 s se transmite por Bluetooth la trama `$STAT`. e) Si un valor supera su umbral, el sistema genera la alarma correspondiente: apaga el LED verde, enciende el LED rojo en forma fija, activa el buzzer en forma continua, reemplaza la pantalla por la de alarmas (`T:ALTA`, `T:BAJA` o `G:ALTA`) y transmite la trama `$ALRM`. f) La alarma permanece activa hasta que el valor baja del umbral menos la histéresis (o sube del mínimo más la histéresis). Si no quedan otras alarmas, el sistema vuelve a la pantalla normal y enciende el LED verde. |
| Flujos alternativos | a) Si coinciden varias condiciones, el LED rojo y el buzzer siguen a la de mayor prioridad (inmovilidad, gas y temperatura), y se transmiten las tramas de todas ellas. b) Si una lectura queda fuera del rango válido, o falla el bus de un periférico, durante tres ventanas seguidas, el sistema pasa al modo FALLA: no genera alarmas, muestra la fuente averiada en el LCD, señaliza con doble pulso del LED rojo y del buzzer, y transmite la trama `$FALL` cada 1 s. Una lectura inválida nunca se interpreta como una condición segura. c) Cuando la fuente averiada entrega tres lecturas válidas seguidas, el sistema vuelve al modo NORMAL. d) El botón Cancelar no desactiva las alarmas de gas ni de temperatura. |
| Postcondiciones | a) El estado de cada variable (normal, alta o baja) queda reflejado en el LED, el buzzer y el LCD. b) Los cambios de estado se comunican por Bluetooth. c) Mientras haya una alarma activa no se puede ingresar al modo SETUP. |

*Tabla 2.4: caso de uso CU-02, detectar inmovilidad prolongada.*

| Elemento | Descripción |
| :------- | :---------- |
| Actor principal | Operario. |
| Objetivo | Identificar una posible situación de emergencia asociada a la falta prolongada de movimiento del trabajador. |
| Precondiciones | a) El dispositivo se encuentra en modo NORMAL. b) Existe un perfil activo con el tiempo de inmovilidad (inicialmente de 30 s) y el tiempo de prealarma (inicialmente de 15 s) cargados. c) El módulo con el MPU-6500 respondió a la verificación de su identificación (`WHO_AM_I`) al iniciar. |
| Flujo principal | a) Cada 50 ms el sistema lee la aceleración de los tres ejes. b) Calcula cuánto cambió cada eje respecto de la lectura anterior, suma los tres cambios y la compara con el umbral de 0,1 g. c) Si la suma no supera el umbral durante diez lecturas seguidas (0,5 s), se considera que no hay movimiento y se cuenta el tiempo de inmovilidad. d) Si la inmovilidad se mantiene durante el tiempo configurado, el sistema genera la prealarma: apaga el LED verde, hace titilar el LED rojo y el buzzer (500 ms encendidos y 500 ms apagados), muestra en el LCD la cuenta regresiva de los segundos que faltan para la emergencia y transmite la trama `$PREA`. e) El operario puede cancelar la prealarma con el botón Cancelar. El sistema transmite la trama `$CANC`, reinicia el conteo y retoma el monitoreo. f) Si transcurre el tiempo de prealarma sin cancelación, el sistema genera la emergencia: el LED rojo queda encendido en forma fija, el buzzer suena en forma continua y se transmite la trama `$ALRM` con `TYPE:MOV`. g) La emergencia permanece activa hasta que el operario presiona Cancelar. |
| Flujos alternativos | a) Si se detecta movimiento antes de cumplirse el tiempo de inmovilidad, el conteo se reinicia. b) Un movimiento durante la prealarma o la emergencia no las cancela: solo las termina el botón Cancelar. c) La cancelación no desactiva las alarmas de gas ni de temperatura que permanezcan activas. d) Si coincide con una alarma de gas o de temperatura, la señalización sigue a la de mayor prioridad, y la prealarma, por ser cancelable, queda por debajo de ellas. e) Si falla el bus del sensor, el sistema pasa al modo FALLA. f) Si no hay un enlace Bluetooth, la señalización local se mantiene. |
| Postcondiciones | a) El evento queda reflejado en la señalización local y en el LCD (`MOV:PREALARMA` o `MOV:EMERGENCIA`). b) Si no se canceló la prealarma, se transmitió la notificación de emergencia. c) El sistema continúa monitoreando y mantiene las señalizaciones de los eventos activos. |

*Tabla 2.5: caso de uso CU-03, gestionar perfiles y parámetros de configuración.*

| Elemento | Descripción |
| :------- | :---------- |
| Actor principal | Técnico o responsable de configuración. |
| Objetivo | Seleccionar el perfil activo y consultar o modificar los parámetros de funcionamiento de cada perfil. |
| Precondiciones | a) El dispositivo se encuentra en modo NORMAL, sin alarma ni prealarma activa. b) Existen cuatro perfiles de usuario, con los valores iniciales o con los últimos guardados en la memoria Flash. |
| Flujo principal | a) El usuario presiona Enter y el sistema pasa al modo SETUP, en el que no mide ni transmite. El LCD muestra durante 1 s el nombre del modo y el LED verde titila. b) El LCD muestra una grilla de cuatro usuarios, con un cursor `>` que parte del perfil activo y un asterisco que marca el perfil activo. c) El usuario mueve el cursor con el joystick y abre el usuario elegido con Enter. d) El LCD muestra una lista con los siete parámetros del usuario (temperatura, gas y movimiento) y la opción `Activar`, con un contador `n/8`. e) El usuario recorre la lista con el joystick y abre un parámetro con Enter. f) El joystick cambia el valor, un paso por movimiento, dentro del rango permitido. g) El usuario presiona Enter. El sistema verifica el rango y que la diferencia entre el umbral máximo y el mínimo de temperatura supere el doble de la histéresis, y actualiza el valor en la memoria RAM. h) El usuario repite los pasos c) a g) con los parámetros y los usuarios que desee, y puede elegir `Activar` para dejar un usuario como perfil activo. i) Desde la grilla de usuarios, el usuario presiona Cancelar. Si hubo cambios, el LCD pregunta `Guardar cambios?`. j) Con Enter, el sistema guarda los cuatro perfiles y el perfil activo en la memoria Flash interna. k) El sistema vuelve al modo NORMAL y muestra durante 1 s el nombre del modo. |
| Flujos alternativos | a) Si el usuario presiona Cancelar mientras edita un valor, se descarta el valor y se conserva el anterior. b) Si el valor no cumple la verificación, no se aplica y se conserva el anterior. c) Si responde Cancelar a `Guardar cambios?`, se descartan los cambios y se restauran los valores del último registro guardado. d) Si no hay cambios, se sale al modo NORMAL sin preguntar ni escribir en la Flash. e) Si la Flash no contiene un registro válido (sin inicializar o con el CRC32 incorrecto), el sistema usa los valores iniciales. f) Si falla la escritura en la Flash, el registro dañado no se usa y la configuración válida anterior sigue vigente. |
| Postcondiciones | a) El perfil seleccionado queda como perfil activo. b) Los valores confirmados quedan guardados en la Flash, sin modificar los de los usuarios que no se cambiaron. c) El perfil activo se usa en el modo NORMAL. |

*Tabla 2.6: caso de uso CU-04, recibir notificaciones del dispositivo.*

| Elemento | Descripción |
| :------- | :---------- |
| Actor principal | Supervisor de seguridad e higiene. |
| Objetivo | Recibir la información y los eventos detectados por el dispositivo wearable. |
| Precondiciones | a) El módulo HM-10 se encuentra operativo. b) Una aplicación o terminal Bluetooth de bajo consumo está conectada al HM-10 y se encuentra dentro de su alcance. c) El dispositivo se encuentra en modo NORMAL o FALLA. |
| Flujo principal | a) La aplicación se conecta al HM-10. b) En modo NORMAL, el sistema transmite cada 1 s la trama `$STAT`, con el perfil activo, la temperatura, el gas, el estado del movimiento y el estado del sistema. c) Cuando cambia el estado de una alarma, el sistema transmite la trama del evento: `$ALRM` (temperatura, gas o emergencia de inmovilidad), `$PREA` (prealarma) o `$CANC` (cancelación de la prealarma). d) En modo FALLA, el sistema transmite la trama `$FALL` de cada fuente averiada, cada 1 s. e) La aplicación puede enviar la letra `b` para pedir el estado, y el sistema contesta con una trama `$STAT`. f) La aplicación identifica el tipo de trama y presenta la información al supervisor. |
| Flujos alternativos | a) Si la conexión se interrumpe, el sistema continúa con las alertas locales. La falta de enlace no se considera una falla. b) Si el enlace se restablece, el sistema reanuda la transmisión. c) En el arranque y en el modo SETUP no se transmite. |
| Postcondiciones | a) El supervisor dispone de la información transmitida mientras el enlace estuvo operativo. |

## 2.3 Descripción de los módulos y tecnologías utilizadas

En esta sección se describen los módulos y componentes comerciales que se utilizaron en el trabajo. Son módulos del tipo Arduino y componentes electrónicos de fácil acceso. De cada uno se indican sus características principales y el motivo de su elección.

### 2.3.1 Plataforma NUCLEO-F103RB

El trabajo se desarrolló sobre la placa NUCLEO-F103RB, que incorpora el microcontrolador STM32F103RB, de núcleo Arm Cortex-M3, con 128 KB de memoria Flash y 20 KB de memoria RAM [3]. La placa integra el programador y depurador ST-LINK [4]. Se eligió por ser la placa base utilizada en todos los trabajos prácticos de la materia.

### 2.3.2 Sensor de temperatura LM35

El LM35 es un sensor de temperatura analógico cuya salida aumenta 10 mV por cada grado Celsius en el rango de 2 °C a 150 °C [5], [6]. Se utilizó el circuito integrado en encapsulado TO-92, sin módulo adicional, que se muestra en la figura 2.1. Según su hoja de datos, tiene una precisión de ±0,5 °C a 25 °C y un consumo de unos 60 µA [5].

<p align="center">
  <img src="Imagenes/2.3_Modulos/lm35.png" alt="Sensor de temperatura LM35" width="25%">
  <br>
  <em>Figura 2.1: sensor de temperatura LM35 en encapsulado TO-92.</em>
</p>

Se eligió por su bajo costo, su alta disponibilidad en el mercado, su amplio rango de temperatura, su buena precisión y su bajo consumo, y sobre todo porque su salida es compatible con la entrada de 3,3 V de la placa NUCLEO.

### 2.3.3 Sensor de gases MQ-2 (módulo FC-22)

El MQ-2 es un sensor de gases de tipo semiconductor que responde a gases combustibles y humo [7]. Se utilizó el módulo FC-22, que integra el sensor junto con su circuito de acondicionamiento y se muestra en la figura 2.2. El módulo tiene cuatro pines: alimentación (`VCC`), masa (`GND`), una salida digital (`DO`), que se activa al superar un umbral ajustable con un potenciómetro, y una salida analógica (`AO`), cuya tensión depende de la concentración de gas. El módulo se alimenta con 5 V porque el calentador del sensor lo requiere, y su salida analógica puede acercarse a esa tensión. El sensor responde a una mezcla de gases y no es selectivo, por lo que no permite medir la concentración de un gas en particular.

<p align="center">
  <img src="Imagenes/2.3_Modulos/mq2.png" alt="Módulo FC-22 con el sensor MQ-2" width="30%">
  <br>
  <em>Figura 2.2: módulo FC-22 con el sensor de gases MQ-2.</em>
</p>

Se eligió el MQ-2 como alternativa a los sensores específicos que harían falta para controlar las condiciones atmosféricas de un espacio confinado, que son de mayor costo. Permite detectar determinados gases combustibles y humo, pero no alcanza para evaluar integralmente esas condiciones. En el trabajo se lo utilizó a modo de ejemplo: como el sistema trabaja con un porcentaje configurable de la escala de medición, el sensor puede reemplazarse por otro tipo. Las limitaciones y las posibles mejoras se discuten en la sección 5.2.

### 2.3.4 Sensor inercial MPU-6500 (módulo GY-521)

El módulo GY-521, que se muestra en la figura 2.3, integra el sensor inercial MPU-6500, que contiene un acelerómetro y un giróscopo de tres ejes cada uno y se comunica por el bus I2C (*Inter-Integrated Circuit*) [8]. En el trabajo se utilizó solamente el acelerómetro. Con el pin `AD0` conectado a GND, la dirección I2C de 7 bits es `0x68`, y el registro de identificación `WHO_AM_I` devuelve `0x70`. El módulo se alimenta con 5 V y su regulador interno entrega 3,3 V al chip. Las resistencias *pull-up* del bus I2C del módulo, según se midió en el trabajo, quedan a 3,3 V.

<p align="center">
  <img src="Imagenes/2.3_Modulos/MPU_6050.png" alt="Módulo GY-521" width="30%">
  <br>
  <em>Figura 2.3: módulo GY-521 con el sensor MPU-6500.</em>
</p>

El módulo se adquirió como MPU-6050 y, al leer el registro `WHO_AM_I`, se comprobó que el chip es un MPU-6500, de la misma familia. Se eligió porque, si bien figura en el catálogo del fabricante como no recomendado para nuevos diseños [9], todavía se consigue con facilidad en el mercado argentino, su precio es económico, su precisión es suficiente para la aplicación y se comunica por I2C.

### 2.3.5 Display LCD 16x2 con adaptador PCF8574

El display LCD de 16 columnas y 2 filas, compatible con el controlador HD44780, se conecta por I2C mediante un adaptador basado en el expansor de entradas y salidas PCF8574, que recibe los comandos por el bus y los transfiere al display [6], [10]. El conjunto se muestra en la figura 2.4. La dirección I2C del adaptador es `0x27`, y este se alimenta con 5 V, con sus resistencias *pull-up* conectadas a 5 V.

<p align="center">
  <img src="Imagenes/2.3_Modulos/lcd_i2c.jpg" alt="Display LCD 16x2 y adaptador I2C con PCF8574" width="35%">
  <br>
  <em>Figura 2.4: display LCD de 16x2 y adaptador I2C con PCF8574.</em>
</p>

Se eligió el display de 16x2 porque alcanza para mostrar toda la información de manera clara, y el adaptador con PCF8574 porque reduce de forma significativa la cantidad de pines del microcontrolador que se utilizan.

### 2.3.6 Módulo Bluetooth HM-10

El HM-10 es un módulo de comunicación Bluetooth de bajo consumo (*Bluetooth Low Energy*, BLE) que se controla por puerto serie y se muestra en la figura 2.5. Su velocidad por defecto es de 9600 bit/s [6] y su nivel lógico es de 3,3 V. Según el fabricante, su alcance llega a 100 m sin obstáculos [11].

<p align="center">
  <img src="Imagenes/2.3_Modulos/HM-10.png" alt="Módulo Bluetooth HM-10" width="35%">
  <br>
  <em>Figura 2.5: módulo Bluetooth de bajo consumo HM-10.</em>
</p>

Se eligió por su bajo costo, su alta disponibilidad, su bajo consumo y su buen alcance. La tecnología Bluetooth se seleccionó por su simplicidad de integración y por resultar adecuada para las pruebas de comunicación previstas en el prototipo. Su alcance limitado es una restricción para una aplicación real en espacios confinados, como se analiza en la sección 5.2.

### 2.3.7 Joystick KY-023, pulsadores, LEDs y buzzer pasivo

El módulo joystick analógico KY-023, que se muestra en la figura 2.6, entrega dos tensiones, una por cada eje, y tiene un pulsador que se activa al presionar la palanca. Sus cinco pines son `GND`, la alimentación, `VRx`, `VRy` y `SW`.

<p align="center">
  <img src="Imagenes/2.3_Modulos/joystick.png" alt="Módulo joystick KY-023" width="25%">
  <br>
  <em>Figura 2.6: módulo joystick analógico KY-023.</em>
</p>

Además se utilizaron dos pulsadores táctiles (Cancelar y Enter), un LED verde, un LED rojo y un buzzer pasivo, que a diferencia del activo necesita una señal alterna para sonar. Los pulsadores requirieron resistencias de 4,7 kΩ y de 100 Ω y un capacitor de 100 nF, cada LED una resistencia de 330 Ω y el buzzer un transistor NPN BC547, una resistencia de 1 kΩ y un diodo 1N4007. Los circuitos se detallan en la sección 3.1.3.

### 2.3.8 Conversor de nivel lógico I2C

El conversor de nivel es un módulo bidireccional de cuatro canales basado en el transistor BSS138 [12], que se muestra en la figura 2.7. Cada canal conecta un lado de baja tensión (`LV`) con un lado de alta tensión (`HV`), y cada línea del bus I2C utiliza un canal. En el trabajo se utilizaron dos canales, uno para `SCL` y otro para `SDA`. Fue necesario porque los módulos del bus I2C trabajan con niveles lógicos distintos: el adaptador del LCD tiene sus *pull-up* a 5 V y el módulo del sensor inercial las tiene a 3,3 V.

<p align="center">
  <img src="Imagenes/2.3_Modulos/conversor_logico.png" alt="Conversor de nivel lógico de cuatro canales con BSS138" width="25%">
  <br>
  <em>Figura 2.7: conversor de nivel lógico bidireccional de cuatro canales con BSS138.</em>
</p>

---

# Capítulo 3: Diseño e implementación

En este capítulo se describen el diseño del hardware y del firmware del sistema, los criterios utilizados, los problemas encontrados y la justificación de las decisiones adoptadas.

## 3.1 Hardware del sistema

En la figura 3.1 se presenta una primera propuesta de los módulos de hardware del prototipo, que se basa en los elementos presentados en el capítulo 2 y en los requisitos de la sección 2.1. Las entradas son los sensores y los controles del usuario, y las salidas son las señalizaciones locales y el enlace Bluetooth. A partir de esta propuesta se eligió cada componente comparando alternativas (sección 3.1.2) y se definieron sus conexiones (sección 3.1.3).

<p align="center">
  <img src="Imagenes/3.1_Hardware/Diagrama_en_bloques.png" alt="Primera propuesta de los módulos de hardware" width="80%">
  <br>
  <em>Figura 3.1: primera propuesta de los módulos de hardware del prototipo. ADC: conversor analógico-digital. GPIO: entradas y salidas de propósito general. PWM: modulación por ancho de pulso. UART: puerto serie. I2C: bus de comunicación entre circuitos integrados.</em>
</p>

### 3.1.1 Diagrama de módulos de hardware

En la figura 3.2 se muestra la versión final de los módulos del prototipo, con los componentes elegidos y sus interconexiones. El núcleo del sistema es la placa NUCLEO-F103RB. Los sensores analógicos (LM35, MQ-2 y joystick) se conectan al ADC y los pulsadores a entradas digitales. El sensor inercial MPU-6500 y el LCD se conectan al bus I2C a través de un conversor de nivel, que separa un lado de 3,3 V, al que se conecta el MPU-6500, de un lado de 5 V, al que se conecta el LCD. El enlace Bluetooth utiliza la interfaz serie, y el buzzer, que es pasivo, se maneja con una señal PWM (*Pulse Width Modulation*) a través de un transistor.

<p align="center">
  <img src="Imagenes/3.1_Hardware/diagrama_hardware_final.png" alt="Versión final de los módulos de hardware" width="90%">
  <br>
  <em>Figura 3.2: versión final de los módulos de hardware del nodo wearable. ADC: conversor analógico-digital. BLE: Bluetooth de bajo consumo. SCL y SDA: líneas de reloj y de datos del bus I2C.</em>
</p>

### 3.1.2 Elección de los componentes

Para cada módulo con alternativas relevantes se compararon las opciones consideradas, como se muestra en las tablas 3.1 a 3.6. La NUCLEO-F103RB es la placa de la materia, y los pulsadores, los LEDs y el buzzer son componentes básicos que no requieren comparación.

*Tabla 3.1: comparación de sensores de temperatura.*

| Alternativa | Tecnología | Interfaz | Observaciones | Elegido |
| :---------- | :--------- | :------- | :------------ | :-----: |
| LM35 | Circuito integrado con salida lineal de 10 mV/°C | Analógica (ADC) | Sin calibración ni linealización. Entre 2 °C y 150 °C la salida va de 0,02 V a 1,5 V, compatible con el ADC de 3,3 V [5] | Sí |
| Termistor NTC | Resistencia que disminuye al aumentar la temperatura | Analógica (ADC), con divisor resistivo | Respuesta no lineal: requiere linealización y calibración | No |
| Termistor PTC | Resistencia que aumenta al aumentar la temperatura | Analógica (ADC), con divisor resistivo | Respuesta no lineal: requiere linealización y calibración | No |

*Tabla 3.2: comparación de sensores de gases.*

| Alternativa | Tecnología | Interfaz | Observaciones | Elegido |
| :---------- | :--------- | :------- | :------------ | :-----: |
| MQ-2 | Semiconductor | Analógica y digital | Responde a gases combustibles y humo. El calentador se alimenta con 5 V constantes [7] | Sí |
| MQ-7 | Semiconductor | Analógica y digital | Específico para monóxido de carbono. El calentador debe alimentarse de forma cíclica, con 5 V durante 60 s y 1,4 V durante 90 s, lo que complica su implementación [13] | No |
| Sensor electroquímico | Celda electroquímica | Depende del modelo | Específico para un gas, como oxígeno o monóxido de carbono, y de mayor precisión. Tiene mayor costo | No |

*Tabla 3.3: comparación de sensores inerciales.*

| Alternativa | Tecnología | Interfaz | Observaciones | Elegido |
| :---------- | :--------- | :------- | :------------ | :-----: |
| MPU-6500 (módulo GY-521) | Acelerómetro y giróscopo de tres ejes | I2C y SPI | Se consigue con facilidad en el mercado local y es económico. Figura como no recomendado para nuevos diseños [9] | Sí |
| LSM6DS3 | Acelerómetro y giróscopo de tres ejes | I2C y SPI | Fabricado por STMicroelectronics. Alimentación de 1,71 V a 3,6 V [14]. Menor disponibilidad en el mercado local y precio elevado | No |

*Tabla 3.4: comparación de módulos Bluetooth.*

| Alternativa | Tecnología | Interfaz | Observaciones | Elegido |
| :---------- | :--------- | :------- | :------------ | :-----: |
| HM-10 | Bluetooth de bajo consumo (BLE) | Serie (UART) | Alcance de hasta 100 m sin obstáculos, según el fabricante [11] | Sí |
| HC-06 | Bluetooth clásico | Serie (UART) | No es de bajo consumo | No |

*Tabla 3.5: comparación de displays.*

| Alternativa | Tecnología | Interfaz | Observaciones | Elegido |
| :---------- | :--------- | :------- | :------------ | :-----: |
| LCD de 16x2 con PCF8574 | Display de caracteres HD44780, con 2 filas de 16 caracteres | I2C | Alcanza para mostrar toda la información del sistema | Sí |
| LCD de 20x4 con PCF8574 | Display de caracteres HD44780, con 4 filas de 20 caracteres | I2C | Mayor superficie, que no hace falta porque con dos filas alcanza | No |

*Tabla 3.6: comparación de conversores de nivel lógico para el bus I2C.*

| Alternativa | Tecnología | Interfaz | Observaciones | Elegido |
| :---------- | :--------- | :------- | :------------ | :-----: |
| Conversor de cuatro canales con BSS138 | Transistor MOSFET discreto con resistencias *pull-up* | Bidireccional, para buses de colector abierto como I2C | Su velocidad alcanza para el bus de 100 kHz del trabajo [12] | Sí |
| TXS0108E | Circuito integrado de ocho canales, con detección automática del sentido | Bidireccional, apto para I2C | Admite hasta 1,2 Mbit/s en colector abierto [15], más de lo necesario | No |

### 3.1.3 Esquema de conexiones

El esquema eléctrico se dibujó en KiCad y se presenta en la figura 3.3. La asignación de pines de la NUCLEO-F103RB se resume en la tabla 3.7.

<p align="center">
  <img src="Imagenes/3.1_Hardware/esquema_electrico.png" alt="Esquema eléctrico del nodo wearable" width="100%">
  <br>
  <em>Figura 3.3: esquema eléctrico del nodo wearable, dibujado en KiCad. M1 a M7: módulos enchufables. U1: placa NUCLEO-F103RB.</em>
</p>

*Tabla 3.7: asignación de pines de la placa NUCLEO-F103RB. Entre paréntesis, el nombre del pin en el conector Arduino.*

| Pin de la NUCLEO | Señal | Módulo o componente |
| :--------------- | :---- | :------------------ |
| `PA0` (`A0`) | Entrada analógica | Salida `VOUT` del LM35 |
| `PA1` (`A1`) | Entrada analógica | Salida `AO` del MQ-2, a través de un divisor |
| `PA4` (`A2`) | Entrada analógica | Eje `VRx` del joystick |
| `PB0` (`A3`) | Entrada analógica | Eje `VRy` del joystick |
| `PB10` (`D6`) | Entrada digital | Pulsador `SW` del joystick |
| `PC1` (`A4`) | Entrada digital | Pulsador Enter |
| `PC0` (`A5`) | Entrada digital | Pulsador Cancelar |
| `PB4` (`D5`) | Salida digital | LED verde |
| `PB5` (`D4`) | Salida digital | LED rojo |
| `PA6` (`D12`) | PWM (`TIM3_CH1`) | Buzzer pasivo, a través de un transistor |
| `PB8` (`D15`) | `SCL` del bus I2C | Módulo GY-521 y conversor de nivel hacia el LCD |
| `PB9` (`D14`) | `SDA` del bus I2C | Módulo GY-521 y conversor de nivel hacia el LCD |
| `PA9` (`D8`) | `USART1_TX` | Pin `RXD` del HM-10 |
| `PA10` (`D2`) | `USART1_RX` | Pin `TXD` del HM-10 |

El prototipo se alimenta por el conector USB de la NUCLEO-F103RB, que entrega 5 V, y el regulador de la placa genera los 3,3 V. En la tabla 3.8 se indican los módulos conectados a cada riel.

*Tabla 3.8: rieles de alimentación y módulos conectados.*

| Riel | Origen en la NUCLEO | Módulos alimentados |
| :--- | :------------------ | :------------------ |
| 3,3 V | Pin `3V3` | Joystick, HM-10 y lado de baja tensión del conversor de nivel |
| 5 V | Pin `5V` | LM35, MQ-2, LCD con PCF8574, GY-521, buzzer y lado de alta tensión del conversor de nivel |
| GND | Pines `GND` | Todos |

A continuación se explican los problemas encontrados y las decisiones de diseño del circuito.

El calentador del MQ-2 consume un pico de corriente al conectarse que hacía caer los 5 V, con caracteres erróneos en el LCD y fallas de la placa. Se solucionó con un capacitor electrolítico de 470 µF y uno cerámico de 100 nF entre 5 V y GND, junto al módulo.

La salida del MQ-2 puede llegar a 5 V, pero el pin `PA1` no tolera más de 3,3 V. Se usó un divisor con una resistencia de 10 kΩ entre `AO` y `PA1` y dos en serie entre `PA1` y GND, de modo que la tensión máxima resulta de la ecuación (3.1). Con esos valores, la impedancia vista por el ADC (6,7 kΩ) queda dentro del límite que admite el microcontrolador [3]. El divisor también hace que un módulo desconectado lea 0 V, en lugar de conservar la carga del canal anterior.

$$V_{PA1} = 5\ \text{V} \cdot \frac{20\ \text{k}\Omega}{10\ \text{k}\Omega + 20\ \text{k}\Omega} = 3{,}33\ \text{V} \qquad (3.1)$$

El LM35 se alimenta con 5 V porque necesita al menos 4 V. Su salida entrega 10 mV por grado y no supera 1,5 V en el rango medido, por lo que se conectó directamente al ADC. Se agregó una resistencia de 10 kΩ entre `PA0` y GND para que, desconectado, lea 0 V. El joystick se alimentó con 3,3 V para que sus salidas no superen el rango del ADC.

El adaptador del LCD tiene sus *pull-ups* a 5 V y el módulo GY-521 a 3,3 V, y el PCF8574 exige un nivel alto de al menos 3,5 V. Por eso se agregó un conversor de nivel bidireccional con BSS138 entre ambos lados del bus. La dirección del MPU-6500 se fijó en `0x68`, con el pin `AD0` a GND.

El buzzer resultó pasivo, por lo que se lo excita con un PWM de 2,5 kHz. Como consume 70 mA, más de lo que entrega un pin, se maneja con un transistor BC547, protegido con un diodo 1N4007. Cada pulsador lleva el mismo circuito que el pulsador de usuario B1 de la NUCLEO-F103RB.

### 3.1.4 Lista de materiales

En la tabla 3.9 se presenta la lista de materiales del prototipo. Los precios son estimados, tomados como referencia de las compras realizadas, y se expresan en pesos argentinos (ARS) al 07/12/2026.

*Tabla 3.9: lista de materiales del prototipo.*

| Ítem | Componente | Cantidad | Función en el sistema | Interfaz | Precio unitario (ARS) | Subtotal (ARS) |
| :--: | :--------- | :------: | :-------------------- | :------- | --------------------: | -------------: |
| 1 | Placa NUCLEO-F103RB | 1 | Microcontrolador STM32F103RB | - | 25.000 | 25.000 |
| 2 | Sensor de temperatura LM35 (TO-92) | 1 | Temperatura ambiente | ADC | 7.120 | 7.120 |
| 3 | Módulo FC-22 con sensor MQ-2 | 1 | Gases combustibles y humo | ADC | 5.189 | 5.189 |
| 4 | Módulo GY-521 con sensor MPU-6500 | 1 | Aceleración | I2C | 6.580 | 6.580 |
| 5 | Display LCD 16x2 (HD44780) | 1 | Visualización local | I2C | 7.071 | 7.071 |
| 6 | Adaptador I2C PCF8574 para LCD | 1 | Interfaz I2C del LCD | I2C | 6.561 | 6.561 |
| 7 | Módulo Bluetooth HM-10 | 1 | Enlace BLE con el celular | UART | 7.019 | 7.019 |
| 8 | Joystick analógico con pulsador | 1 | Navegación del menú | ADC y GPIO | 3.618 | 3.618 |
| 9 | Buzzer pasivo tipo PC | 1 | Alarma sonora | PWM (`TIM3_CH1`) con transistor | 1.901 | 1.901 |
| 10 | Transistor NPN BC547 | 1 | Llave que maneja el buzzer desde `PA6` | GPIO | 160 | 160 |
| 11 | Resistencia de 1 kΩ | 1 | Corriente de base del transistor del buzzer | - | 50 | 50 |
| 12 | Diodo 1N4007 | 1 | En paralelo con el buzzer, en polarización inversa, protege al transistor | - | 125 | 125 |
| 13 | LED verde | 1 | Indicador de estado normal | GPIO | 316 | 316 |
| 14 | LED rojo | 1 | Indicador de prealarma, alarma y falla | GPIO | 316 | 316 |
| 15 | Resistencia de 330 Ω | 2 | Limitación de corriente de los LEDs | - | 50 | 100 |
| 16 | Pulsador táctil | 2 | Cancelar y Enter | GPIO | 400 | 800 |
| 17 | Resistencia de 4,7 kΩ | 3 | *Pull-up* de cada pulsador, como en B1 | - | 50 | 150 |
| 18 | Resistencia de 100 Ω | 3 | En serie con el capacitor del filtro de cada pulsador | - | 50 | 150 |
| 19 | Capacitor cerámico de 100 nF | 3 | Filtro RC de cada pulsador | - | 200 | 600 |
| 20 | Resistencia de 10 kΩ | 4 | Divisor del MQ-2 (3 unidades) y *pull-down* de `PA0` (1 unidad) | - | 50 | 200 |
| 21 | Capacitor electrolítico de 470 µF y 16 V | 1 | Reserva de los 5 V del MQ-2 para el pico del calentador | - | 550 | 550 |
| 22 | Capacitor cerámico de 100 nF | 1 | Desacople de los 5 V del MQ-2 | - | 200 | 200 |
| 23 | Conversor de nivel lógico bidireccional de 4 canales (BSS138) | 1 | Separa el lado de 3,3 V del lado de 5 V del bus I2C | I2C | 4.000 | 4.000 |
| 24 | Placa de circuito impreso (PCB) de 15 x 15 cm (*shield* sobre la NUCLEO) | 1 | Base de montaje soldado | - | 8.000 | 8.000 |
| | Total estimado | | | | | 85.776 |

### 3.1.5 Montaje

Para cumplir RNF-10, la placa base se diseñó en KiCad como un circuito impreso que se enchufa sobre la NUCLEO por los conectores Arduino, del tipo conocido como *shield*. Todos los pines usados por el sistema están en esos conectores, por lo que no hacen falta cables entre placas.

El nodo se lleva en el cinturón, por lo que la cara frontal reúne los elementos que usa el operario: el LCD, los pulsadores, el joystick y los LEDs. El LCD se montó sobre cuatro separadores M3 de 15 mm, y debajo de él se ubicaron el MPU-6500, el HM-10 y el conversor de nivel, lo que redujo la superficie de la placa. El adaptador PCF8574 va soldado al LCD y se une a la placa con cuatro cables soldados. El MQ-2 y el LM35 se ubicaron en el borde superior, en contacto con el aire y separados entre sí, para que el calor del calentador del MQ-2 no altere la lectura de temperatura. Los módulos se enchufan en zócalos hembra y los componentes discretos son de inserción.

La placa, de simple faz y de 92 × 110 mm, se diseñó para fresarse con una máquina CNC (control numérico computarizado). La cara de cobre se muestra en la figura 3.4.

<p align="center">
  <img src="Imagenes/3.1_Hardware/pcb_cnc/pcb_dorso.png" alt="Cara de cobre de la placa de simple faz" width="70%">
  <br>
  <em>Figura 3.4: cara de cobre de la placa de simple faz para fresar con CNC, vista desde abajo.</em>
</p>

En las figuras 3.5 y 3.6 se muestran, como referencia, las vistas 3D de la placa con los componentes montados. Los módulos se ven como zócalos vacíos porque KiCad no incluye sus modelos.

<p align="center">
  <img src="Imagenes/3.1_Hardware/pcb_cnc/pcb_3d.png" alt="Vista 3D en perspectiva de la placa CNC" width="70%">
  <br>
  <em>Figura 3.5: vista 3D en perspectiva de la placa para CNC, con el LCD sobre los separadores. El LED verde se ve rojo por el modelo 3D utilizado.</em>
</p>

<p align="center">
  <img src="Imagenes/3.1_Hardware/pcb_cnc/pcb_frente.png" alt="Vista 3D frontal de la placa CNC" width="60%">
  <br>
  <em>Figura 3.6: vista 3D frontal de la placa para CNC. El LED verde se ve rojo por el modelo 3D utilizado.</em>
</p>

### 3.1.6 Fotos del montaje

Durante el desarrollo, el prototipo se armó sobre una placa de pruebas (*protoboard*), como se muestra en la figura 3.7. La placa diseñada se está terminando de montar, y esta imagen se reemplazará por la de la nueva placa.

<p align="center">
  <img src="Imagenes/3.1_Hardware/montaje_protoboard.jpg" alt="Prototipo armado en protoboard" width="55%">
  <br>
  <em>Figura 3.7: prototipo armado sobre protoboard durante el desarrollo.</em>
</p>


## 3.2 Firmware del sistema

El código fuente se encuentra en el [repositorio del trabajo](https://github.com/JazminRo13/tdse-tf_2026-2doC_1A-08).

### 3.2.1 Arquitectura y módulos de software

El firmware se diseñó como una aplicación *bare metal*, sin sistema operativo, con un ejecutivo cíclico gobernado por la interrupción de SysTick de 1 ms. En cada tick se ejecuta la vuelta completa del ejecutivo, que debe durar menos de 1 ms (RNF-02), y el sistema responde a eventos intercambiados entre tareas. Todas las tareas son no bloqueantes (RNF-04).

El código se diseñó según el patrón Escrutar, Procesar y Actuar (RNF-05). Cada tarea consta de un archivo de código y su encabezado, un archivo de atributos con los tipos de eventos y estados y las estructuras de configuración y datos, y, si recibe pedidos de otras tareas, un archivo de interfaz con las funciones para enviárselos. `task_system` guarda los eventos en una cola circular de 16 posiciones, `task_ble` encola hasta seis tramas, y `task_actuator` y `task_display` conservan solo el último pedido. En cada vuelta, el ejecutivo recorre la lista de tareas y mide con el contador de ciclos DWT (*Data Watchpoint and Trace*) el número de ejecuciones y los tiempos de mejor y peor caso.

Las tareas se comunican por eventos y por una estructura de lecturas. `task_sensor` solo escruta: los pulsadores y el joystick generan un evento por cada pulsación, y las lecturas del ADC y del MPU-6500 se guardan en una única estructura, `sensor_data_t`, que se avisa a `task_system` con un solo evento, `EV_SYS_SENSORS`, que lleva el puntero a la estructura. `task_system` procesa: según el modo, pasa las lecturas a los módulos de cada sensor, que hacen la conversión, los umbrales y la detección de fallas, y con su estado decide las alarmas, el modo FALLA y la pantalla. Por último actúa, pidiendo a `task_actuator` el patrón de cada LED y del buzzer, enviando el texto a `task_display` y pidiendo a `task_ble` las tramas del Bluetooth. Con esta estructura se pueden sumar sensores analógicos o digitales sin crear un evento para cada uno, y las lecturas no se pierden aunque haya un cartel en pantalla. Los módulos `temp_sensor`, `gas_sensor` y `motion_sensor` no son tareas ni tocan el hardware: son bibliotecas de cálculo (conversión, umbrales, histéresis y detección de fallas) que solo usa `task_system`, y las demás tareas reciben los resultados dentro de los eventos.

El orden de ejecución de las tareas en cada tick es el siguiente: `task_sensor`, `task_system`, `task_display`, `task_actuator` y `task_ble`.

En la figura 3.8 se muestran los módulos del software y sus interconexiones. Las tareas se comunican mediante las funciones de sus archivos de interfaz. La lógica de cada sensor se diseñó como tipos abstractos de datos.

<p align="center">
  <img src="Imagenes/3.2_Firmware/diagrama_modulos_software.png" alt="Módulos del software y sus interconexiones" width="90%">
  <br>
  <em>Figura 3.8: diagrama de los módulos del software y sus interconexiones.</em>
</p>

En la tabla 3.10 se describe la función y el rol de cada módulo.

*Tabla 3.10: funcionalidad y rol de los módulos de software.*

| Módulo | Descripción | Rol |
| :----- | :---------- | :-- |
| `app` | Llama a las funciones de inicialización y de actualización de las tareas y mide los tiempos de ejecución | Sistema |
| `task_sensor` | Lee los pulsadores, el joystick, el ADC y el MPU-6500. Manda eventos de los pulsadores y publica las lecturas en `sensor_data_t` con el evento `EV_SYS_SENSORS` | Subsistema |
| `task_system` | Gestiona los modos de operación, la prioridad de los eventos, la persistencia en Flash y el menú | Subsistema |
| `task_actuator` | Maneja los LEDs y el buzzer con sus patrones temporales | Subsistema |
| `task_display` | Mantiene la imagen del LCD y la actualiza un carácter por tick | Subsistema |
| `task_ble` | Transmite las tramas por UART con una cola de transmisión | Subsistema |
| `temp_sensor` | Convierte el promedio del ADC a décimas de grado, valida el rango y compara con el umbral con histéresis | Tipo abstracto de datos |
| `gas_sensor` | Convierte la lectura a porcentaje de la escala del ADC y compara con el umbral con histéresis | Tipo abstracto de datos |
| `motion_sensor` | Evalúa el movimiento a partir de la variación de la aceleración | Tipo abstracto de datos |
| `profile` | Mantiene los parámetros de cada perfil de usuario | Tipo abstracto de datos |
| `adc_dma` | Gestiona el ADC por DMA con disparo por temporizador | Controlador |
| `i2c_bus` | Gestiona las transferencias I2C no bloqueantes con una cola | Controlador |
| `display` | Maneja el LCD mediante el PCF8574 | Controlador |

### 3.2.2 Modos de operación

El sistema tiene cuatro modos de operación: INICIO, NORMAL, SETUP y FALLA. La prealarma y la alarma son estados dentro del modo NORMAL, no modos independientes. El modo FALLA señaliza que un sensor no funciona, para que el operario no confíe en el dispositivo mientras no pueda medir correctamente (RF-15). En la tabla 3.11 se resumen las transiciones entre modos.

*Tabla 3.11: transiciones entre los modos de operación.*

| Modo actual | Evento | Condición | Modo siguiente |
| :---------- | :----- | :-------- | :------------- |
| INICIO | Fin del precalentamiento del MQ-2 | 30 s | NORMAL |
| NORMAL | Enter | Sin alarma ni prealarma activa | SETUP |
| SETUP | Cancelar | Desde la pantalla principal del menú | NORMAL |
| NORMAL | Falla detectada | Lectura fuera de rango, error del bus o tiempo de espera | FALLA |
| FALLA | Recuperación | Tres lecturas válidas seguidas del sensor averiado | NORMAL |

Al encender, el sistema arranca en el modo INICIO, que dura el tiempo de precalentamiento del MQ-2 (30 s). Durante ese tiempo los sensores no miden ni los botones responden. Al terminar pasa a NORMAL.

Solo el modo NORMAL mide, transmite y genera alarmas. En él se evalúan en forma independiente la temperatura, el gas y la inmovilidad. Con una alarma de temperatura o de gas activa, la pantalla normal se reemplaza por una de alarmas. El sistema sigue midiendo, por lo que se suman o se quitan alarmas. Las pantallas principales se muestran en la figura 3.12. Si coinciden varias condiciones, la prioridad es: emergencia de inmovilidad, gas y temperatura, ya sea alta o baja. La prealarma de inmovilidad, por ser cancelable, queda por debajo de gas y temperatura. El LED rojo y el buzzer siguen al evento de mayor prioridad, y todas las tramas se envían igualmente, sin descartar eventos (RF-14).

Para la inmovilidad se considera que hay movimiento cuando la suma de la variación de los tres ejes de aceleración entre dos lecturas supera 0,1 g. Se usa la variación y no el valor absoluto, de modo que no hace falta calibrar el sensor. Un movimiento no cancela la prealarma ni la emergencia: las dos se terminan solo con el botón Cancelar, de modo que una emergencia queda activa hasta que alguien la reconozca. Ese botón también retrocede en el menú, pero no desactiva las alarmas de gas ni de temperatura.

En SETUP no se mide ni se transmite, por lo que no pueden producirse alarmas mientras se edita la configuración. Una falla que ocurra durante SETUP se declara al volver al modo NORMAL.

En FALLA el sistema queda fuera de servicio, cualquiera sea el sensor averiado: se siguen evaluando los sensores que funcionan, pero ninguno genera alarmas, y la falla tiene prioridad sobre las que estuvieran activas. La pantalla indica las fuentes averiadas y se envía por Bluetooth una trama de falla cada 1 s. El sistema sale de este modo solo cuando todas se recuperan.

La señalización de cada estado se resume en la tabla 3.12.

*Tabla 3.12: señalización local de cada estado.*

| Estado | LED verde | LED rojo | Buzzer |
| :----- | :-------: | :------: | :----- |
| Normal | Encendido | Apagado | Apagado |
| Prealarma | Apagado | 500 ms encendido y 500 ms apagado | 500 ms encendido y 500 ms apagado |
| Alarma crítica | Apagado | Encendido fijo | Continuo |
| Falla | Apagado | Doble pulso: 100 ms encendido, 100 ms apagado, 100 ms encendido y 700 ms apagado | Doble pulso |
| Arranque (modo INICIO) y configuración (modo SETUP) | Titilando | Apagado | Apagado |

### 3.2.3 Diagramas de estado

Los diagramas de estado se elaboraron con Itemis Create y se presentan en las figuras 3.9 a 3.11.

La figura 3.9 muestra el diagrama de estados jerárquico (diagrama de Harel) de `task_system`. En el nivel superior están los cuatro modos de operación. El modo NORMAL contiene la máquina de estados de la inmovilidad, y el modo SETUP la del menú de configuración, con sus tres niveles y la confirmación de guardado.

![Diagrama de estados de task_system](Imagenes/3.2_Firmware/sc_task_system.png)

*Figura 3.9: diagrama de estados de `task_system`.*

Para que el diagrama resulte legible, algunos nombres de condiciones y acciones están resumidos respecto del programa. Por ejemplo, `dirty` indica que hay cambios sin guardar y `EV_SYS_TICK` representa cada ejecución de la tarea.

La figura 3.10 muestra el antirrebote de los pulsadores, que realiza `task_sensor` con una instancia por pulsador. Un cambio se confirma cuando la lectura se mantiene durante 20 ms. Solo al apretar se envía un evento a `task_system` (`signal_down`), que es `EV_SYS_ENTER` o `EV_SYS_ESCAPE` según el pulsador. `EV_BTN_TICK` representa cada ejecución de la tarea.

![Diagrama de estados de los pulsadores](Imagenes/3.2_Firmware/sc_task_sensor_boton.png)

*Figura 3.10: diagrama de estados de los pulsadores (`task_sensor`).*

La figura 3.11 muestra el diagrama de `task_actuator`, con una instancia para cada LED y otra para el buzzer. Los estados son los cuatro patrones de señalización: apagado, fijo, parpadeo y doble pulso. `EV_ACT_TICK` representa cada ejecución de la tarea.

![Diagrama de estados de los actuadores](Imagenes/3.2_Firmware/sc_task_actuator.png)

*Figura 3.11: diagrama de estados de los actuadores (`task_actuator`).*

### 3.2.4 Adquisición, interfaz y comunicación

El ADC1 convierte los cuatro canales (`PA0`, `PA1`, `PA4` y `PB0`) con un disparo por temporizador cada 10 ms y transferencia por DMA (*Direct Memory Access*) a un buffer circular. No se utilizó el modo continuo para no mantener ocupados el ADC y el DMA. Cada 100 ms se promedian las 10 muestras de cada canal, y el joystick utiliza la muestra más reciente. La temperatura se expresa en décimas de grado y el gas en porcentaje de la escala, porque el MQ-2 no está calibrado. Las alarmas se comparan con histéresis, para que no se enciendan y se apaguen cuando la medición oscila alrededor del umbral. En la tabla 3.13 se presentan los parámetros configurables de cada perfil.

*Tabla 3.13: parámetros configurables, rangos, pasos y valores iniciales.*

| Parámetro | Valor inicial | Mínimo | Máximo | Paso |
| :-------- | :-----------: | :----: | :----: | :--: |
| Umbral máximo de temperatura | 40 °C | 30 °C | 60 °C | 1 °C |
| Umbral mínimo de temperatura | 5 °C | 0 °C | 20 °C | 1 °C |
| Histéresis de temperatura | 2 °C | 1 °C | 4 °C | 1 °C |
| Umbral máximo de gas | 45 % | 10 % | 90 % | 5 % |
| Histéresis de gas | 5 % | 5 % | 20 % | 5 % |
| Tiempo de inmovilidad | 30 s | 10 s | 120 s | 5 s |
| Tiempo de prealarma | 15 s | 5 s | 60 s | 5 s |

El MPU-6500 y el LCD comparten el bus I2C, que trabaja a 100 kHz, la velocidad que admite el PCF8574. El módulo `i2c_bus` realiza las transferencias por interrupciones, con las funciones `_IT` de la capa HAL (*Hardware Abstraction Layer*) [16], [17], y las atiende en orden de llegada desde una cola de ocho posiciones, con un tiempo de espera de 5 ms. El LCD se actualiza de a un carácter por tick, para que ninguna vuelta del ejecutivo supere 1 ms. En la figura 3.12 se muestran las pantallas principales.

```text
Pantalla normal        Pantalla de alarma     Pantalla de falla
+----------------+     +----------------+     +----------------+
|T:26.5C  G:45%  |     |T:ALTA  G:ALTA  |     |!!! FALLA !!!   |
|MOV:OK     USR:1|     |MOV:PREALARMA 12|     |TEMP GAS MPU    |
+----------------+     +----------------+     +----------------+
```

*Figura 3.12: pantallas del LCD en los modos normal, de alarma y de falla. T: temperatura. G: gas. MOV: estado de movimiento. USR: perfil activo.*

En la tabla 3.14 se resumen los criterios de detección de cada fuente de falla. Una fuente se recupera tras tres lecturas válidas seguidas. Un enlace Bluetooth caído no se considera una falla, porque las alertas locales no dependen de la conexión. La falla del LCD durante el funcionamiento no se detecta.

*Tabla 3.14: criterios de detección de fallas por fuente.*

| Fuente | Criterio de detección |
| :----- | :-------------------- |
| TEMP (LM35) | Lectura fuera del rango de 2 °C a 150 °C, o salto mayor que 5 °C entre dos ventanas, durante 3 ventanas seguidas. |
| GAS (MQ-2) | Lectura menor que el mínimo plausible, propia de un sensor desconectado, durante 3 ventanas seguidas. |
| MPU (MPU-6500) | Error o tiempo de espera del bus, o valor incorrecto del registro `WHO_AM_I` al iniciar. |

El menú del modo SETUP tiene tres niveles (usuarios, parámetros y modificación) y se diseñó guiado por datos: una tabla constante define el mínimo, el máximo y el paso de cada parámetro. Los cambios quedan en la memoria RAM y se guardan al salir del menú, previa confirmación. Los cuatro perfiles y el perfil activo se almacenan en la última página de la memoria Flash [18], con un código de redundancia cíclica (CRC32) que permite descartar un registro corrupto. Cada guardado agrega un registro sin borrar la página. La escritura se realiza de a una operación por tick. Solo si la página se llena durante una sesión de configuración se la borra en forma bloqueante, en el modo SETUP, donde no hay mediciones ni alarmas.

El sistema transmite tramas de texto por el puerto serie a 9600 bit/s, mediante interrupciones. La tarea `task_ble` sigue el módulo `ble_com` del libro [6], pero solo transmite: encola las tramas que le pide `task_system` y las envía de a una. La aplicación puede enviar la letra `b` para pedir el estado actual. En la tabla 3.15 se presentan las tramas.

*Tabla 3.15: tramas transmitidas por Bluetooth.*

| Trama | Cuándo se envía | Ejemplo |
| :---- | :-------------- | :------ |
| `$STAT` | Telemetría periódica, cada 1 s, en el modo NORMAL (`MOV` vale `OK`, `PREA` o `EMER`) | `$STAT,P1,T:26.5C,G:12,MOV:OK,ST:NORM` |
| `$ALRM` | Evento de alarma (`TYPE` vale `TEMP`, `TEMP_LOW`, `GAS` o `MOV`, la emergencia de inmovilidad) | `$ALRM,P1,TYPE:TEMP,T:42.0C,ST:CRIT` |
| `$PREA` | Prealarma de inmovilidad | `$PREA,P1,TYPE:MOV,T:15` |
| `$CANC` | Cancelación de la prealarma | `$CANC,P1,TYPE:MOV` |
| `$FALL` | Falla, cada 1 s mientras dure | `$FALL,P1,SRC:MPU` |

### 3.2.5 Estrategias de bajo consumo

La arquitectura incorpora varias estrategias para reducir la actividad del microcontrolador (RNF-07):

- La adquisición analógica utiliza DMA con disparo por temporizador, de modo que la CPU solo atiende una interrupción cada 100 ms.
- Las transferencias por I2C y por UART se realizan por interrupciones, sin esperas activas.
- Los períodos de muestreo de las señales son moderados.
- En el modo SETUP no se mide ni se transmite.

Además, se implementó el modo Sleep del microcontrolador [18]: al terminar cada vuelta del ejecutivo, la instrucción `WFI` (*Wait For Interrupt*) detiene la CPU hasta la siguiente interrupción, mientras los periféricos siguen funcionando. Los modos Stop y Standby se descartaron porque son incompatibles con la base de tiempo de 1 ms y con la vigilancia continua. El modo Sleep se activa con una macro de compilación, lo que permite medir el consumo con y sin él.

---

# Capítulo 4: Ensayos y resultados

En este capítulo se presentan los ensayos realizados y los resultados obtenidos. En las tablas, ✅ indica que se cumplió, ⚠️ que se cumplió en parte o falta verificarlo y ❌ que no se cumplió.

## 4.1 Pruebas funcionales del hardware

Cada módulo se probó sobre el prototipo en *protoboard* de la figura 3.7 y todos respondieron como se esperaba. El cumplimiento de los requisitos se detalla en la sección 4.4.

### 4.1.1 Consumo eléctrico

## 4.2 Pruebas funcionales del firmware

El firmware se probó en la placa NUCLEO con resultados satisfactorios. En la figura 4.1 se muestran algunas pantallas del LCD durante las pruebas.

<table align="center">
  <tr>
    <td align="center"><img src="Imagenes/4.2_Pruebas_firmware/lcd_inicio.jpg" alt="Inicio"><br>Inicio</td>
    <td align="center"><img src="Imagenes/4.2_Pruebas_firmware/lcd_normal.jpg" alt="Modo normal"><br>Modo normal</td>
  </tr>
  <tr>
    <td align="center"><img src="Imagenes/4.2_Pruebas_firmware/lcd_menu_usuarios.jpg" alt="Menú de usuarios"><br>Menú de usuarios</td>
    <td align="center"><img src="Imagenes/4.2_Pruebas_firmware/lcd_prealarma.jpg" alt="Prealarma de inmovilidad"><br>Prealarma de inmovilidad</td>
  </tr>
  <tr>
    <td align="center"><img src="Imagenes/4.2_Pruebas_firmware/lcd_emergencia.jpg" alt="Emergencia por inmovilidad"><br>Emergencia por inmovilidad</td>
    <td align="center"><img src="Imagenes/4.2_Pruebas_firmware/lcd_falla.jpg" alt="Modo falla"><br>Modo falla</td>
  </tr>
</table>
<p align="center"><em>Figura 4.1: pantallas del LCD durante las pruebas.</em></p>

Las tramas enviadas por Bluetooth se analizaron en Android con la aplicación *Serial Bluetooth Terminal*. En la figura 4.2 se observan las tramas periódicas de estado y una de alarma de gas.

<p align="center">
  <img src="Imagenes/4.2_Pruebas_firmware/ble_terminal.jpg" alt="Tramas recibidas en el teléfono" width="40%">
  <br>
  <em>Figura 4.2: tramas recibidas en Serial Bluetooth Terminal.</em>
</p>

### 4.2.1 Ocupación de memoria

En la figura 4.3 se muestra el resultado del *Build Analyzer*: se usan 4,15 KB de los 20 KB de RAM (20,76 %), con 15,85 KB libres, y 55,68 KB de los 127 KB de FLASH (43,84 %), con 71,32 KB libres.

<p align="center">
  <img src="Imagenes/4.2_Pruebas_firmware/build_analyzer.png" alt="Ocupación de memoria en el Build Analyzer">
  <br>
  <em>Figura 4.3: ocupación de memoria informada por el Build Analyzer.</em>
</p>

En la figura 4.4 se muestra la salida de la consola: `text` 56888 bytes, `data` 124 bytes y `bss` 4128 bytes, con un total de 61140 bytes. La compilación terminó con 0 errores y 0 advertencias.

<p align="center">
  <img src="Imagenes/4.2_Pruebas_firmware/consola_compilacion.png" alt="Salida de la consola al compilar">
  <br>
  <em>Figura 4.4: salida de la consola al compilar el firmware.</em>
</p>

### 4.2.2 Tiempos de ejecución

Los tiempos de cada tarea se midieron con el contador de ciclos del microcontrolador, a 64 MHz. En la figura 4.5 se muestran los valores durante el uso normal, recorriendo los menús y activando las alarmas. Los peores casos (WCET), en microsegundos, fueron: `task_sensor` 61, `task_system` 355, `task_display` 24, `task_actuator` 23 y `task_ble` 54.

<p align="center">
  <img src="Imagenes/4.2_Pruebas_firmware/valores_normales.png" alt="Tiempos de ejecución en uso normal" width="70%">
  <br>
  <em>Figura 4.5: tiempos de ejecución de las tareas en uso normal.</em>
</p>

En la figura 4.6 se muestra el caso extremo: al guardar por decimotercera vez se llena la página de Flash y se debe borrar. En esa vuelta `task_system` tardó 24 435 µs. Los ticks que se acumulan durante el borrado se ejecutan a continuación. Como se indicó en la sección 3.2.4, el borrado ocurre en el modo SETUP, donde no hay mediciones ni alarmas.

<p align="center">
  <img src="Imagenes/4.2_Pruebas_firmware/caso_especial.png" alt="Tiempos de ejecución al borrar la página de Flash" width="70%">
  <br>
  <em>Figura 4.6: tiempos de ejecución al borrar la página de Flash.</em>
</p>

### 4.2.3 Factor de uso de la CPU

Con un período de 1 ms para todas las tareas y los peores casos del uso normal, el factor de uso se calcula con la ecuación (4.1).

$$U = \sum_{i=1}^{5} \frac{WCET_i}{T} = \frac{61 + 355 + 24 + 23 + 54}{1000} = \frac{517}{1000} = 51{,}7\ \% \qquad (4.1)$$

El factor de uso es menor que 100 %, por lo que las tareas terminan dentro de cada período y queda un margen del 48 %.

## 4.3 Pruebas de integración

El funcionamiento conjunto se evaluó a partir de los casos de uso de la sección 2.2, como se resume en la tabla 4.1.

*Tabla 4.1: verificación de los casos de uso.*

| Caso de uso | Observaciones | Estado |
| :---------- | :------------ | :----: |
| CU-01: monitorear condiciones ambientales | Se verificaron las alarmas de temperatura y de gas. | ✅ |
| CU-02: detectar inmovilidad prolongada | Se verificó la secuencia completa. | ✅ |
| CU-03: gestionar perfiles y parámetros | Se verificó la configuración y su conservación. | ✅ |
| CU-04: recibir notificaciones | Se verificó en Android con la aplicación *Serial Bluetooth Terminal*. | ✅ |

## 4.4 Cumplimiento de requisitos

En la tabla 4.2 se indica el estado de cada requisito de la sección 2.1.

*Tabla 4.2: cumplimiento de los requisitos.*

| ID | Requisito | Estado | Observaciones |
| :-- | :------- | :----: | :------------ |
| RF-01 | Monitoreo de temperatura | ✅ | |
| RF-02 | Detección de gases | ✅ | |
| RF-03 | Detección de temperatura elevada | ✅ | |
| RF-04 | Detección de señal de gas elevada | ✅ | |
| RF-05 | Monitoreo inercial | ✅ | Se usa solo la aceleración, con un MPU-6500. |
| RF-06 | Detección de inmovilidad | ✅ | |
| RF-07 | Prealarma cancelable | ✅ | |
| RF-08 | Generación de alertas locales | ✅ | |
| RF-09 | Comunicación Bluetooth | ✅ | |
| RF-10 | Visualización local | ✅ | |
| RF-11 | Selección de perfil de usuario | ✅ | |
| RF-12 | Configuración | ✅ | |
| RF-13 | Persistencia de configuración | ✅ | |
| RF-14 | Gestión de eventos simultáneos | ✅ | |
| RF-15 | Detección de fallas | ⚠️ | La falla del LCD en funcionamiento no se detecta. |
| RNF-01 | Arquitectura *bare metal* | ✅ | |
| RNF-02 | Ejecución cíclica | ⚠️ | La vuelta dura como máximo 517 µs, salvo al borrar la página de Flash. |
| RNF-03 | Temporización | ✅ | |
| RNF-04 | No bloqueo | ⚠️ | El borrado de la página de Flash bloquea durante unos 24 ms. |
| RNF-05 | Modularidad | ✅ | |
| RNF-06 | Máquinas de estado | ✅ | |
| RNF-07 | Bajo consumo | ⚠️ | Falta medir el consumo. |
| RNF-08 | Interacción | ✅ | |
| RNF-09 | Integración de periféricos | ✅ | |
| RNF-10 | Montaje | ❌ | La placa se está terminando de montar. |

## 4.5 Comparación con otros sistemas similares

En la tabla 4.3 se compara el prototipo con los productos presentados en la sección 1.4. Los equipos comerciales miden más gases, incluido el oxígeno, mientras que el prototipo combina la temperatura, la detección de inmovilidad y la comunicación inalámbrica. Como desventajas, el prototipo no mide oxígeno, su sensor de gases no está calibrado, no tiene certificación para uso industrial y se alimenta por USB.

*Tabla 4.3: comparación del prototipo con productos comerciales.*

| Característica | Prototipo | MicroRAE | GM300 |
| :------------- | :-------- | :------- | :---- |
| Gases | Combustibles y humo, sin calibrar | Oxígeno, combustibles, monóxido de carbono y sulfuro de hidrógeno | Combustibles, monóxido de carbono, sulfuro de hidrógeno y oxígeno |
| Falta de movimiento | Sí, con prealarma cancelable | Sí | No |
| Comunicación inalámbrica | Bluetooth de bajo consumo | Sí | No |
| Señalización | Visual y sonora | Visual y sonora | Visual, sonora y vibratoria |

## 4.6 Documentación del desarrollo realizado

En la tabla 4.4 se resumen los elementos que documentan el diseño y la implementación del trabajo.

*Tabla 4.4: documentación del desarrollo.*

| Elemento | Referencia |
| :------- | :--------- |
| Justificación del trabajo | Sección 1.1 |
| Requisitos | Tablas 2.1 y 2.2 |
| Casos de uso | Tablas 2.3 a 2.6 |
| Diagrama de módulos de hardware | Figura 3.2 |
| Esquema de conexiones | Figura 3.3 |
| Lista de materiales | Tabla 3.9 |
| Diseño de la placa | Sección 3.1.5 |
| Diagrama del diseño de software | Figura 3.8 |
| Definición de los módulos de software | Tabla 3.10 |
| Diagramas de estado | Figuras 3.9 a 3.11 |
| Código fuente | [Repositorio del trabajo](https://github.com/JazminRo13/tdse-tf_2026-2doC_1A-08) |
| Cumplimiento de los requisitos | Tabla 4.2 |
| Cumplimiento de los casos de uso | Tabla 4.1 |
| Próximos pasos | Sección 5.2 |
| Conclusiones | Sección 5.1 |

---

# Capítulo 5: Conclusiones

## 5.1 Resultados obtenidos

- Se implementó un nodo *wearable* que mide temperatura, gases combustibles y humo, y detecta períodos prolongados de inmovilidad.
- Se implementaron alarmas visuales y sonoras, con prealarma de inmovilidad cancelable y modo de falla ante la desconexión de un sensor.
- Se desarrolló un menú con cuatro perfiles de usuario, cuya configuración se conserva en la memoria Flash.
- Se transmitió el estado y las alarmas por Bluetooth a un teléfono.
- El firmware se implementó sin sistema operativo, con un factor de uso de la CPU del 51,7 %.
- Se diseñó la placa del prototipo.

## 5.2 Próximos pasos

- Incorporar sensores específicos para los gases de interés en un espacio confinado, como oxígeno y monóxido de carbono, con tecnologías electroquímicas, infrarrojas no dispersivas (NDIR, *Non-Dispersive Infrared*) o catalíticas. No se contemplaron en el prototipo por su mayor costo y por las limitaciones de alcance del trabajo. El MQ-2 permite detectar determinados gases combustibles y humo, pero no alcanza para evaluar integralmente las condiciones atmosféricas de un espacio confinado. Además, su calentador requiere un consumo energético que limita la autonomía y la portabilidad del dispositivo.
- Evaluar un enlace de comunicación de mayor alcance, como LoRa. El alcance limitado de Bluetooth es una restricción para una aplicación real en espacios confinados, en especial cuando la información debe llegar a una estación de supervisión ubicada a mayor distancia.
- Alimentar el dispositivo con una batería recargable, para que sea portátil.
- Apagar la retroiluminación del LCD tras un tiempo sin uso y encenderla ante un pulsador, una alarma o una falla, para reducir el consumo.
- Evitar el bloqueo al borrar la memoria Flash, por ejemplo usando dos páginas y borrando una solo al encender el equipo.

---

# Capítulo 6: Uso de herramientas de inteligencia artificial

La definición del sistema, las decisiones de diseño, el armado del circuito y las pruebas en la placa fueron trabajo propio. Como apoyo se utilizó la herramienta de inteligencia artificial Claude Code, de Anthropic, en las siguientes tareas:

- Asistir en la programación del firmware, en particular del bus I2C, la memoria Flash y el Bluetooth.
- Depurar errores, buscar inconsistencias en el código y la documentación, consultar explicaciones sobre el funcionamiento del firmware, generar comentarios y revisar la escritura del código, como el uso de los tipos de datos (por ejemplo, `uint32_t`), según el *Embedded C Coding Standard* de Barr [19].
- Organizar la documentación y mantener su coherencia.
- Contrastar información de las referencias, como el libro guía [6], el manual de referencia del microcontrolador [18], la wiki de ST [16] y el tutorial de DigiKey [17].

En la tabla 6.1 se resumen los participantes, las herramientas utilizadas, el uso que se les dio y la verificación humana realizada.

*Tabla 6.1: uso declarado de herramientas de inteligencia artificial.*

| Participante | Herramienta | Uso | Verificación humana |
| :----------- | :---------- | :-- | :------------------ |
| Romero, Jazmin | (a completar) | (a completar) | (a completar) |
| Romero, Federico | Claude Code | Asistencia en la programación y depuración del firmware; organización y revisión de la documentación; contraste de las referencias | Pruebas en la placa, revisión y corrección del código y de los textos |
| Santellan, Marino | (a completar) | (a completar) | (a completar) |

---

# Capítulo 7: Bibliografía y referencias

[1] Honeywell, *MicroRAE: detector multigás portátil*, folleto [Online]. Available: https://prod-edam.honeywell.com/content/dam/honeywell-edam/sps/his/en-gb/products/gas-and-flame-detection/documents/MicroRAE20Brochure_DS01163_V1_04-16_ES.pdf

[2] Hardkraft, *Detector de gases GM300*, página del producto [Online]. Available: https://hardkraft.com.ar/productos/detector-fuga-gas-natural-gm246-2/

[3] STMicroelectronics, *STM32F103x8 STM32F103xB: medium-density performance line Arm-based 32-bit MCU*, hoja de datos [Online]. Available: https://www.st.com/resource/en/datasheet/stm32f103rb.pdf

[4] STMicroelectronics, *UM1724: STM32 Nucleo-64 boards (MB1136)*, manual de usuario [Online]. Available: https://www.st.com/resource/en/user_manual/um1724-stm32-nucleo64-boards-mb1136-stmicroelectronics.pdf

[5] Texas Instruments, *LM35 Precision Centigrade Temperature Sensors*, hoja de datos [Online]. Available: https://www.ti.com/lit/ds/symlink/lm35.pdf

[6] Arm Education, *A Beginner's Guide to Designing Embedded System Applications on Arm Cortex-M Microcontrollers* [Online]. Available: https://github.com/arm-education/A-Beginners-Guide-to-Designing-Embedded-System-Applications-on-Arm-Cortex-M-Microcontrollers

[7] Hanwei Electronics, *MQ-2 Semiconductor Sensor for Combustible Gas*, hoja de datos [Online]. Available: https://www.pololu.com/file/0J309/MQ2.pdf

[8] InvenSense, *MPU-6500 Product Specification*, hoja de datos [Online]. Available: https://invensense.tdk.com/wp-content/uploads/2020/06/PS-MPU-6500A-01-v1.3.pdf

[9] TDK InvenSense, *MPU-6500*, página del producto [Online]. Available: https://invensense.tdk.com/products/motion-tracking/6-axis/mpu-6500

[10] Texas Instruments, *PCF8574 Remote 8-Bit I/O Expander for I2C Bus*, hoja de datos [Online]. Available: https://www.ti.com/lit/ds/symlink/pcf8574.pdf

[11] JNHuaMao, *Bluetooth 4.0 BLE module HM-10*, hoja de datos [Online]. Available: https://www.elecrow.com/download/bluetooth40_en.pdf

[12] onsemi, *BSS138 N-Channel Logic Level Enhancement Mode Field Effect Transistor*, hoja de datos [Online]. Available: https://www.onsemi.com/pdf/datasheet/bss138-d.pdf

[13] Hanwei Electronics, *Technical Data MQ-7 Gas Sensor*, hoja de datos [Online]. Available: https://sparkfun.com/datasheets/Sensors/Biometric/MQ-7.pdf

[14] STMicroelectronics, *LSM6DS3: iNEMO inertial module: always-on 3D accelerometer and 3D gyroscope*, hoja de datos [Online]. Available: https://docs.arduino.cc/resources/datasheets/LSM6DS3-datasheet.pdf

[15] Texas Instruments, *TXS0108E 8-Bit Bidirectional, Level-Shifting, and Voltage Translator for Open-Drain and Push-Pull Applications*, hoja de datos [Online]. Available: https://ti.com/lit/gpn/TXS0108E

[16] STMicroelectronics, *Getting started with I2C*, wiki STM32 MCU [Online]. Available: https://wiki.st.com/stm32mcu/wiki/Getting_started_with_I2C

[17] DigiKey, *Getting Started with STM32: I2C Example*, tutorial [Online]. Available: https://www.digikey.com/en/maker/projects/getting-started-with-stm32-i2c-example/ba8c2bfef2024654b5dd10012425fa23

[18] STMicroelectronics, *RM0008: STM32F101xx, STM32F102xx, STM32F103xx, STM32F105xx and STM32F107xx advanced Arm-based 32-bit MCUs*, manual de referencia [Online]. Available: https://www.st.com/resource/en/reference_manual/rm0008-stm32f101xx-stm32f102xx-stm32f103xx-stm32f105xx-and-stm32f107xx-advanced-armbased-32bit-mcus-stmicroelectronics.pdf

[19] M. Barr, *Embedded C Coding Standard*, BARR-C:2018, Barr Group [Online]. Available: https://barrgroup.com/sites/default/files/barr_c_coding_standard_2018.pdf

---

# Anexos

(Solo en caso de ser necesarios.)

---
