# Cómo funciona el firmware (resumen)

Trabajo Final TA134, Curso-Grupo 1A-08. Este documento resume el código de `app/`. Las máquinas de estados de cada tarea están en `Tablas_de_Estados.md`.

## 1. Idea general

Es un programa **sin sistema operativo y sin esperas bloqueantes**, con el patrón *Escrutar, Procesar, Actuar* de la cátedra. Un ejecutivo cíclico llama una vez por milisegundo a la función `update` de cada tarea, y cada tarea hace un trabajo muy corto y vuelve.

```
main() ─► app_init()   inicializa las tareas, en este orden:
          │               task_sensor, task_system, task_display, task_actuator, task_ble
          └► while(1) app_update()   corre las tareas una vez por tick de 1 ms
```

- El **tick de 1 ms** lo da el SysTick. Su manejador llama a `HAL_SYSTICK_IRQHandler()`, que invoca `HAL_SYSTICK_Callback()` (en `app_it.c`) y suma 1 a `g_app_tick_cnt`.
- `app_update()` consume ese contador: por cada tick ejecuta `task_x_update()` de las cinco tareas y mide con el contador de ciclos (`dwt.h`) cuánto tardó cada una: `NOE`, `LET`, `BCET` y `WCET`, en `task_dta_list[]`.
- Con `APP_SLEEP_ENABLE` en 1 (`board.h`), al terminar la vuelta la CPU duerme con `__WFI()` hasta la próxima interrupción. Hoy está en 0.

## 2. Las tareas

| Tarea | Qué hace |
| :--- | :--- |
| `task_sensor` | Atiende el bus I2C (`i2c_bus_update`), lee los botones Cancelar, Enter y SW del joystick con antirrebote por software, cada 10 ms atiende los ejes X e Y del joystick (con el promedio de la última ventana del ADC) y lee el MPU-6500 cada 50 ms. Los pulsadores y el joystick los convierte en **eventos** para `task_system`; las lecturas del ADC y del MPU-6500 las guarda en `sensor_data_t` y las avisa con un solo evento, `EV_SYS_SENSORS`. No las interpreta. |
| `task_system` | Es la máquina de estados principal. Mantiene el modo (`INICIO`, `NORMAL`, `SETUP` o `FALLA`), procesa las lecturas de los sensores, atiende un evento por tick, maneja el menú y los perfiles, y arma el texto de las dos líneas del LCD cada `SCREEN_REFRESH_MS` (100 ms), haya cambiado algo o no. |
| `task_display` | Dibuja en el LCD. Recibe texto con `put_event_task_display(fila, col, texto)` y lo guarda en un buffer de 2×16 caracteres. Lo manda al LCD de a un carácter por tick con una máquina de dos estados (`ST_DSP_IDLE` y `ST_DSP_UPDATE`), siguiendo la referencia de la cátedra. `task_system` le envía el texto cada 100 ms, y cada envío manda la pantalla completa. No mira si cada escritura entró en la cola del bus: si se perdiera un carácter, el envío siguiente lo corrige. |
| `task_actuator` | Maneja el LED verde (`PB4`), el LED rojo (`PB5`) y el buzzer (`PA6`) con cuatro patrones: apagado, fijo, parpadeo (500 ms encendido y 500 apagado) y doble pulso (100/100/100/700 ms). `task_system` pide el patrón con `put_event_task_actuator()` y no lo reinicia si ya lo tiene. El buzzer es pasivo: suena con el PWM de `TIM3_CH1` a 2,5 kHz (`HAL_TIM_PWM_Start` y `Stop`). |
| `task_ble` | Envía tramas ASCII al HM-10 por la `USART1` (9600 bps), una por vez y con una pausa de 10 ms, por interrupciones. No decide qué mandar ni consulta los sensores: `task_system` le pide cada trama con `put_event_task_ble()` y le pasa en el pedido los datos que lleva (`task_ble_data_t`: perfil, temperatura, gas, inmovilidad y alarma). Cada trama se arma con `snprintf` y espera en una cola de 6. Lo único que recibe es la letra `b`, que le avisa a `task_system` con `EV_SYS_BLE_STATUS`. |

