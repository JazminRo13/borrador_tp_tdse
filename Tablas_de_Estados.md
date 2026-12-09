# Tablas de Estados del Firmware - Trabajo Final 2026-2doC 01A-08
### Archivo: `Tablas_de_Estados.md`

Este documento describe, para cada tarea, sus estados, sus eventos y la tabla de transiciones, con el mismo formato que el TP1 (`Current State | Event (Trigger) | [Guard] | Next State | Actions / Effects`). La arquitectura general (Escrutar, Procesar y Actuar) y el flujo de los datos están en `Funcionamiento_Firmware.md`; los valores de los tiempos y los umbrales están en `app/inc/board.h`.

**Convenciones**

- Todas las tareas se ejecutan una vez por tick de 1 ms (`task_x_update()`, llamada por `app_update()`), sin esperas. El evento `Tick` de las tablas es esa llamada periódica.
- `tick` es un contador decreciente en ms; `tick--` se hace en cada llamada.
- Las acciones que empiezan con `EV_SYS_`, `EV_ACT_` o `EV_BLE_` son eventos que una tarea le manda a otra por una cola.
- Una tarea puede tener más de una máquina de estados. Cada una tiene su sección.
- **Cómo está escrito cada código** (estilo de la cátedra): los estados (`ST_`), los eventos (`EV_`) y las estructuras de datos están en el `task_x_attribute.h` de la tarea (en los módulos de apoyo, en su `.h`), con el prefijo del módulo en el tipo (`task_sensor_st_t`, `i2c_bus_ev_t`, etc.). En cada tick se **calcula primero el evento** y después un `switch` por estado compara contra él. Los punteros a la configuración y a los datos se llaman `p_task_x_cfg` y `p_task_x_dta`.
- Cuando la condición de una transición es el resultado de una acción (por ejemplo, que la cola del bus acepte un comando), no es un evento que llegue de afuera: se escribe como guarda.

| Etapa | Tarea | Máquinas de estados |
| :--- | :--- | :--- |
| Escrutar | `task_sensor` | Antirrebote de cada pulsador, zonas del joystick y lectura del MPU-6500 |
| Procesar | `task_system` | Modos, menú de Setup, inmovilidad y pedido de las tramas del Bluetooth |
| Actuar | `task_display` | Envío de la imagen al LCD |
| Actuar | `task_actuator` | Patrón de cada salida (LED verde, LED rojo y buzzer) |
| Actuar | `task_ble` | Envío de una trama por vez al HM-10 |
| Apoyo | `i2c_bus` | Una transferencia por vez en el bus I2C |
| Apoyo | `task_system_nvm` | Guardado de los perfiles en la Flash |

---

## 1. `task_sensor` (Escrutar)

Lee los pulsadores, el joystick, el ADC con DMA y el MPU-6500 por I2C. No decide nada: filtra, y les avisa a `task_system` con eventos o con la estructura `sensor_data_t` (evento `EV_SYS_SENSORS` con un puntero).

### 1.1. Antirrebote de un pulsador

Hay una máquina por cada pulsador (`ID_BTN_ENTER`, `ID_BTN_ESC` y `ID_BTN_JOY_SW`), con el mismo código. En cada tick se lee el pin y se calcula el evento: `EV_BTN_DOWN` si el pin está en el nivel de pulsado y `EV_BTN_UP` si no. El tiempo de antirrebote es `BTN_DEBOUNCE_MS` (20 ms).

* **Estados (`ST_BTN_NAME`):**
  - `ST_BTN_UP`: pulsador suelto y estable.
  - `ST_BTN_FALLING`: se detectó un pulsado y se espera que dure `BTN_DEBOUNCE_MS`.
  - `ST_BTN_DOWN`: pulsado confirmado.
  - `ST_BTN_RISING`: se detectó que se soltó y se espera que dure `BTN_DEBOUNCE_MS`.
* **Eventos que manda:** `EV_SYS_ENTER` (pulsador Enter y SW del joystick) y `EV_SYS_ESCAPE` (pulsador Cancelar), solo al confirmar el pulsado. El soltado no genera evento.

Secuencia principal: `ST_BTN_UP` → `ST_BTN_FALLING` → `ST_BTN_DOWN` → `ST_BTN_RISING` → `ST_BTN_UP`

| Current State | Event (Trigger) | [Guard] (Condición) | Next State | Actions / Effects |
| :--- | :--- | :--- | :--- | :--- |
| **ST_BTN_UP** | `EV_BTN_DOWN` | — | **ST_BTN_FALLING** | `tick = BTN_DEBOUNCE_MS` |
| **ST_BTN_FALLING** | `EV_BTN_UP` | — | **ST_BTN_UP** | *(Descartar rebote)* |
| **ST_BTN_FALLING** | `EV_BTN_DOWN` | `[tick > 0]` | **ST_BTN_FALLING** | `tick--` |
| **ST_BTN_FALLING** | `EV_BTN_DOWN` | `[tick == 0]` | **ST_BTN_DOWN** | `EV_SYS_ENTER` o `EV_SYS_ESCAPE` |
| **ST_BTN_DOWN** | `EV_BTN_UP` | — | **ST_BTN_RISING** | `tick = BTN_DEBOUNCE_MS` |
| **ST_BTN_RISING** | `EV_BTN_DOWN` | — | **ST_BTN_DOWN** | *(Descartar rebote)* |
| **ST_BTN_RISING** | `EV_BTN_UP` | `[tick > 0]` | **ST_BTN_RISING** | `tick--` |
| **ST_BTN_RISING** | `EV_BTN_UP` | `[tick == 0]` | **ST_BTN_UP** | — |

### 1.2. Joystick

Cada eje (X e Y) tiene su propia máquina y se atiende cada `JOY_SAMPLE_MS` (10 ms) con el promedio de la última ventana del ADC, que se renueva cada 100 ms. En cada lectura se calcula el evento y después se atiende según el estado. El joystick genera **un solo evento** de `task_system` por cada movimiento: si se lo deja inclinado no se repite, y hay que volver al centro para el próximo.

* **Estados (`ST_JOY_NAME`):**
  - `ST_JOY_CENTER`: en la zona muerta, listo para el próximo movimiento.
  - `ST_JOY_POS`: inclinado hacia el lado positivo.
  - `ST_JOY_NEG`: inclinado hacia el lado negativo.
