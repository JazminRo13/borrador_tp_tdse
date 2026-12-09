# Firmware: configuración en STM32CubeIDE y carga en la placa

Trabajo Final TA134, Curso-Grupo 1A-08. Placa NUCLEO-F103RB, STM32CubeIDE 1.19.0.

Esta guía describe cómo abrir, configurar, compilar y probar el proyecto. El funcionamiento del código está en `../Funcionamiento_Firmware.md` y las máquinas de estado en `../Tablas_de_Estados.md`.

## Estado del código

| Módulo | Estado |
| :--- | :--- |
| Menú, perfiles, pantallas y guardado en Flash | Probado en la placa |
| `i2c_bus` y `display` (LCD por PCF8574) | Probado en la placa |
| `adc_dma`, joystick y pulsadores | Probado en la placa |
| Temperatura (LM35) y gas (MQ-2) | Probado en la placa. Falta calibrar |
| Movimiento (MPU-6500) e inmovilidad | Probado en la placa. Falta ajustar el umbral |
| LEDs, buzzer, modos `INICIO` y `FALLA` | Probado en la placa |
| Bluetooth (HM-10) | Probado en la placa |

## 1. Abrir el proyecto

En STM32CubeIDE: `File > Import > General > Existing Projects into Workspace` y elegir la carpeta que contiene el archivo `.ioc`. La configuración de las secciones 2 y 3 ya está hecha en el proyecto; sirve de referencia y para revisarla después de regenerar el código.

## 2. Configurar el `.ioc`

### 2.1 Sistema y reloj

- `System Core > SYS`: **Debug = Serial Wire** (libera `PB4`, el LED verde). `Timebase Source = SysTick`.
- `System Core > RCC`: dejar HSE desactivado y usar HSI.
- `Clock Configuration`: fuente del PLL **HSI/2**, multiplicador **×16**, `SYSCLK = 64 MHz`, `AHB /1`, `APB1 /2` (32 MHz, los timers quedan en 64 MHz), `APB2 /1`, prescaler del ADC **/8** (8 MHz). Coincide con el `.ioc` del TP3 (`PLLMUL16`, `APB1 /2`, `SYSCLK = 64 MHz`).

### 2.2 GPIO

Poner estos nombres exactos en *User Label*, porque `board.h` usa `LED_GREEN_Pin`, `BTN_ENTER_Pin`, etc.

| Pin | Modo | Label | Notas |
| :---: | :--- | :--- | :--- |
| `PB4` | `GPIO_Output` | `LED_GREEN` | Nivel inicial bajo |
| `PB5` | `GPIO_Output` | `LED_RED` | Nivel inicial bajo |
| `PA6` | `TIM3_CH1` | `BUZZER` | PWM de 2,5 kHz con el buzzer pasivo (prescaler 63, período 399, pulso 200) |
| `PC0` | `GPIO_Input` | `BTN_ESC` | `No pull-up and no pull-down`: activo en bajo, `BTN_ESC_PRESSED = RESET` |
| `PC1` | `GPIO_Input` | `BTN_ENTER` | Igual que `PC0` |
| `PB10` | `GPIO_Input` | `JOY_SW` | Igual que `PC0` |

El antirrebote es por software, con `BTN_DEBOUNCE_MS` en `board.h`. Los tres pulsadores llevan el circuito de B1 (pull-up de 4,7 kΩ a 3,3 V, pulsador a GND y filtro de 100 nF más 100 Ω): son activos en bajo y no usan la *pull* interna.

### 2.3 TIM2 (disparo del ADC)

- `Timers > TIM2`: *Clock Source = Internal Clock*.
- `Channel2 = PWM Generation No Output` (PWM1, no ocupa `PA1`). **`Pulse = 50`** (con 0 `OC2REF` nunca sube y el ADC no dispara). En el F1 el disparo del ADC es el flanco de `OC2REF`: en *Output Compare No Output* (*Frozen*) el ADC no convierte y el buffer queda en 2048. CubeMX marca el canal en amarillo (conflicto con `PA1` y `PB3`), pero no asigna ningún pin: verificar que `tim.c` no tenga `MspPostInit` ni `AFIO`.
- Cálculo del período. CubeMX pide el valor del registro, que es el valor deseado menos 1, porque el hardware cuenta `registro + 1`:

  | Parámetro | Valor deseado (x) | Valor en CubeMX (x - 1) | Cuenta del hardware (registro + 1) |
  | :--- | :---: | :---: | :---: |
  | `Prescaler` (PSC) | 6400 | **6399** | 6400 |
  | `Counter Period` (ARR) | 100 | **99** | 100 |

  `f_evento = f_timer / ((PSC + 1) × (ARR + 1)) = 64 MHz / (6400 × 100) = 100 Hz`, es decir un evento cada **10 ms**. El contador del timer corre a 64 MHz / 6400 = 10 kHz (100 µs por cuenta), y 100 cuentas son 10 ms.