**Cómo está escrita cada tarea** (estilo de la cátedra). Cada tarea tiene su `task_x_attribute.h` con los estados (`ST_`), los eventos (`EV_`) y las estructuras de datos, con el prefijo de la tarea en el tipo (`task_sensor_st_t`, `task_display_ev_t`, etc.). En cada tick `task_x_update()` primero **calcula el evento** (por ejemplo, el nivel del pin de un pulsador o la bandera que levantó una interrupción) y después un `switch` por estado compara contra él para decidir la transición. Los punteros a la configuración y a los datos de la máquina se llaman `p_task_x_cfg` y `p_task_x_dta`. Cuando la condición de una transición es el resultado de una acción (por ejemplo, que la cola del bus acepte un comando), se escribe como guarda y no como evento. Los comentarios de adentro de las funciones son `//` de una línea que dicen qué hace cada paso. Las tablas de transiciones de cada máquina están en `Tablas_de_Estados.md`.

**Comunicación entre tareas:** colas circulares de eventos (`task_system_interface.c`, 16 lugares). Una tarea hace `put_event_task_system(evento)` o, con las lecturas de los sensores, `put_data_task_system(&sensor_data)`, y `task_system` los saca con `get_event_task_system()` y `get_data_task_system()`. Ninguna tarea llama directo a otra.

### Cómo viajan los datos entre las tareas

Siguen el esquema Escrutar, Procesar y Actuar:

```
 botones, joystick ─► task_sensor ─────── eventos ENTER, ESCAPE, NEXT, PREV, UP, DOWN ──┐
                          │                                                              ▼
 LM35, MQ-2, MPU-6500 ──► │ llena sensor_data_t ── EV_SYS_SENSORS + puntero ──────► task_system ──► task_display (texto)
                          (escruta, no interpreta)                                  (procesa)     ├─► task_actuator (patrón)
                                                                                                  └─► task_ble (tramas)

 teléfono ─► task_ble ── letra 'b' → EV_SYS_BLE_STATUS ──► task_system
```

1. **Escrutar (`task_sensor`).** Lee los pulsadores, el joystick, el ADC y el MPU-6500. Los pulsadores y el joystick son pulsaciones: cada una es un evento propio (`EV_SYS_ENTER`, `EV_SYS_NEXT`, etc.). Las lecturas de los sensores se guardan en una sola estructura, `sensor_data_t` (`sensor_data.h`), con los valores del ADC (`temp_raw` y `gas_raw`), la última muestra del MPU-6500 y unos contadores. Para avisar, manda **un solo evento**, `EV_SYS_SENSORS`, que lleva el puntero a la estructura. No interpreta las lecturas ni sabe en qué modo está el sistema.
2. **Procesar (`task_system`).** Al recibir `EV_SYS_SENSORS`, compara los contadores de la estructura con los que ya procesó y, según el modo, pasa los valores a `temp_sensor`, `gas_sensor` y `motion_sensor`, que hacen la conversión, los umbrales con histéresis, el filtro de saltos y la detección de falla. En `NORMAL` y `FALLA` mide; en `SETUP` e `INICIO` solo cuenta el precalentamiento del MQ-2. Con ese estado decide las alarmas, el modo `FALLA`, la inmovilidad y la pantalla. Las lecturas se procesan siempre, aunque haya un cartel en pantalla o se esté guardando en la Flash: los contadores evitan perder una ventana.
3. **Actuar.** `task_system` le pide a `task_actuator` el patrón de cada LED y del buzzer con `put_event_task_actuator()`, y le manda el texto a `task_display`. Las tramas del Bluetooth las decide `task_system` (telemetría cada 1 s en `NORMAL`, una por cada alarma que aparece, un `$FALL` por fuente averiada en `FALLA`, la prealarma y la emergencia) y se las pide a `task_ble` con `put_event_task_ble()`, que solo las transmite.

| Qué viaja | Cómo |
| :--- | :--- |
| «Se presionó un botón» o «se movió el joystick» | Evento en la cola de `task_system` |
| Lecturas del ADC y del MPU-6500 | `sensor_data_t` con un único evento `EV_SYS_SENSORS` y el puntero |
| Órdenes a los LED y al buzzer | Evento a `task_actuator` |
| Texto del LCD | `put_event_task_display()` a `task_display` |
| Tramas del Bluetooth | `put_event_task_ble()` desde `task_system`; la letra `b` vuelve a `task_system` con `EV_SYS_BLE_STATUS` |
| Estado de los sensores para las alarmas, las pantallas y las tramas | Lo consulta `task_system` en los módulos que él mismo actualiza |