* **Eventos de la lectura (`EV_JOY_NAME`):**
  - `EV_JOY_CENTER`: `JOY_LOW_RAW (1500) <= raw <= JOY_HIGH_RAW (2600)`.
  - `EV_JOY_POS`: `raw > JOY_HIGH_RAW`.
  - `EV_JOY_NEG`: `raw < JOY_LOW_RAW`.
* **Eventos que manda:** eje X: `EV_SYS_NEXT` (positivo) y `EV_SYS_PREV` (negativo). Eje Y: `EV_SYS_UP` (positivo) y `EV_SYS_DOWN` (negativo). En la tabla, `ev_pos` y `ev_neg` son los del eje que se está atendiendo.

| Current State | Event (Trigger) | [Guard] (Condición) | Next State | Actions / Effects |
| :--- | :--- | :--- | :--- | :--- |
| **ST_JOY_CENTER** | `EV_JOY_POS` | — | **ST_JOY_POS** | `ev_pos` |
| **ST_JOY_CENTER** | `EV_JOY_NEG` | — | **ST_JOY_NEG** | `ev_neg` |
| **ST_JOY_POS** | `EV_JOY_CENTER` | — | **ST_JOY_CENTER** | *(Queda listo para el próximo movimiento)* |
| **ST_JOY_POS** | `EV_JOY_NEG` | — | **ST_JOY_NEG** | `ev_neg` |
| **ST_JOY_POS** | `EV_JOY_POS` | — | **ST_JOY_POS** | *(Sin repetición)* |
| **ST_JOY_NEG** | `EV_JOY_CENTER` | — | **ST_JOY_CENTER** | *(Queda listo para el próximo movimiento)* |
| **ST_JOY_NEG** | `EV_JOY_POS` | — | **ST_JOY_POS** | `ev_pos` |
| **ST_JOY_NEG** | `EV_JOY_NEG` | — | **ST_JOY_NEG** | *(Sin repetición)* |

### 1.3. Lectura del MPU-6500

Pregunta el `WHO_AM_I`, despierta el chip y lee la aceleración (6 bytes) cada `MPU_PERIOD_MS` (50 ms) por el bus `i2c_bus`, sin esperas. Cada muestra se guarda en `sensor_data_t` (`mpu`, `mpu_count`) y se avisa a `task_system` con `EV_SYS_SENSORS`.

* **Estados (`ST_MPU_NAME`):**
  - `ST_MPU_INIT`: pide el `WHO_AM_I`.
  - `ST_MPU_WHOAMI`: espera la respuesta; si el chip es el esperado (`MPU_WHO_AM_I = 0x70`), lo despierta escribiendo `PWR_MGMT_1`.
  - `ST_MPU_RUN`: cuenta `MPU_PERIOD_MS` y pide una lectura de 6 bytes.
  - `ST_MPU_READ`: espera que termine la lectura.
  - `ST_MPU_RETRY`: hubo un error; espera `MPU_RETRY_MS` (1000 ms) para volver a probar.
* **Eventos de la lectura (`EV_MPU_NAME`):** en cada tick se calcula el evento según `mpu_done`, que pone `i2c_bus_update()` al terminar la operación que se pidió al bus: `EV_MPU_DONE` si ya terminó y `EV_MPU_WAIT` si no.
* **Variable:** `mpu_tick` (ms desde la última lectura, o que faltan para reintentar).
* **Falla (`task_sensor_i2c_error` con la dirección del MPU):** suma `mpu_error_count`, publica `sensor_data_t`, pasa a `ST_MPU_RETRY` y carga `mpu_tick = MPU_RETRY_MS`.

| Current State | Event (Trigger) | [Guard] (Condición) | Next State | Actions / Effects |
| :--- | :--- | :--- | :--- | :--- |
| **ST_MPU_INIT** | `Tick` | `[la lectura del WHO_AM_I entra en la cola del bus]` | **ST_MPU_WHOAMI** | — |
| **ST_MPU_INIT** | `Tick` | `[cola del bus llena]` | **ST_MPU_INIT** | *(Reintenta en el próximo tick)* |
| **ST_MPU_WHOAMI** | `EV_MPU_WAIT` | — | **ST_MPU_WHOAMI** | — |
| **ST_MPU_WHOAMI** | `EV_MPU_DONE` | `[WHO_AM_I != 0x70]` | **ST_MPU_RETRY** | `i2c_error(MPU)` |
| **ST_MPU_WHOAMI** | `EV_MPU_DONE` | `[WHO_AM_I == 0x70 && la escritura que lo despierta entra en la cola]` | **ST_MPU_RUN** | `mpu_tick = 0` |
| **ST_MPU_WHOAMI** | `EV_MPU_DONE` | `[WHO_AM_I == 0x70 && cola llena]` | **ST_MPU_RETRY** | `i2c_error(MPU)` |
| **ST_MPU_RUN** | `Tick` | `[mpu_tick + 1 < MPU_PERIOD_MS]` | **ST_MPU_RUN** | `mpu_tick++` |
| **ST_MPU_RUN** | `Tick` | `[mpu_tick >= MPU_PERIOD_MS && la lectura entra en la cola]` | **ST_MPU_READ** | `mpu_tick = 0` |
| **ST_MPU_READ** | `EV_MPU_WAIT` | — | **ST_MPU_READ** | — |
| **ST_MPU_READ** | `EV_MPU_DONE` | — | **ST_MPU_RUN** | Copia las 3 muestras (ax, ay, az) a `sensor_data_t`; `mpu_count++`; `EV_SYS_SENSORS` |
| **ST_MPU_RETRY** | `Tick` | `[mpu_tick > 0]` | **ST_MPU_RETRY** | `mpu_tick--` |
| **ST_MPU_RETRY** | `Tick` | `[mpu_tick == 0]` | **ST_MPU_INIT** | — |
| **Cualquiera** | `Error del bus I2C en el MPU` | — | **ST_MPU_RETRY** | `i2c_error(MPU)` |

El error del bus en el LCD (dirección `LCD_I2C_ADDR`) no cambia esta máquina.