- `Pulse = 50` (valor de comparación del canal 2, entre 0 y ARR; el disparo ocurre cuando el contador llega a 50, a mitad del período, y no afecta la frecuencia).

### 2.4 ADC1 con DMA

- `Analog > ADC1`: activar `IN0` (`PA0`), `IN1` (`PA1`), `IN4` (`PA4`) e `IN8` (`PB0`).
- `Scan Conversion Mode = Enabled`, `Continuous Conversion Mode = Disabled`, `Discontinuous = Disabled`.
- `External Trigger Conversion Source = Timer 2 Capture Compare 2 event`.
- `Number of Conversion = 4`. Rangos en este orden: 1 = `IN0`, 2 = `IN1`, 3 = `IN4`, 4 = `IN8`. En los cuatro, `Sampling Time = 28.5 Cycles`.
- Pestaña `DMA Settings`: `Add`, `ADC1`, canal `DMA1 Channel 1`, **Mode = Circular**, *Data Width* `Half Word` en periférico y en memoria, *Increment Address* solo en memoria.
- Pestaña `NVIC Settings`: activar `DMA1 channel1 global interrupt`.

El orden de los rangos importa: `ADC_CH_TEMP..ADC_CH_JOY_Y` de `board.h` asumen 0, 1, 2 y 3 en ese orden.

### 2.5 I2C1

- `Connectivity > I2C1`: modo `I2C`. Asignar `PB8` (SCL) y `PB9` (SDA) haciendo clic en los pines; CubeMX activa `I2C1_REMAP` solo.
- `Speed Mode = Standard (100 kHz)`: es la velocidad del libro para el PCF8574 y da margen con el conversor de nivel BSS138 y las pull-ups en paralelo. Se puede subir a 400 kHz después de medir.
- `NVIC Settings`: activar `I2C1 event interrupt` e `I2C1 error interrupt` (el código usa `_IT`).

### 2.6 USART1 (Bluetooth)

- `Connectivity > USART1`: `Asynchronous`, `PA9` TX y `PA10` RX, 9600 bps, 8N1 (HM-10 por defecto).
- `NVIC Settings`: activar `USART1 global interrupt`.

### 2.7 Generación

`Project Manager > Code Generator`: *Generate peripheral initialization as a pair of .c/.h files*, y mantener *Keep user code when re-generating*. Luego `Ctrl+S` para generar.

## 3. Integrar `app/` con `Core/`

1. **Includes**: clic derecho en el proyecto, `Properties > C/C++ General > Paths and Symbols > Includes > GNU C > Add`: `${ProjDirPath}/app/inc` y `${ProjDirPath}/app/src`. Marcar *Add to all configurations*.
   Después, en la pestaña **Source Location** de la misma ventana: `Add Folder...`, marcar `app` y aceptar. Sin este paso, `app/` no se compila y el enlazado falla con `undefined reference to 'app_init'` y `'app_update'`.
2. **`Core/Src/main.c`**, solo dentro de los bloques `USER CODE`:

```c
/* USER CODE BEGIN Includes */
#include "app.h"
/* USER CODE END Includes */

/* USER CODE BEGIN 2 */
app_init();
/* USER CODE END 2 */

  while (1)
  {
    /* USER CODE BEGIN 3 */
    app_update();
  }
  /* USER CODE END 3 */
```