**Dos significados de «sensor».** `task_sensor` es la tarea que habla con el hardware y solo escruta. `temp_sensor`, `gas_sensor` y `motion_sensor` no son tareas ni tocan el hardware: son bibliotecas de cálculo que usa únicamente `task_system`. Les pasa el valor crudo que recibió, consulta el resultado (temperatura, alarma, falla) y se lo entrega a las demás tareas dentro de los eventos.

La cola de `task_system` guarda pares (evento, puntero). `put_data_task_system()` manda `EV_SYS_SENSORS` con el puntero, y `get_data_task_system()` lo devuelve después de sacar el evento.

## 3. Módulos de apoyo

| Módulo | Función |
| :--- | :--- |
| `i2c_bus` | Cola de 8 transacciones que se atienden en el orden en que se encolan. Usa `HAL_I2C_..._IT` (interrupciones), un solo envío a la vez, tiempo de espera de 5 ms y reinicio del periférico ante error. Es una máquina de tres estados (`ST_I2C_IDLE`, `ST_I2C_START` y `ST_I2C_BUSY`) cuyos eventos salen de las banderas de los callbacks de la HAL. Si hay error, avisa a `task_sensor`, que cuenta el error del MPU en `sensor_data_t`. |
| `display` | Maneja el LCD por el expansor PCF8574 (dirección `0x27`). La inicialización es la **única parte bloqueante** (unos 60 ms al arrancar). Después cada carácter o cursor es una transacción de 4 bytes encolada en `i2c_bus`. |
| `adc_dma` | El ADC1 mide 4 canales (temperatura `PA0`, gas `PA1`, joystick X `PA4` y Y `PB0`) cada 10 ms, disparado por el TIM2 (canal 2 en PWM1 sin salida) y guardado por DMA en un buffer circular de 10 exploraciones. Cada 100 ms entrega el promedio de cada canal. El joystick usa el mismo promedio, así que responde con hasta 100 ms de retraso. |
| `temp_sensor`, `gas_sensor`, `motion_sensor` | Tipos abstractos de datos con la lógica de conversión y los umbrales, sin tocar el hardware. **`temp_sensor` ya lee el LM35** (10 mV/°C, rango de 2 a 150 °C, falla tras 3 ventanas inválidas seguidas e histéresis de los umbrales); `gas_sensor` también lee el ADC (porcentaje `raw × 100 / 4095`, precalentamiento de 30 s sin alarma, umbral con histéresis y falla por debajo del mínimo plausible); `motion_sensor` decide movimiento, quietud o falla con las muestras del MPU-6500 (umbral sobre la variación de la aceleración, y detección de falla por error del bus). Los datos de cada uno (lectura, estado, contadores de ventanas y umbrales del perfil) están agrupados en una estructura: `temp_sensor_dta_t`, `gas_sensor_dta_t` y `motion_sensor_dta_t`. |
| `profile` | Cuatro perfiles de usuario con siete parámetros cada uno: temperatura máxima, mínima e histéresis, gas máximo e histéresis, tiempo de inmovilidad y tiempo de prealarma. Cada parámetro tiene rango y paso, y se valida (por ejemplo, máximo menos mínimo debe superar el doble de la histéresis). |
| `task_system_nvm` | Guarda los perfiles en la última página de la Flash (`0x0801FC00`) con una palabra mágica y un CRC32. Es append-only: cada guardado agrega un registro de 76 bytes en el primer hueco libre (13 por página), un half-word por tick, con una máquina de estados `ST_NVM_SEARCH → ST_NVM_UNLOCK → ST_NVM_PROGRAM → ST_NVM_LOCK → ST_NVM_VERIFY`, sin borrar. Al arrancar toma el último registro válido; si hay algo más grabado, borra la página una vez y deja ese registro en el hueco 0. Si no hay registro válido, usa los valores iniciales. |
| `logger` | Mensajes por consola con semihosting (`LOGGER_INFO`), solo con el depurador conectado. |

## 4. Modos y menú