### 1.4. Lectura del ADC

No tiene estados. Cada 100 ms el ADC completa una ventana de 10 muestras por canal; entonces `task_sensor` guarda los promedios del LM35 y del MQ-2 en `sensor_data_t`, hace `adc_count++` y manda `EV_SYS_SENSORS`.

---

## 2. `task_system` (Procesar)

Es la tarea central. Atiende **un evento por tick** de su cola, procesa las lecturas, decide el modo, las alarmas, las salidas y las tramas del Bluetooth. Tiene cuatro máquinas.

**Eventos de entrada (`EV_SYS_NAME`):**

| Evento | Origen | Uso |
| :--- | :--- | :--- |
| `EV_SYS_ENTER` | Pulsador Enter y SW del joystick | Abrir el Setup, entrar y confirmar |
| `EV_SYS_ESCAPE` | Pulsador Cancelar | Cancelar la prealarma, volver atrás y salir |
| `EV_SYS_NEXT`, `EV_SYS_PREV` | Eje X del joystick | Columna de la grilla y valor a editar |
| `EV_SYS_UP`, `EV_SYS_DOWN` | Eje Y del joystick | Fila de la grilla y opción de la lista |
| `EV_SYS_SENSORS` | `task_sensor` | Hay lecturas nuevas (viaja con el puntero a `sensor_data_t`) |
| `EV_SYS_BLE_STATUS` | `task_ble` | El teléfono pidió el estado con la letra `b` |

Los botones y el joystick (`ENTER`, `ESCAPE`, `NEXT`, `PREV`, `UP` y `DOWN`) se **ignoran** mientras se ve un cartel del modo (`banner_tick > 0`) o se está guardando en la Flash (`save_wait`). En `INICIO` y `FALLA` no hacen nada.

### 2.1. Modos del sistema

`g_task_system_mode` es la máquina principal. Cada modo tiene su propia entrada en `task_system_dta_list[]`.

* **Estados (modos):**
  - `INICIO`: arranque. El MQ-2 se calienta `GAS_WARMUP_MS` (30 s), no se mide y los botones no hacen nada. Pantalla `Iniciando...` con la cuenta regresiva.
  - `NORMAL`: mide los sensores, atiende las alarmas y la inmovilidad. Enter abre el Setup.
  - `SETUP`: menú de perfiles. No se mide, pero el MQ-2 sigue calentándose.
  - `FALLA`: algún sensor (LM35, MQ-2 o MPU) está en falla. La pantalla muestra `!!! FALLA !!!` y las fuentes averiadas.
* **Eventos de los sensores (`EV_MODE_NAME`, tipo `task_system_mode_ev_t`):** en cada tick se calculan para el modo vigente. En `INICIO`: `EV_MODE_WARMUP_DONE` cuando el MQ-2 deja de estar en `GAS_WARMUP`. En los demás modos: `EV_MODE_FAULT` si el LM35, el MQ-2 o el MPU están en falla y `EV_MODE_RECOVER` si ninguno lo está.
* **Cartel del modo:** al entrar a `NORMAL` o `SETUP` se muestra el nombre del modo `BANNER_TIME_MS` (1 s).

Secuencia principal: `INICIO` → `NORMAL` ⇄ `SETUP`, y `NORMAL` ⇄ `FALLA`

| Current State | Event (Trigger) | [Guard] (Condición) | Next State | Actions / Effects |
| :--- | :--- | :--- | :--- | :--- |
| **INICIO** | `EV_MODE_WARMUP_DONE` | — | **NORMAL** | Cartel `MODO NORMAL` |
| **NORMAL** | `EV_SYS_ENTER` | `[!alarma_activa]` | **SETUP** | Estado del menú = `ST_MENU1`; cartel `MODO SETUP` |
| **NORMAL** | `EV_SYS_ENTER` | `[alarma_activa]` | **NORMAL** | *(El Setup no se abre con una alarma)* |
| **NORMAL** | `EV_SYS_ESCAPE` | `[mov en PREALARM o EMERGENCY]` | **NORMAL** | `EV_BLE_CANC`; `mov = STILL` (ver 2.3) |
| **NORMAL** | `EV_MODE_FAULT` | — | **FALLA** | — |
| **FALLA** | `EV_MODE_RECOVER` | — | **NORMAL** | Cartel `MODO NORMAL` |
| **SETUP** | *Salida del Setup (ver 2.2)* | — | **NORMAL** | Descarta los cambios no guardados; cartel `MODO NORMAL` |

`alarma_activa` es verdadero si hay temperatura alta o baja, gas alto, o la inmovilidad está en `ST_MOV_PREALARM` o `ST_MOV_EMERGENCY`. Las fallas se miran solo entre `NORMAL` y `FALLA`. Si el MPU-6500 falla durante `INICIO` (el error del bus se registra en cualquier modo), el sistema pasa a `NORMAL` al terminar el arranque y en el tick siguiente cae en `FALLA`.

### 2.2. Menú de Setup

Solo se atiende en el modo `SETUP`. `menu_data` guarda el usuario elegido (`profile_idx`), la opción de la lista (`param_idx`) y el valor que se está editando (`temp_val`).

* **Estados (`ST_NAME`):**
  - `ST_MENU1`: grilla de 4 usuarios (2 × 2).
  - `ST_MENU2`: lista del usuario: 7 parámetros más la opción "activar el perfil" (8 opciones, con vuelta).
  - `ST_MENU3`: edición del valor de un parámetro.
  - `ST_SAVE_ASK`: pregunta `Guardar cambios?` al salir si hay cambios.
* **Avisos:** al cambiar un valor o activar un perfil se ve un aviso en la línea 2 durante `MESSAGE_TIME_MS` (1 s).