3. **`Core/Src/stm32f1xx_it.c`**: en `SysTick_Handler`, dentro de `USER CODE BEGIN SysTick_IRQn 1`, agregar `HAL_SYSTICK_IRQHandler();`. Sin esa llamada no se ejecuta `HAL_SYSTICK_Callback()`, el contador de ticks de `app_it.c` no avanza y `app_update()` nunca corre las tareas (el LCD queda en blanco).
4. **Reservar la página de la Flash**: el perfil se guarda en `0x0801FC00` (última página de 1 KB). En `STM32F103RBTX_FLASH.ld`, cambiar `FLASH (rx) : ORIGIN = 0x8000000, LENGTH = 128K` por `LENGTH = 127K`. Si no, el código puede crecer encima de esa página y el borrado la daña.
5. **Logger y semihosting** (regla de la cátedra, `context_tdse.md`): la consola de depuración usa semihosting con OpenOCD, como el TP3. `LOGGER_CONFIG_USE_SEMIHOSTING` está en 1 en `logger.h`. Con 1 la placa se detiene si no hay un depurador conectado; para correr sin depurador, poner la macro en 0. Pasos, copiados del TP3 (`tdse-tp3_03-system_setup_menu`):
   - `main.c`: ya incluye `logger.h`, declara `initialise_monitor_handles()` en `USER CODE BEGIN 0` y la llama al inicio de `main()` en `USER CODE BEGIN 1`, ambos dentro de `#if (1 == LOGGER_CONFIG_USE_SEMIHOSTING)`. Si se regenera el `.ioc` los bloques `USER CODE` se conservan.
   - Enlazador (`Properties > C/C++ Build > Settings > MCU/MCU GCC Linker`): *Miscellaneous > Other flags* `-specs=rdimon.specs` y *Libraries (-l)* `rdimon`. Sin esto no enlaza o no imprime.
   - Depuración con OpenOCD (ver sección 5), con el comando de inicio `monitor arm semihosting enable`.
   - **Excluir `Core/Src/syscalls.c` del build** (como el TP3, que tiene `excluding="Src/syscalls.c"` en su `.cproject`): clic derecho sobre el archivo, `Resource Configurations > Exclude from Build...`, marcar `Debug` y `Release`. Si no, el enlazador falla con `multiple definition of '_lseek'`, `'_close'`, `'_open'`, `'_isatty'`, `'_unlink'`, `'_times'` e `'initialise_monitor_handles'`, porque `librdimon` ya define esas funciones.
6. **`app_update()` en `main.c`**: debe estar dentro de `USER CODE BEGIN 3` (en el `while(1)`). Si está fuera de las zonas `USER CODE`, CubeMX la borra al regenerar el `.ioc` y el programa arranca pero no ejecuta ninguna tarea. Después de regenerar, revisar también `Pulse = 50` en `tim.c`.
7. **Sleep**: `APP_SLEEP_ENABLE` en `board.h` está en 0. Con 1, la CPU duerme al terminar cada vuelta.

## 4. Compilar

1. `Project > Build Project` (`Ctrl+B`). Debe terminar sin errores.
2. Si aparece `undefined reference to hadc1`, `htim2` o `hi2c1`, los nombres de los handles no coinciden con los de CubeMX (los generados por defecto son esos).
3. Si aparece `unknown type name 'LED_GREEN_Pin'` o similar, falta el *User Label* del pin (2.2).
4. Anotar el uso de Flash y RAM de la pestaña *Build Analyzer* para la memoria (capítulo 4).

## 5. Cargar la placa

1. Conectar la NUCLEO por USB (ST-LINK integrado). No hace falta alimentar nada más para esta prueba; el LCD, si se conecta, necesita 5 V.
2. `Run > Debug As > STM32 C/C++ Application`. En la primera ejecución, en `Debugger`: *Interface = SWD* y *Debug probe = ST-LINK (OpenOCD)*, como en el TP3. En la pestaña `Startup`, en *Initialization Commands*, poner `monitor arm semihosting enable` (necesario para la consola de semihosting). Si la placa pide actualizar el firmware del ST-LINK, aceptar.
3. Con `Resume (F8)` el programa corre. Para cargar sin depurar: `Run > Run As > STM32 C/C++ Application`.

## 6. Qué probar, en orden

