/*
 * Copyright (c) 2026 Juan Manuel Cruz <jcruz@fi.uba.ar>.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * 3. Neither the name of the copyright holder nor the names of its
 *    contributors may be used to endorse or promote products derived from
 *    this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,
 * STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING
 * IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *
 * @author : Juan Manuel Cruz <jcruz@fi.uba.ar> <jcruz@frba.utn.edu.ar>
 *
 * board.h - Pines, direcciones, canales y tiempos del prototipo.
 *
 * Los *_Pin y *_GPIO_Port los genera CubeMX en main.h con los nombres (User Label)
 * que tienen los pines en el .ioc.
 */

#ifndef BOARD_H_
#define BOARD_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/

#include "main.h"

/********************** macros ***********************************************/

#define ZERO                    (0)

/* Pulsadores: Enter (PC1), Cancelar (PC0) y el SW del joystick (PB10) llevan el circuito de B1,
 * con pull-up externa y filtro RC. Los tres se activan en bajo y no usan la pull interna. */
#define BTN_ENTER_PRESSED       GPIO_PIN_RESET
#define BTN_ENTER_HOVER         GPIO_PIN_SET
#define BTN_ESC_PRESSED         GPIO_PIN_RESET
#define BTN_ESC_HOVER           GPIO_PIN_SET
#define BTN_JOY_SW_PRESSED      GPIO_PIN_RESET
#define BTN_JOY_SW_HOVER        GPIO_PIN_SET

#define BTN_ENTER_PIN           BTN_ENTER_Pin           /* PC1  */
#define BTN_ENTER_PORT          BTN_ENTER_GPIO_Port
#define BTN_ESC_PIN             BTN_ESC_Pin             /* PC0  */
#define BTN_ESC_PORT            BTN_ESC_GPIO_Port
#define BTN_JOY_SW_PIN          JOY_SW_Pin              /* PB10 */
#define BTN_JOY_SW_PORT         JOY_SW_GPIO_Port

/* LEDs */
#define LED_GREEN_PIN           LED_GREEN_Pin           /* PB4  */
#define LED_GREEN_PORT          LED_GREEN_GPIO_Port
#define LED_RED_PIN             LED_RED_Pin             /* PB5  */
#define LED_RED_PORT            LED_RED_GPIO_Port
#define LED_ON                  GPIO_PIN_SET
#define LED_OFF                 GPIO_PIN_RESET

/* Buzzer pasivo en PA6 (TIM3_CH1): suena con un PWM de 2,5 kHz al 50 %. El timer se configura
 * en el .ioc: prescaler 63 (1 MHz), período 399 y pulso 200. */
#define BUZZER_CHANNEL          TIM_CHANNEL_1

/* Dispositivos I2C (direcciones de 7 bits) */
#define LCD_I2C_ADDR            (0x27)                  /* algunos adaptadores vienen en 0x3F */
#define MPU_I2C_ADDR            (0x68)

/* Orden de los canales en la exploración del ADC1 */
#define ADC_CH_TEMP             (0u)                    /* PA0, ADC1_IN0 */
#define ADC_CH_GAS              (1u)                    /* PA1, ADC1_IN1 */
#define ADC_CH_JOY_X            (2u)                    /* PA4, ADC1_IN4 */
#define ADC_CH_JOY_Y            (3u)                    /* PB0, ADC1_IN8 */
#define ADC_CH_QTY              (4u)
#define ADC_WIN_SAMPLES         (10u)                   /* exploraciones por ventana */

/* Tiempos en milisegundos (un tick = 1 ms) */
#define BTN_DEBOUNCE_MS         (20ul)
#define SCREEN_REFRESH_MS       (100ul)                 /* cada cuánto task_system vuelve a armar el texto de la pantalla */
#define I2C_TIMEOUT_MS          (5ul)

/* Joystick: zona muerta */
#define JOY_SAMPLE_MS           (10ul)
#define JOY_LOW_RAW            (1500u)
#define JOY_HIGH_RAW            (2600u)

/* LM35: 10 mV/°C */
#define LM35_VREF_MV            (3300)                  /* VDDA de la NUCLEO, en mV */
#define LM35_MIN_X10            (20)                    /* 2,0 °C: lo mínimo que mide el LM35 así conectado */
#define LM35_MAX_X10            (1500)                  /* 150,0 °C: lo máximo que mide el LM35 */
#define LM35_MAX_JUMP_X10       (50)                    /* 5,0 °C: salto máximo creíble en 100 ms */

/* MQ-2: la salida AO llega con un divisor de 2/3, así que 5 V se leen como 4095 */
#define GAS_WARMUP_MS           (30000ul)               /* precalentamiento: no hay alarmas de gas */
#define GAS_MIN_RAW             (40u)                    /* por debajo, el sensor está desconectado; 0 = no se controla */

/* Movimiento. Sin el MPU-6500 conectado el sistema pasa a FALLA después del arranque, porque
 * no contesta el WHO_AM_I. */
#define MPU_PERIOD_MS           (50ul)                  /* una lectura cada 50 ms */
#define MPU_RETRY_MS            (1000ul)                /* reintento después de un error */
#define MPU_WHO_AM_I            (0x70u)                 /* el GY-521 del equipo trae un MPU-6500 no un MPU-6050 */
#define MOTION_ACCEL_THR        (1638)                  /* suma de la variación de los 3 ejes: 0,1 g con +-2 g */
#define MOTION_HOLD_SAMPLES     (10u)                   /* muestras quietas para decir que no se mueve (0,5 s) */
#define MOTION_RECOVER_SAMPLES  (3u)                    /* muestras buenas seguidas para salir de la falla */

/* Bluetooth: HM-10 en la USART1 (PA9 y PA10) a 9600 bps */
#define BLE_STAT_PERIOD_MS      (1000ul)                /* telemetría y tramas de falla cada 1 s */
#define BLE_TX_GAP_MS           (10ul)                  /* pausa entre tramas para que la app llegue a leerlas (libro, ej. 10.2) */
#define BLE_TX_TIMEOUT_MS       (200ul)                 /* si un envío no termina en este tiempo, se cancela */
#define BLE_QUEUE_QTY           (6u)                    /* tramas que pueden esperar en la cola */
#define BLE_FRAME_MAX           (64u)                   /* largo máximo de una trama, con el fin de línea y el \0 */
#define BLE_CMD_STATUS          ('b')                   /* comando del celular que pide el estado (libro, tabla 10.3) */

/* Bajo consumo: 1 duerme la CPU con __WFI() al terminar cada vuelta */
#define APP_SLEEP_ENABLE        (0)

/********************** typedef **********************************************/

/********************** external data declaration ****************************/

/********************** external functions declaration ***********************/

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* BOARD_H_ */

/********************** end of file ******************************************/