| Current State | Event (Trigger) | [Guard] (Condición) | Next State | Actions / Effects |
| :--- | :--- | :--- | :--- | :--- |
| **ST_MENU1** | `EV_SYS_NEXT` / `EV_SYS_PREV` | — | **ST_MENU1** | Cambia de columna (1⇄2, 3⇄4) |
| **ST_MENU1** | `EV_SYS_UP` / `EV_SYS_DOWN` | — | **ST_MENU1** | Cambia de fila (1⇄3, 2⇄4) |
| **ST_MENU1** | `EV_SYS_ENTER` | — | **ST_MENU2** | `param_idx = 0` |
| **ST_MENU1** | `EV_SYS_ESCAPE` | `[hay cambios sin guardar]` | **ST_SAVE_ASK** | — |
| **ST_MENU1** | `EV_SYS_ESCAPE` | `[no hay cambios]` | *(modo NORMAL)* | `exit_setup()` |
| **ST_MENU2** | `EV_SYS_UP` | — | **ST_MENU2** | Opción anterior (con vuelta) |
| **ST_MENU2** | `EV_SYS_DOWN` | — | **ST_MENU2** | Opción siguiente (con vuelta) |
| **ST_MENU2** | `EV_SYS_ENTER` | `[opción = activar perfil && usuario != activo]` | **ST_MENU2** | Activa el perfil; aplica los umbrales a los sensores; aviso `Perfil activado` |
| **ST_MENU2** | `EV_SYS_ENTER` | `[opción = activar perfil && usuario == activo]` | **ST_MENU2** | — |
| **ST_MENU2** | `EV_SYS_ENTER` | `[opción = un parámetro]` | **ST_MENU3** | `temp_val =` valor actual |
| **ST_MENU2** | `EV_SYS_ESCAPE` | — | **ST_MENU1** | *(Los cambios quedan en RAM hasta salir del Setup)* |
| **ST_MENU3** | `EV_SYS_NEXT` | `[temp_val + paso <= máximo]` | **ST_MENU3** | `temp_val += paso` |
| **ST_MENU3** | `EV_SYS_NEXT` | `[temp_val + paso > máximo]` | **ST_MENU3** | `temp_val = mínimo` |
| **ST_MENU3** | `EV_SYS_PREV` | `[temp_val - paso >= mínimo]` | **ST_MENU3** | `temp_val -= paso` |
| **ST_MENU3** | `EV_SYS_PREV` | `[temp_val - paso < mínimo]` | **ST_MENU3** | `temp_val = máximo` |
| **ST_MENU3** | `EV_SYS_ENTER` | `[temp_val == valor actual]` | **ST_MENU2** | — |
| **ST_MENU3** | `EV_SYS_ENTER` | `[valor distinto && válido]` | **ST_MENU2** | Guarda en el perfil; aplica los umbrales; aviso `Valor cambiado` |
| **ST_MENU3** | `EV_SYS_ENTER` | `[valor distinto && inválido]` | **ST_MENU3** | Aviso `Rango invalido` |
| **ST_MENU3** | `EV_SYS_ESCAPE` | — | **ST_MENU2** | *(Descarta `temp_val`)* |
| **ST_SAVE_ASK** | `EV_SYS_ENTER` | — | **ST_MENU1** | `request_save()`; `save_wait = true` |
| **ST_SAVE_ASK** | `EV_SYS_ESCAPE` | — | **ST_MENU1** | `discard()`; aplica los umbrales; cartel `Descartado`; `exit_pending = true` |

**Salida del Setup.** Al terminar el cartel de `Descartado`, o al terminar el guardado y mostrarse `Config. guardada` o `Error de Flash`, `exit_pending` se cumple y se ejecuta `exit_setup()`, que vuelve al modo `NORMAL`.

| Current State | Event (Trigger) | [Guard] (Condición) | Next State | Actions / Effects |
| :--- | :--- | :--- | :--- | :--- |
| **ST_MENU1** (con `save_wait`) | `Tick` | `[!nvm_busy]` | **ST_MENU1** | Cartel según `take_result()` (guardado o error); `exit_pending = true`; `save_wait = false` |
| **ST_MENU1** (con `exit_pending`) | `Tick` | `[banner_tick == 0 && !save_wait]` | *(modo NORMAL)* | `exit_setup()` |

### 2.3. Inmovilidad del operario

Solo corre en el modo `NORMAL`; en cualquier otro modo se fuerza `ST_MOV_MOVING`. Los tiempos salen del perfil activo (`PARAM_IMMOBILITY_SEC` y `PARAM_PREALARM_SEC`). La variable de estado es `g_task_system_mov` (tipo `task_system_mov_st_t`).

* **Estados (`ST_MOV_NAME`):**
  - `ST_MOV_MOVING`: hay movimiento.
  - `ST_MOV_STILL`: quieto; cuenta el tiempo de inmovilidad.
  - `ST_MOV_PREALARM`: prealarma con cuenta regresiva. Solo la corta el botón Cancelar.
  - `ST_MOV_EMERGENCY`: emergencia. Solo la corta el botón Cancelar.
* **Eventos (`EV_MOV_NAME`, tipo `task_system_mov_ev_t`):** en cada tick se calculan a partir de `motion_sensor_get_status()`: `EV_MOV_MOVING` (`MOT_MOVING`), `EV_MOV_STILL` (`MOT_STILL`) y `EV_MOV_FAULT` (`MOT_FAULT`).
* **Variable:** `mov_tick` (ms que faltan para el próximo paso).

| Current State | Event (Trigger) | [Guard] (Condición) | Next State | Actions / Effects |
| :--- | :--- | :--- | :--- | :--- |
| **ST_MOV_MOVING** | `EV_MOV_STILL` | — | **ST_MOV_STILL** | `mov_tick = tiempo de inmovilidad` |
| **ST_MOV_STILL** | `EV_MOV_MOVING` | — | **ST_MOV_MOVING** | — |
| **ST_MOV_STILL** | `EV_MOV_STILL` / `EV_MOV_FAULT` | `[mov_tick > 0]` | **ST_MOV_STILL** | `mov_tick--` |
| **ST_MOV_STILL** | `EV_MOV_STILL` / `EV_MOV_FAULT` | `[mov_tick == 0]` | **ST_MOV_PREALARM** | `mov_tick = tiempo de prealarma`; `EV_BLE_PREA` |
| **ST_MOV_PREALARM** | cualquiera | `[mov_tick > 0]` | **ST_MOV_PREALARM** | `mov_tick--` |
| **ST_MOV_PREALARM** | cualquiera | `[mov_tick == 0]` | **ST_MOV_EMERGENCY** | `EV_BLE_ALRM_MOV` |
| **ST_MOV_EMERGENCY** | cualquiera | — | **ST_MOV_EMERGENCY** | *(Moverse no la corta)* |
| **ST_MOV_PREALARM** / **ST_MOV_EMERGENCY** | `EV_SYS_ESCAPE` | `[modo NORMAL]` | **ST_MOV_STILL** | `EV_BLE_CANC`; `mov_tick = tiempo de inmovilidad` |
| **Cualquiera** | `Tick` | `[modo != NORMAL]` | **ST_MOV_MOVING** | — |