| Prueba | Cómo | Resultado esperado |
| :--- | :--- | :--- |
| 1. Arranque sin periféricos | Solo la NUCLEO | El programa corre; en el depurador `g_app_cnt` crece 1 por ms |
| 2. LCD | Conectar el LCD a `PB8`/`PB9` a través del conversor de nivel | Arranca con la cuenta regresiva y luego se ve la pantalla normal |
| 3. Dirección del LCD | Si el LCD no responde | El módulo usado respondió en `0x27` (escáner I2C). Si fuera otro, probar `LCD_I2C_ADDR` en `0x3F` en `board.h` |
| 4. Botones | `PC0`, `PC1`, `PB10` | Cancelar y Enter generan un solo evento por pulsado (20 ms de antirrebote) |
| 5. Joystick | `PA4`, `PB0` | Con el stick en reposo, ningún evento. Si no, ajustar `JOY_LOW_RAW` y `JOY_HIGH_RAW` |
| 6. Menú Setup | Entrar a SETUP, moverse por la grilla de usuarios y recorrer la lista `n/8` de un usuario | Pantallas según `../Funcionamiento_Firmware.md`, sección 4 |
| 7. Flash | Activar un perfil con `8/8 Activar` (o editar un valor), resetear la placa | Al reiniciar se mantiene el perfil activo |
| 8. Temperatura | LM35 en `PA0` (sección 6.3) | La pantalla NORMAL muestra la temperatura real y cambia al tocar el sensor |

Si el LCD se queda en blanco con el cursor, o el sistema pasa a FALLA, el primer sospechoso es el bus I2C (pull-ups, conversor de nivel o dirección).

### 6.1. Medición de tiempos

El ejecutivo mide cada tarea con el contador de ciclos del DWT (`dwt.h`) y guarda los resultados en microsegundos en `task_dta_list[]` (`NOE`, `LET`, `BCET` y `WCET`, un elemento por tarea: `task_sensor`, `task_system`, `task_display`, `task_actuator` y `task_ble`). `g_app_runtime_us` es la suma de las cinco tareas en el último tick, es decir, la duración de la vuelta (RNF-02: menos de 1 ms).

1. Sin logs por semihosting (el `LOGGER_INFO` tarda milisegundos y falsea la medida), compilar, cargar y presionar *Resume*.
2. En *Live Expressions* agregar `task_dta_list`, `g_app_runtime_us`, `g_app_cnt` y `g_app_tick_cnt`. Si el depurador no actualiza las variables en marcha, pausar, leer y reanudar.
3. Antes de cada escenario, poner a mano `WCET = 0` y `BCET = 1000` en las cinco tareas, para que los valores correspondan solo a ese escenario.
4. Escenarios, unos 30 a 60 s cada uno: (a) pantalla `NORMAL` en reposo; (b) navegando el menú sin parar con el joystick y los pulsadores; (c) editando un parámetro y presionando Enter para guardar (borra y escribe la página de Flash).
5. Anotar `BCET` y `WCET` de cada tarea y el máximo de `g_app_runtime_us` de cada escenario, para la Memoria.

Cómo interpretarlo:
- Cada `LET` incluye las interrupciones que lo interrumpen (SysTick, DMA, I2C), por lo que es un valor realista.
- La vuelta cumple RNF-02 si la suma de los `WCET` de los escenarios (a) y (b) es menor a 1000 µs. Es una cota conservadora, porque los máximos no ocurren en el mismo tick.
- `g_app_tick_cnt` debe quedar en 0 o 1: si crece, las vueltas tardan más de 1 ms y se acumulan ticks pendientes.
- En (c) el guardado en Flash ya no borra la página: graba un half-word por tick, por lo que se espera que el `WCET` de `task_system` quede por debajo de 1 ms. El borrado de unos 25 ms ocurre solo al arrancar (compactación) o, con la página llena, en un guardado del `SETUP` (excepción acotada de RNF-02).
- Un `WCET` igual al tiempo que estuvo pausado el depurador, o un `BCET` en 0 de una tarea que sí corre, son artefactos de la pausa: descartarlos y repetir.

### 6.2. Prueba del guardado append-only

El guardado graba un registro completo de 76 bytes en el primer hueco libre de la página `0x0801FC00`, un half-word por tick, sin borrar. La página tiene 13 huecos. Al arrancar, si hay algo grabado además del registro vigente en el hueco 0, se borra la página (unos 22 ms, antes del ejecutivo) y se regraba ese registro en el hueco 0.