**`NORMAL`** muestra, por ejemplo, `T:26.5C  G:12%` y `MOV:OK     USR:1` (temperatura del LM35, gas del MQ-2, movimiento y perfil activo). Mientras no hay una lectura válida aparece `T:--.-C` o `G:--%`. Solo `NORMAL` mide: en `SETUP` la temperatura no se actualiza. El único evento atendido hoy es **Enter**, que abre directamente la grilla de usuarios de `SETUP` si no hay una alarma activa.

**`SETUP`** es el menú de tres niveles, con `menu_data` y valores temporales:

| Estado | Pantalla | Controles |
| :--- | :--- | :--- |
| `ST_MENU1` | Grilla 2×2: `>User1* User2` y `User3 User4` (`>` cursor, `*` perfil activo) | Eje X: cambia de columna. Eje Y: cambia de fila. Enter: abre el usuario. Cancelar: sin cambios sale a `NORMAL`; con cambios en algún usuario pasa a `ST_SAVE_ASK`. |
| `ST_MENU2` | `Usuario 2` y `n/8` con la opción (`1/8 Temp. max` … `7/8 Prealarma`, `8/8 Activar`) | Eje Y: recorre las ocho opciones. Enter: edita el parámetro, o en `8/8 Activar` deja el perfil activo (solo en RAM). Cancelar: vuelve a la grilla sin preguntar; los cambios quedan en RAM. |
| `ST_MENU3` | Valor y rango `[mín-máx]` | Eje X: cambia el valor según el paso; al pasar el tope da la vuelta (máximo → mínimo y al revés). Enter: si el valor no cambió, vuelve a la lista sin avisar; si cambió, lo valida y lo aplica en RAM, sin guardar, y avisa `Valor cambiado` (si es inválido, muestra `Rango invalido` y sigue editando). Cancelar: descarta. |
| `ST_SAVE_ASK` | `Guardar cambios?` y `Ent:Si  Esc:No` | Se muestra al salir del Setup con cambios. Enter: pide el guardado; al terminar muestra el cartel `Config. guardada` o `Error de Flash` y sale a `NORMAL` (cartel `MODO NORMAL`). Cancelar: descarta los cambios de todos los usuarios (vuelve a cargar el último registro guardado), muestra el cartel `Descartado` y sale a `NORMAL`. |

Al entrar a `SETUP` o volver a `NORMAL` la pantalla muestra 1 s `MODO SETUP` o `MODO NORMAL`, y en ese lapso se ignoran los botones.

Los avisos (`Valor cambiado`, `Perfil activado`, `Rango invalido`) reemplazan la línea 2 durante un segundo. Los carteles `Config. guardada`, `Error de Flash` y `Descartado` se muestran centrados durante un segundo, como el nombre del modo, y descartan los eventos mientras tanto. Al salir del Setup se ven dos carteles: el resultado y `MODO NORMAL`.

Los cambios de modo los decide `task_system_mode_statechart()`, que calcula en cada tick un evento a partir de los sensores (`EV_MODE_WARMUP_DONE`, `EV_MODE_FAULT` o `EV_MODE_RECOVER`) y lo compara en un `switch` por modo. El paso entre `NORMAL` y `SETUP` lo hacen los botones.

**`INICIO`** es el modo de arranque: dura el precalentamiento del MQ-2 (30 s), muestra `Iniciando...` y `Espere N seg.` con la cuenta regresiva, no mide, no atiende botones y hace titilar el LED verde. Al terminar pasa a `NORMAL` con el cartel `MODO NORMAL`, que se muestra siempre que se entra a `NORMAL`.

**Alarmas**: con temperatura alta o baja o gas alto, el LED rojo y el buzzer quedan fijos, el verde se apaga y la pantalla muestra solo las alarmas activas (`T:ALTA` o `T:BAJA` desde la columna 0 y `G:ALTA` desde la 8, la línea 2 reservada para el movimiento). Enter no abre el `SETUP`. Al terminar todas vuelve la pantalla normal.