### 2.4. Salidas: LED, buzzer y pantalla

No es una máquina con estados propios: es una función de las condiciones actuales. `task_system` pide un patrón a `task_actuator` solo cuando el patrón cambia (`ind_green` e `ind_red`). El buzzer sigue siempre al LED rojo.

La pantalla tampoco es una máquina: cada `SCREEN_REFRESH_MS` (100 ms) `task_system` arma el texto de las dos líneas con `snprintf`, según el modo y las alarmas, borra la imagen del LCD y escribe las dos líneas con `put_event_task_display()`. `task_display` es la que lo manda al LCD.

| Condición | LED verde | LED rojo y buzzer |
| :--- | :--- | :--- |
| Modo `INICIO` o `SETUP` | `EV_ACT_BLINK` | `EV_ACT_OFF` |
| Modo `NORMAL` con temperatura alta o baja, gas alto o `ST_MOV_EMERGENCY` | `EV_ACT_OFF` | `EV_ACT_ON` |
| Modo `NORMAL` con `ST_MOV_PREALARM` (y sin las alarmas de arriba) | `EV_ACT_OFF` | `EV_ACT_BLINK` |
| Modo `NORMAL` sin alarmas | `EV_ACT_ON` | `EV_ACT_OFF` |
| Modo `FALLA` | `EV_ACT_OFF` | `EV_ACT_DOUBLE` |

### 2.5. Pedido de tramas al Bluetooth

`task_system` decide qué trama mandar y se la pide a `task_ble` con `put_event_task_ble()`, junto con los datos que lleva (`task_ble_data_t`).

| Modo / evento | Condición | Trama que pide |
| :--- | :--- | :--- |
| `NORMAL` | Cada `BLE_STAT_PERIOD_MS` (1 s) | `EV_BLE_STAT` |
| `NORMAL` | La temperatura pasa a `TEMP_HIGH` | `EV_BLE_ALRM_TEMP` |
| `NORMAL` | La temperatura pasa a `TEMP_LOW` | `EV_BLE_ALRM_TEMP_LOW` |
| `NORMAL` | El gas pasa a `GAS_HIGH` | `EV_BLE_ALRM_GAS` |
| `NORMAL` | La inmovilidad pasa a `ST_MOV_PREALARM` | `EV_BLE_PREA` |
| `NORMAL` | La inmovilidad pasa a `ST_MOV_EMERGENCY` | `EV_BLE_ALRM_MOV` |
| `NORMAL` | Cancelar corta la prealarma o la emergencia | `EV_BLE_CANC` |
| `NORMAL` | Llega `EV_SYS_BLE_STATUS` (letra `b`) | `EV_BLE_STAT` |
| `FALLA` | Al entrar y luego cada 1 s, por cada fuente averiada | `EV_BLE_FALL` (fuente `TEMP`, `GAS` o `MPU`) |
| `INICIO` y `SETUP` | — | Ninguna |

---

## 3. `task_display` (Actuar)

Manda la imagen del LCD (2 filas × 16 columnas) por el bus I2C, **un carácter por tick** (más el comando de cursor al cambiar de fila). `task_system` escribe el texto en la imagen con `put_event_task_display()`, que levanta `flag` y pone el evento `EV_DSP_UPDATE`. `task_system` lo hace cada `SCREEN_REFRESH_MS` (100 ms), y cada vez se envía la pantalla completa.

* **Estados (`ST_DSP_NAME`):**
  - `ST_DSP_IDLE`: sin envío en curso.
  - `ST_DSP_UPDATE`: manda un carácter por tick. Al terminar una fila manda también el comando que pone el cursor al principio de la siguiente.
* **Eventos (`EV_DSP_NAME`, tipo `task_display_ev_t`):** `EV_DSP_UPDATE` pide mandar la imagen al LCD y `EV_DSP_IDLE` es el valor de reposo. Lo pone `put_event_task_display()` junto con `flag`.
* **Variables:** `row`, `column` (posición que se está enviando), `flag` (hay un pedido sin atender) y `lcd_ok` (el LCD respondió al iniciar; si no, la tarea no hace nada).

Secuencia principal: `ST_DSP_IDLE` → `ST_DSP_UPDATE` (32 caracteres, con un cambio de fila en el medio) → `ST_DSP_IDLE`

| Current State | Event (Trigger) | [Guard] (Condición) | Next State | Actions / Effects |
| :--- | :--- | :--- | :--- | :--- |
| **ST_DSP_IDLE** | `EV_DSP_UPDATE` | `[flag]` | **ST_DSP_UPDATE** | `flag = false; row = 0; column = 0`; comando de cursor a la fila 0 |
| **ST_DSP_UPDATE** | `Tick` | `[column < 15]` | **ST_DSP_UPDATE** | Manda el carácter; `column++` |
| **ST_DSP_UPDATE** | `Tick` | `[column == 15 && row < 1]` | **ST_DSP_UPDATE** | Manda el carácter; `column = 0; row++`; comando de cursor a la fila nueva |
| **ST_DSP_UPDATE** | `Tick` | `[column == 15 && row == 1]` | **ST_DSP_IDLE** | Manda el último carácter |

No se mira si cada escritura entró en la cola del bus: si se llenara (con menos del 10 % de carga no debería), se pierde ese carácter y el envío siguiente, 100 ms después, corrige la pantalla.

---

## 4. `task_actuator` (Actuar)

Maneja tres salidas con la misma máquina: `ID_LED_GREEN`, `ID_LED_RED` y `ID_BUZZER` (este último con el PWM de TIM3). Cada salida tiene su propio estado, que es el **patrón** que está haciendo.