1. **Guardar:** entrar a `SETUP`, editar un parámetro de un usuario, volver a la grilla con Cancelar, editar otro usuario y presionar Cancelar en la grilla. Debe aparecer `Guardar cambios?` y, con Enter, el cartel `Config. guardada` y luego `MODO NORMAL` (solo dos carteles). Con Cancelar aparece `Descartado` y los valores de todos los usuarios vuelven a los anteriores.
2. **Sin cambios:** entrar a `SETUP`, abrir un usuario y volver a la grilla con Cancelar; luego Cancelar en la grilla. Debe salir directo a `NORMAL` (cartel `MODO NORMAL`), sin preguntar y sin guardar nada.
3. **Tiempos:** repetir el escenario (c) de la sección 6.1. El `WCET` de `task_system` debe quedar por debajo de 1 ms durante todo el guardado (unos 40 ticks).
4. **Reinicio:** reiniciar la placa y verificar que el valor guardado se conserva y que el perfil activo es el mismo.
5. **Compactación:** guardar dos o tres veces y reiniciar: el primer arranque borra la página (se nota una demora de unos 22 ms antes de que aparezca la pantalla) y conserva el último valor. Un arranque siguiente sin guardados intermedios no borra.
6. **Página llena:** tras un arranque caben 12 guardados. El guardado 13 de la misma sesión borra la página (unos 25 ms de `WCET`, solo en `SETUP`) y graba en el hueco 0.

Antecedente (19/11/2026): con el guardado anterior (borrar y grabar en cada cambio) el `WCET` de `task_system` era de 24 938 µs, y con `HAL_FLASHEx_Erase_IT()` de 22 604 µs: el borrado por interrupción no evita detener al CPU en el F103, que tiene un solo banco de Flash y ejecuta el código desde la misma Flash.

### 6.3. Prueba del LM35

**Conexión** (módulo del kit o LM35 suelto, libro guía pp. 89 a 93): `+Vs` a 5 V, `GND` a GND y `Vout` a `PA0` (conector Arduino `A0`). El LM35 necesita al menos 4 V, por eso va a 5 V. Su salida llega a 1,5 V a 150 °C, dentro del rango del ADC (3,3 V), así que no hace falta acondicionarla. La resistencia de pull-down de 10 kΩ de `PA0` a GND sirve para que el sensor desconectado lea 0 V y se detecte como falla: es recomendable pero no imprescindible para esta primera prueba. Conviene medir antes con un multímetro que `Vout` ronde los 0,2 a 0,3 V a temperatura ambiente (10 mV/°C).

La conversión sigue la fórmula (1) del libro: `Temperatura [°C] = lectura × 3,3 V / 0,01 V/°C`. Con 10 mV/°C, los milivoltios coinciden con las décimas de grado, por lo que el firmware calcula `raw × 3300 / 4095` (promedio de 10 lecturas cada 100 ms).

1. **Sin el sensor:** con el LM35 desconectado y el pull-down montado, la pantalla muestra `T:--.-C` a los 300 ms (3 ventanas inválidas). Sin pull-down la entrada flota y puede mostrar cualquier valor.
2. **Con el sensor:** al conectarlo aparece la temperatura ambiente después de unas 3 ventanas (300 ms).
3. **Respuesta:** sujetar el sensor con los dedos debe subir la lectura a unos 30 a 32 °C (el libro, p. 93); al soltarlo vuelve a bajar.
4. **Calibración:** comparar con un termómetro patrón o con `Vout` medido con el multímetro (`T = Vout [mV] / 10`). Si la diferencia crece con la temperatura, revisar `LM35_VREF_MV` (3300 es el valor nominal de la NUCLEO).
5. **Modo SETUP:** al entrar a `SETUP` la temperatura no se actualiza; al volver a `NORMAL` se retoma.
6. **Falla:** desconectar el sensor con la placa encendida debe mostrar `T:--.-C` a los 300 ms, y al reconectarlo debe volver a la lectura después de otras 3 ventanas válidas. Con el sensor desconectado el sistema pasa directo a `FALLA` (pantalla `!!! FALLA !!!` y `TEMP`, rojo y buzzer con doble pulso), sin una alarma de temperatura baja antes (filtro de saltos).