**Inmovilidad**: en `NORMAL`, si `motion_sensor` informa quietud (la suma de la variación de los tres ejes del acelerómetro no supera 0,1 g durante 0,5 s), `task_system` cuenta el tiempo de inmovilidad del perfil (30 s por defecto), luego la prealarma (15 s, `MOV:PREALARMA` con la cuenta regresiva, rojo y buzzer titilando, trama `$PREA`) y luego la emergencia (`MOV:EMERGENCIA`, rojo y buzzer fijos, trama `$ALRM`). Un movimiento no cancela la prealarma; solo el botón Cancelar, que envía `$CANC` y reinicia el conteo. La emergencia tampoco termina con movimiento: solo con Cancelar. Durante la prealarma la línea 2 muestra la cuenta regresiva: `MOV:PREALARMA 15`, `14`... hasta `1`. Con una alarma de gas o temperatura el rojo y el buzzer siguen a esa alarma y la prealarma se ve solo en la pantalla y en la trama. **Sin el MPU-6500 conectado el sistema pasa a `FALLA`** (fuente `MPU`) al terminar el arranque; el firmware acepta solo el `WHO_AM_I` `0x70` y no hay opción para probar el resto sin el módulo. La inmovilidad es una máquina de cuatro estados (`ST_MOV_MOVING`, `ST_MOV_STILL`, `ST_MOV_PREALARM` y `ST_MOV_EMERGENCY`) con eventos que salen del estado de `motion_sensor` (`EV_MOV_MOVING`, `EV_MOV_STILL` y `EV_MOV_FAULT`).

**`FALLA`**: `task_system` entra cuando el LM35, el MQ-2 o el MPU-6500 están en falla y sale solo cuando se recuperan todos. La pantalla muestra `!!! FALLA !!!` y `TEMP`, `GAS` o `MPU` en posiciones fijas; el rojo y el buzzer hacen el doble pulso y el verde se apaga. En `FALLA` se sigue midiendo para detectar la recuperación, y no se abre el `SETUP`. Si un sensor falla durante `INICIO`, el sistema pasa a `NORMAL` al terminar el arranque y en el tick siguiente a `FALLA`. El LM35 descarta como inválida la ventana que salta más de 5 °C, de modo que al desconectarlo pasa directo a falla. La falla del LCD durante el funcionamiento no se detecta.

## 5. Qué hay y qué falta

| Hecho (probado en la placa) | Pendiente |
| :--- | :--- |
| Ejecutivo y medición de tiempos | Calibrar el LM35 |
| Menú con grilla de usuarios, nombre del modo, perfiles y Flash con CRC32 | Ajustar los umbrales de movimiento con el MPU-6500 |
| LCD por I2C, pantalla NORMAL, pantalla de arranque y de alarmas | Probar las combinaciones de alarmas en la placa (RF-14) |
| Botones y joystick | Falla y recuperación del LCD (no implementada) |
| ADC con DMA, LM35 con filtro de saltos, MQ-2 real con su divisor y `task_ble` con el HM-10 | Medir la suma de los `WCET` en los tres modos (RNF-02) |
| `task_actuator`: LED y buzzer con PWM | Ajustar los tiempos de los patrones |
| Modos `INICIO`, `NORMAL`, `SETUP` y `FALLA`; Setup bloqueado con alarma; pantalla de arranque, de alarmas y filtro de saltos (probados en la placa el 24/11/2026); inmovilidad con el MPU-6500 y tramas con el HM-10 (probadas en la placa el 26/11/2026) | Probar en la placa el estilo nuevo de las máquinas de estados (eventos calculados primero), el bus I2C en orden de llegada y la pantalla armada cada 100 ms |
| Estructura única de lecturas y Bluetooth por eventos | Probarlos en la placa y medir de nuevo los `WCET` |

## 6. Pruebas

- **En la placa:** depuración con OpenOCD y semihosting. Pruebas de la sección 6 del `firmware/README.md`. Aprobados el 19/11/2026: pulsadores, joystick, menú, nombre del modo y guardado en Flash.
- **Tiempos:** el guardado en Flash graba un half-word por tick (unos 50 a 70 µs cada uno) y debe mantener el `WCET` de `task_system` por debajo de 1 ms (a medir). El borrado de la página (22,6 ms, también con `HAL_FLASHEx_Erase_IT()`) solo ocurre al arrancar si hay que compactar, o con la página llena durante el `SETUP` (más de 12 guardados tras un arranque): esa es la única excepción de RNF-02. Falta medir el reposo y la navegación.
- **Pulsadores:** los tres llevan el circuito de B1 y son activos en bajo.