* **Estados (`ST_ACT_NAME`):**
  - `ST_ACT_OFF`: apagada.
  - `ST_ACT_ON`: encendida fija.
  - `ST_ACT_BLINK`: parpadeo, `BLINK_ON_MS` encendida (500 ms) y `BLINK_OFF_MS` apagada (500 ms).
  - `ST_ACT_DOUBLE`: doble pulso, en 4 fases: encendida 100 ms, apagada 100 ms, encendida 100 ms y apagada 700 ms.
* **Eventos de entrada (`EV_ACT_NAME`):** `EV_ACT_OFF`, `EV_ACT_ON`, `EV_ACT_BLINK` y `EV_ACT_DOUBLE`, que manda `task_system` con `put_event_task_actuator(event, id)`.
* **Variables:** `tick` (ms que faltan para el próximo cambio) y `phase` (paso del patrón: par = encendida, impar = apagada).

Cuando llega un evento cuyo patrón es **igual al actual**, no se reinicia. Cuando es distinto, el patrón arranca encendido (salvo `OFF`).

| Current State | Event (Trigger) | [Guard] (Condición) | Next State | Actions / Effects |
| :--- | :--- | :--- | :--- | :--- |
| **Cualquiera** | `EV_ACT_OFF` | `[estado != ST_ACT_OFF]` | **ST_ACT_OFF** | Salida apagada; `phase = 0` |
| **Cualquiera** | `EV_ACT_ON` | `[estado != ST_ACT_ON]` | **ST_ACT_ON** | Salida encendida; `phase = 0` |
| **Cualquiera** | `EV_ACT_BLINK` | `[estado != ST_ACT_BLINK]` | **ST_ACT_BLINK** | Salida encendida; `phase = 0; tick = BLINK_ON_MS` |
| **Cualquiera** | `EV_ACT_DOUBLE` | `[estado != ST_ACT_DOUBLE]` | **ST_ACT_DOUBLE** | Salida encendida; `phase = 0; tick = DOUBLE_ON1_MS` |
| **Cualquiera** | El mismo patrón que el actual | — | **el mismo** | *(No se reinicia)* |
| **ST_ACT_BLINK** | `Tick` | `[tick > 0]` | **ST_ACT_BLINK** | `tick--` |
| **ST_ACT_BLINK** | `Tick` | `[tick == 0]` | **ST_ACT_BLINK** | Siguiente fase: `phase` alterna 0↔1; par = encendida, impar = apagada; `tick` = tiempo de la fase |
| **ST_ACT_DOUBLE** | `Tick` | `[tick > 0]` | **ST_ACT_DOUBLE** | `tick--` |
| **ST_ACT_DOUBLE** | `Tick` | `[tick == 0]` | **ST_ACT_DOUBLE** | Siguiente fase: `phase` recorre 0→1→2→3→0; par = encendida, impar = apagada; `tick` = tiempo de la fase |

---

## 5. `task_ble` (Actuar)

Solo transmite. `task_system` le pide cada trama con `put_event_task_ble()`; esa función arma la trama en ASCII y la guarda en una cola de `BLE_QUEUE_QTY` (6) tramas. `task_ble` las manda **de a una**, por interrupción, con una pausa entre tramas. La única entrada que atiende es la letra `b` del teléfono, que le avisa a `task_system` con `EV_SYS_BLE_STATUS`.

* **Estados (`ST_BLE_NAME`):**
  - `ST_BLE_IDLE`: sin envío en curso. `tick` cuenta la pausa hasta la próxima trama.
  - `ST_BLE_SENDING`: la UART está transmitiendo una trama. `tick` cuenta el tiempo límite.
* **Tiempos:** `BLE_TX_GAP_MS` (10 ms) de pausa entre tramas y `BLE_TX_TIMEOUT_MS` (200 ms) de tiempo límite del envío.
* **Eventos del envío (`EV_BLE_TX_NAME`, tipo `task_ble_tx_ev_t`):** en cada tick se calcula `EV_BLE_TX_DONE` si la UART terminó de mandar la trama (solo en `ST_BLE_SENDING`), `EV_BLE_TX_FRAME` si hay una trama esperando en la cola y `EV_BLE_TX_NONE` si no pasa nada.
* **Banderas de las interrupciones:** el fin de envío (`ble_tx_done`) y la recepción de un carácter (`ble_rx_flag`) solo levantan banderas; el trabajo se hace en la tarea.

| Current State | Event (Trigger) | [Guard] (Condición) | Next State | Actions / Effects |
| :--- | :--- | :--- | :--- | :--- |
| **ST_BLE_IDLE** | cualquiera | `[tick > 0]` | **ST_BLE_IDLE** | `tick--` |
| **ST_BLE_IDLE** | `EV_BLE_TX_FRAME` | `[tick == 0 && el envío arranca bien]` | **ST_BLE_SENDING** | Saca la trama de la cola; `tick = BLE_TX_TIMEOUT_MS` |
| **ST_BLE_IDLE** | `EV_BLE_TX_FRAME` | `[tick == 0 && la UART no estaba lista]` | **ST_BLE_IDLE** | *(Se pierde la trama)*; `tick = BLE_TX_GAP_MS` |
| **ST_BLE_IDLE** | `EV_BLE_TX_NONE` | `[tick == 0]` | **ST_BLE_IDLE** | — |
| **ST_BLE_SENDING** | `EV_BLE_TX_DONE` | — | **ST_BLE_IDLE** | `tick = BLE_TX_GAP_MS` |
| **ST_BLE_SENDING** | otro | `[tick > 0]` | **ST_BLE_SENDING** | `tick--` |
| **ST_BLE_SENDING** | otro | `[tick == 0]` | **ST_BLE_IDLE** | Cancela el envío; `tick = BLE_TX_GAP_MS` |

**Recepción** (en cada tick, aparte del envío): si llegó un carácter y es `b` (`BLE_CMD_STATUS`), se manda `EV_SYS_BLE_STATUS` a `task_system`. Después se vuelve a armar la recepción de un carácter.

---

## 6. Módulos de apoyo con máquinas de estados

No son tareas: los llama una tarea una vez por tick. Siguen el mismo estilo.

### 6.1. `i2c_bus` (lo llama `task_sensor`)