### 6.4. Prueba del gas sin el MQ-2, con un potenciómetro

Si no se tiene el sensor, se simula su salida con un potenciómetro de 10 kΩ.

**Conexión:** un extremo a 3,3 V, el otro a GND y el cursor a `PA1` (conector Arduino `A1`). No usar 5 V: `PA1` admite 3,3 V como máximo. Con 3,3 V en `PA1` la lectura es 4095, que equivale al 100 % (con el divisor de 2/3 del MQ-2 real corresponde a 5 V en `AO`).

1. **Porcentaje:** en la pantalla `NORMAL`, `G:xx%` sigue al potenciómetro: con el cursor a GND, 0 %; al medio, unos 50 %; a 3,3 V, 100 %. Sin lectura válida muestra `G:--%`.
2. **Precalentamiento:** durante los primeros 30 s (`GAS_WARMUP_MS` en `board.h`, provisorio) el porcentaje se muestra pero no se evalúa la alarma. Pasa también si se está en `SETUP`.
3. **Umbral:** en `SETUP`, configurar `Gas max` (por ejemplo, 45 %) e `Gas hist.` (por ejemplo, 5 %). Pasado el precalentamiento, subir el potenciómetro por encima de 45 %: el estado pasa a `HIGH` y se genera `EV_SYS_GAS_HIGH`. Bajarlo: vuelve a `OK` recién por debajo de 40 % (45 % menos la histéresis).
4. **Eventos y valores:** la pantalla muestra el porcentaje y la alarma; los valores crudos se pueden ver con el depurador.
5. **Falla:** `GAS_MIN_RAW` está en 40 (1 %): al llevar el cursor a GND, a los 300 ms pasa a `FALLA`, y al subirlo se recupera tras 3 ventanas válidas. Con 0 no se controla.

### 6.5. Prueba del Bluetooth con el HM-10

**Conexión** (libro guía, tabla 10.1): `VCC` del HM-10 a 3,3 V, `GND` a GND, `TXD` del HM-10 a `PA10` (`USART1_RX`) y `RXD` del HM-10 a `PA9` (`USART1_TX`). Los pines de TX y RX se cruzan. El módulo se inicializa solo al encender, sin comandos AT.

**Proyecto:** la tarea necesita la interrupción de la `USART1`. En el `.ioc`, *Pinout & Configuration → System Core → NVIC* debe estar tildado `USART1 global interrupt` (ya está en el `.ioc` del repositorio). Si se regenera el código, `usart.c` y `stm32f1xx_it.c` deben quedar con `HAL_NVIC_EnableIRQ(USART1_IRQn)` y `USART1_IRQHandler()`.

**Aplicación en el teléfono:** una terminal BLE, por ejemplo *Serial Bluetooth Terminal* (Android) o *LightBlue* (iOS). Como indica el libro, configurar `CR+LF` en el fin de línea de recepción y `None` en el de envío. Buscar y conectar el módulo (aparece como `HMSoft` o `BT05`).

1. **Telemetría:** en `NORMAL`, cada 1 s llega `$STAT,P1,T:26.5C,G:12,MOV:OK,ST:NORM`. Con el cursor del potenciómetro del gas cambia `G:`.
2. **Alarma:** pasado el precalentamiento, subir el gas por encima de `Gas max` (o calentar el LM35 por encima de `Temp. max`). Llega una trama `$ALRM,P1,TYPE:GAS,G:55,ST:CRIT` (o `TYPE:TEMP`) y la telemetría pasa a `ST:ALRM`. La alarma de temperatura baja es `TYPE:TEMP_LOW`.
3. **Falla:** desconectar el LM35: pasa a `FALLA` y llega `$FALL,P1,SRC:TEMP` enseguida y luego cada 1 s.
4. **Silencio:** en `INICIO` y en `SETUP` no llega nada.
5. **Comando:** enviar la letra `b` desde la aplicación: en `NORMAL` responde una trama `$STAT` al instante. Cualquier otra letra se ignora.
6. **Sin conexión:** con el teléfono desconectado el firmware sigue igual (las alarmas locales no dependen del enlace). Verificar que no crezca el `WCET`: mirar `task_dta_list` en *Live Expressions*.
7. **Tiempos:** anotar el `WCET` de `task_ble` en `task_dta_list[]` (debe ser de decenas de µs) y la suma de los `WCET` de la vuelta.

### 6.6. Prueba del MPU-6500 y de la inmovilidad

**Chip:** el módulo GY-521 usado trae un MPU-6500 (`WHO_AM_I` = `0x70`); el firmware acepta solo ese valor.

**Sin el módulo:** `WHO_AM_I` no contesta, el sistema declara la falla del MPU-6500 y, al terminar el arranque (`INICIO`), pasa a `FALLA` con `MPU` en pantalla y envía `$FALL,P1,SRC:MPU`. Eso no deja probar el Setup ni el resto: el módulo tiene que estar conectado.

**Conexión**: el módulo va en el lado de 3,3 V del conversor de nivel del bus I2C: `SCL` a `PB8` y `SDA` a `PB9` por los canales `LV`, `GND` común, `VCC` por el regulador del módulo y `AD0` a GND (dirección `0x68`). Antes de conectar, medir las pull-ups equivalentes y comprobar con el multímetro que `SCL` y `SDA` lean unos 3,3 V del lado `LV`.

1. **Arranque:** con el módulo conectado, el arranque termina en `NORMAL` sin pasar a `FALLA`. En *Live Expressions*, `motion_sensor` informa `MOT_MOVING` o `MOT_STILL` (0 y 1; 2 es falla).
2. **Falla:** desconectar `SDA` o el módulo con la placa encendida: a los pocos segundos pasa a `FALLA` con `MPU`, llega `$FALL,P1,SRC:MPU` y, al reconectarlo, se recupera tras unas muestras buenas.
3. **Quieto:** con la placa apoyada y sin tocarla, a los 30 s (tiempo de inmovilidad del perfil) aparece `MOV:PREALARMA 15` en la línea 2, con la cuenta regresiva de los segundos que faltan para la emergencia, el LED rojo y el buzzer titilan (500 ms) y el verde se apaga. Por Bluetooth llega `$PREA,P1,TYPE:MOV,T:15`.
4. **Un movimiento no cancela la prealarma:** mover la placa durante la prealarma no cambia nada. Solo el botón Cancelar la cancela: envía `$CANC`, y si sigue quieta, a los 30 s la secuencia vuelve a empezar.
5. **Emergencia:** si no se cancela, a los 15 s más aparece `MOV:EMERGENCIA`, el rojo y el buzzer quedan fijos y llega `$ALRM,P1,TYPE:MOV,ST:CRIT`.
6. **Termina la emergencia:** moviendo la placa **no** termina. Solo con el botón Cancelar: vuelve la pantalla normal, llega `$CANC` y, si sigue quieta, vuelve a contar.
7. **Setup:** con una prealarma o una emergencia, Enter no abre el Setup. En `SETUP` no se cuenta la inmovilidad: al salir se empieza de nuevo.
8. **Con otra alarma:** con el gas por encima de `Gas max` y una prealarma, el rojo y el buzzer quedan fijos (siguen a la alarma ambiental) y la pantalla muestra `G:ALTA` y `MOV:PREALARMA`.
9. **Umbrales:** llevar el dispositivo puesto o en la mano y probar caminar, agacharse, girar y estar quieto. Si hay falsos positivos o no detecta un movimiento suave, ajustar `MOTION_ACCEL_THR` y `MOTION_HOLD_SAMPLES` en `board.h`.
10. **Tiempos:** los `WCET` de `task_sensor` y `task_system` en `task_dta_list[]`, y `g_task_system_mov` (0 = movimiento, 1 = quieto, 2 = prealarma, 3 = emergencia).

Para acelerar la prueba se pueden bajar `Inmovilidad` y `Prealarma` del perfil desde el Setup (el mínimo es de 10 s y de 5 s).

## 7. Antes del montaje final

- `LOGGER_CONFIG_USE_SEMIHOSTING` en 0 (`logger.h`): con 1 la placa se detiene si no hay un depurador conectado.
- Decidir `APP_SLEEP_ENABLE` y medir el consumo con y sin bajo consumo.
- Quitar `HAL_DBGMCU_EnableDBGSleepMode()` (`app.c`) antes de medir el consumo y cortar la alimentación después de grabar.