Es el bus I2C1, compartido por el LCD y el MPU-6500. Las tareas piden transferencias (`i2c_bus_write()` y `i2c_bus_mem_read()`) y quedan en una cola de `I2C_QUEUE_LEN` (8) lugares; se atienden en el orden en que llegan. `i2c_bus_update()` las hace **de a una**, por interrupción.

* **Estados (`ST_I2C_NAME`, tipo `i2c_bus_st_t`):**
  - `ST_I2C_IDLE`: sin transferencia en curso.
  - `ST_I2C_START`: le pide la transferencia a la HAL. Si la HAL todavía estaba cerrando la anterior, se queda en este estado y reintenta en el próximo tick.
  - `ST_I2C_BUSY`: transferencia en curso, esperando que termine.
* **Eventos (`EV_I2C_NAME`, tipo `i2c_bus_ev_t`):** se calculan en cada tick a partir de las banderas que levantan los callbacks de la HAL: `EV_I2C_ERROR`, `EV_I2C_DONE` y `EV_I2C_NONE`.
* **Variables:** `i2c_timeout_ticks` (ticks de la transferencia en curso, con tiempo límite `I2C_TIMEOUT_MS`, 5 ms) e `i2c_start_retries` (reintentos de arranque, hasta `I2C_START_RETRIES`, 3).
* **Acciones:** al fallar una transferencia (error de la HAL o tiempo límite) se reinicia el periférico (`HAL_I2C_DeInit()` y `HAL_I2C_Init()`), se vuelve a `ST_I2C_IDLE` y se llama a la función de error con la dirección del dispositivo. Si falla el arranque, se avisa igual pero sin reiniciar.

| Current State | Event (Trigger) | [Guard] (Condición) | Next State | Actions / Effects |
| :--- | :--- | :--- | :--- | :--- |
| **ST_I2C_IDLE** | `Tick` | `[hay una transferencia en la cola]` | **ST_I2C_START** | Saca la más vieja de la cola; `i2c_start_retries = 0` |
| **ST_I2C_IDLE** | `Tick` | `[cola vacía]` | **ST_I2C_IDLE** | — |
| **ST_I2C_START** | `Tick` | `[la HAL arranca la transferencia]` | **ST_I2C_BUSY** | `i2c_timeout_ticks = 0` |
| **ST_I2C_START** | `Tick` | `[la HAL está ocupada && reintentos < 3]` | **ST_I2C_START** | `i2c_start_retries++` |
| **ST_I2C_START** | `Tick` | `[falla el arranque]` | **ST_I2C_IDLE** | Llama a la función de error |
| **ST_I2C_BUSY** | `EV_I2C_DONE` | — | **ST_I2C_IDLE** | Si la lectura trae `done`, se pone en verdadero |
| **ST_I2C_BUSY** | `EV_I2C_ERROR` | — | **ST_I2C_IDLE** | Reinicia el periférico y llama a la función de error |
| **ST_I2C_BUSY** | `EV_I2C_NONE` | `[ticks de la transferencia < I2C_TIMEOUT_MS]` | **ST_I2C_BUSY** | Sigue esperando |
| **ST_I2C_BUSY** | `EV_I2C_NONE` | `[ticks de la transferencia >= I2C_TIMEOUT_MS]` | **ST_I2C_IDLE** | Reinicia el periférico y llama a la función de error *(tiempo límite)* |

En el mismo tick en que una transferencia termina o falla, si hay otra en la cola se la toma y se la pide a la HAL.

### 6.2. `task_system_nvm` (lo llama `task_system`)

Guarda los perfiles en la última página de la Flash (`0x0801FC00`). Cada guardado agrega un registro en el primer hueco libre, de a media palabra (16 bits) por tick, sin borrar la página. El registro lleva una palabra mágica y un CRC32 que se graba al final.

* **Estados (`ST_NVM_NAME`, tipo `task_system_nvm_st_t`):**
  - `ST_NVM_IDLE`: sin guardado en curso.
  - `ST_NVM_SEARCH`: busca un hueco libre (todo en `0xFFFF`).
  - `ST_NVM_UNLOCK`: desbloquea la Flash.
  - `ST_NVM_PROGRAM`: graba una media palabra por tick.
  - `ST_NVM_LOCK`: bloquea la Flash.
  - `ST_NVM_VERIFY`: relee lo grabado y lo compara con el registro.
* **Eventos (`EV_NVM_NAME`, tipo `task_system_nvm_ev_t`):** solo se calculan en `ST_NVM_SEARCH` (`EV_NVM_PAGE_FULL`, `EV_NVM_SLOT_USED` y `EV_NVM_SLOT_FREE`) y en `ST_NVM_VERIFY` (`EV_NVM_VERIFY_OK` y `EV_NVM_VERIFY_ERROR`). En los demás estados es `EV_NVM_NONE`.
* **Orden de guardado:** `task_system_nvm_request_save()` solo cambia el estado a `ST_NVM_SEARCH` y arma el registro. Si ya había un guardado en curso, deja `nvm_resave = true` y se vuelve a guardar al terminar.
* **Resultado:** al terminar queda en `nvm_result` (`NVM_RESULT_OK` o `NVM_RESULT_ERROR`); `task_system` lo lee con `task_system_nvm_take_result()`.
* **Falla (`nvm_fail`):** limpia las banderas de la Flash, la bloquea, descarta el hueco, deja `NVM_RESULT_ERROR` y vuelve a `ST_NVM_IDLE`.

| Current State | Event (Trigger) | [Guard] (Condición) | Next State | Actions / Effects |
| :--- | :--- | :--- | :--- | :--- |
| **ST_NVM_IDLE** | `request_save()` | — | **ST_NVM_SEARCH** | Arma el registro con los perfiles; `nvm_hw_idx = 0` |
| **ST_NVM_SEARCH** | `EV_NVM_SLOT_USED` | — | **ST_NVM_SEARCH** | `nvm_slot++` *(hueco a medio escribir: se salta, uno por tick)* |
| **ST_NVM_SEARCH** | `EV_NVM_SLOT_FREE` | — | **ST_NVM_UNLOCK** | — |
| **ST_NVM_SEARCH** | `EV_NVM_PAGE_FULL` | `[borrado y grabado en el hueco 0 correctos]` | **ST_NVM_IDLE** | Borra la página y graba en el hueco 0 *(único borrado con el sistema andando, unos 25 ms)*; `NVM_RESULT_OK` |
| **ST_NVM_SEARCH** | `EV_NVM_PAGE_FULL` | `[falla el borrado o el grabado]` | **ST_NVM_IDLE** | `nvm_fail()` |
| **ST_NVM_UNLOCK** | `Tick` | `[el desbloqueo sale bien]` | **ST_NVM_PROGRAM** | — |
| **ST_NVM_UNLOCK** | `Tick` | `[falla el desbloqueo]` | **ST_NVM_IDLE** | `nvm_fail()` |
| **ST_NVM_PROGRAM** | `Tick` | `[la media palabra se graba bien && quedan más]` | **ST_NVM_PROGRAM** | `nvm_hw_idx++` |
| **ST_NVM_PROGRAM** | `Tick` | `[la media palabra se graba bien && era la última]` | **ST_NVM_LOCK** | — |
| **ST_NVM_PROGRAM** | `Tick` | `[falla el grabado]` | **ST_NVM_IDLE** | `nvm_fail()` |
| **ST_NVM_LOCK** | `Tick` | — | **ST_NVM_VERIFY** | Bloquea la Flash |
| **ST_NVM_VERIFY** | `EV_NVM_VERIFY_OK` | `[!nvm_resave]` | **ST_NVM_IDLE** | `nvm_saved = registro; nvm_slot++`; `NVM_RESULT_OK` |
| **ST_NVM_VERIFY** | `EV_NVM_VERIFY_OK` | `[nvm_resave]` | **ST_NVM_SEARCH** | `nvm_saved = registro; nvm_slot++`; vuelve a armar el registro con lo más nuevo; `nvm_resave = false; nvm_hw_idx = 0` |
| **ST_NVM_VERIFY** | `EV_NVM_VERIFY_ERROR` | — | **ST_NVM_IDLE** | `nvm_fail()` |

---

## Anexo. Estados de las bibliotecas de cálculo

`temp_sensor`, `gas_sensor` y `motion_sensor` no son tareas: son bibliotecas que solo `task_system` actualiza, con las lecturas de `sensor_data_t`. Cada una guarda un estado que las alarmas, las salidas y las pantallas consultan.

### A.1. LM35 (`temp_sensor`)

Una lectura vale si está entre `LM35_MIN_X10` (2,0 °C) y `LM35_MAX_X10` (150,0 °C) y no salta más de `LM35_MAX_JUMP_X10` (5,0 °C) respecto de la ventana anterior. `TEMP_FAULT_WINDOWS` (3) ventanas malas seguidas dan falla y `TEMP_RECOVER_WINDOWS` (3) ventanas buenas seguidas la sacan. `hyst` es la histéresis del perfil.

| Current State | Event (Trigger) | [Guard] (Condición) | Next State | Actions / Effects |
| :--- | :--- | :--- | :--- | :--- |
| **TEMP_OK** | Ventana de 100 ms | `[temp > máx]` | **TEMP_HIGH** | — |
| **TEMP_OK** | Ventana de 100 ms | `[temp < mín]` | **TEMP_LOW** | — |
| **TEMP_HIGH** | Ventana de 100 ms | `[temp <= máx - hyst]` | **TEMP_OK** | — |
| **TEMP_LOW** | Ventana de 100 ms | `[temp >= mín + hyst]` | **TEMP_OK** | — |
| **TEMP_OK / HIGH / LOW** | Ventana de 100 ms | `[lectura inválida, 3 seguidas]` | **TEMP_FAULT** | `valid = false` |
| **TEMP_FAULT** | Ventana de 100 ms | `[lectura válida, 3 seguidas]` | **TEMP_OK** | `valid = true` |

### A.2. MQ-2 (`gas_sensor`)

Empieza en `GAS_WARMUP` y no genera alarmas hasta cumplir `GAS_WARMUP_MS` (30 s, que se cuentan de a ventanas de 100 ms). Una lectura menor que `GAS_MIN_RAW` (40) no vale (sensor desconectado).

| Current State | Event (Trigger) | [Guard] (Condición) | Next State | Actions / Effects |
| :--- | :--- | :--- | :--- | :--- |
| **GAS_WARMUP** | Ventana de 100 ms | `[terminó el precalentamiento]` | **GAS_OK** | — |
| **GAS_OK** | Ventana de 100 ms | `[gas > máx]` | **GAS_HIGH** | — |
| **GAS_HIGH** | Ventana de 100 ms | `[gas <= máx - hyst]` | **GAS_OK** | — |
| **GAS_OK / HIGH** | Ventana de 100 ms | `[lectura inválida, 3 seguidas]` | **GAS_FAULT** | `valid = false` |
| **GAS_FAULT** | Ventana de 100 ms | `[lectura válida, 3 seguidas]` | **GAS_OK** | `valid = true` |

### A.3. MPU-6500 (`motion_sensor`)

Una muestra indica movimiento si la suma de lo que cambió cada uno de los tres ejes respecto de la anterior supera el umbral `MOTION_ACCEL_THR`. Quieto es `MOTION_HOLD_SAMPLES` (10) muestras sin movimiento (0,5 s). Un error del bus da falla; `MOTION_RECOVER_SAMPLES` (3) muestras buenas la sacan.

| Current State | Event (Trigger) | [Guard] (Condición) | Next State | Actions / Effects |
| :--- | :--- | :--- | :--- | :--- |
| **MOT_MOVING** | Muestra (50 ms) | `[sin movimiento, 10 seguidas]` | **MOT_STILL** | — |
| **MOT_STILL** | Muestra (50 ms) | `[hay movimiento]` | **MOT_MOVING** | `still_count = 0` |
| **Cualquiera** | `motion_sensor_report_error()` | — | **MOT_FAULT** | — |
| **MOT_FAULT** | Muestra (50 ms) | `[3 muestras buenas seguidas]` | **MOT_MOVING** | `still_count = 0` |
| **MOT_MOVING / STILL** | `motion_sensor_calibrate()` | `[no está en falla]` | **MOT_MOVING** | Olvida la muestra anterior y `still_count` |
