/*
 * Copyright (c) 2026 Juan Manuel Cruz <jcruz@fi.uba.ar> <jcruz@frba.utn.edu.ar>.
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
 * task_system.c - El cerebro del sistema: procesa los eventos de las demás tareas.
 *
 * Maneja los modos INICIO, NORMAL, SETUP y FALLA, las alarmas de temperatura y de gas,
 * la inmovilidad (prealarma y emergencia), el menú de configuración y el guardado de los
 * perfiles. También decide qué se ve en el LCD y qué patrón llevan los LEDs y el buzzer.
 */

/********************** inclusions *******************************************/

/* Standard includes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Project includes */
#include "main.h"

/* Demo includes */
#include "logger.h"

/* Application & Tasks includes */
#include "board.h"
#include "profile.h"
#include "temp_sensor.h"
#include "gas_sensor.h"
#include "motion_sensor.h"
#include "task_system.h"
#include "task_system_attribute.h"
#include "task_system_interface.h"
#include "task_system_nvm.h"
#include "task_ble_attribute.h"
#include "task_ble_interface.h"
#include "task_display_attribute.h"
#include "task_display_interface.h"
#include "task_actuator_interface.h"

/* El LCD tiene 16 columnas: snprintf recorta a propósito lo que no entra */
#pragma GCC diagnostic ignored "-Wformat-truncation"

/********************** macros and definitions *******************************/

#define MESSAGE_TIME_MS     (1000ul)    /* cuánto se ve un aviso en la línea 2 */
#define BANNER_TIME_MS      (1000ul)    /* cuánto se ve el nombre del modo al cambiar de modo */
#define ITEM_ACTIVATE       ((uint8_t)PARAM_COUNT)          /* última opción de la lista */
#define ITEMS_QTY           ((uint8_t)(PARAM_COUNT + 1u))   /* 7 parámetros y activar perfil */

/********************** internal data declaration ****************************/

/********************** internal functions declaration ***********************/

// Estado de los sensores: qué alarmas hay y qué sensores están en falla
static bool task_system_alarm_active(void);
static bool task_system_fault_temp(void);
static bool task_system_fault_gas(void);
static bool task_system_fault_mpu(void);

// Lecturas: procesar lo que publicó task_sensor
static void task_system_process_sensors(const sensor_data_t *data);
static void task_system_motion_gate(void);

// Inmovilidad del operario: tiempos, estados y cancelación
static uint32_t task_system_mov_ms(profile_param_t param);
static void task_system_update_motion(void);
static uint32_t task_system_prealarm_secs(void);
static void task_system_cancel_motion(void);

// Modos y menú: cambios de modo, Setup y perfil activo
static void task_system_mode_statechart(void);
static void task_system_normal_statechart(task_system_dta_t *p_task_system_dta);
static void task_system_setup_statechart(task_system_dta_t *p_task_system_dta);
static void task_system_enter_setup(void);
static void task_system_exit_setup(void);
static void task_system_apply_profile(void);

// Salidas: LED y buzzer, y tramas del Bluetooth
static void task_system_update_indication(void);
static void task_system_put_ble(task_ble_ev_t event, uint16_t arg);
static void task_system_update_ble(void);

// Pantalla: avisos, carteles y texto de cada modo
static void task_system_show_message(const char *text);
static void task_system_show_banner(const char *text);
static void task_system_render(void);
static void task_system_render_normal(char *line1, char *line2);
static void task_system_render_init(char *line1, char *line2);
static void task_system_render_alarm(char *line1, char *line2);
static void task_system_render_fault(char *line1, char *line2);
static void task_system_render_setup(char *line1, char *line2);

/********************** internal data definition *****************************/

static const char * const param_name[PARAM_COUNT] = {
  "Temp. max",
  "Temp. min",
  "Temp. hist.",
  "Gas max",
  "Gas hist.",
  "Inmovilidad",
  "Prealarma"
};

static const char * const param_unit[PARAM_COUNT] = {
  "C", "C", "C", "%", "%", "s", "s"
};

/* Carteles armados de antemano: cada uno ya está centrado y ocupa las 16 columnas, así se mandan
 * al LCD tal cual, sin printf. Cada texto tiene que medir justo 16 caracteres (las pruebas en la
 * PC revisan cada pantalla). */
static const char banner_setup[]   = "   MODO SETUP   ";
static const char banner_normal[]  = "  MODO NORMAL   ";
static const char banner_discard[] = "   Descartado   ";
static const char banner_saved[]   = "Config. guardada";
static const char banner_error[]   = " Error de Flash ";
static const char line_blank[]     = "                ";
static const char fault_line1[]    = "!!! FALLA !!!   ";
static const char init_line1[]     = "   Iniciando... ";

/* Avisos de la línea 2 y pantalla de confirmación: también son texto fijo */
static const char msg_activated[]  = "Perfil activado ";
static const char msg_changed[]    = "Valor cambiado  ";
static const char msg_range[]      = "Rango invalido  ";
static const char ask_line1[]      = "Guardar cambios?";
static const char ask_line2[]      = "Ent:Si  Esc:No  ";

static const char *message_text;
static uint32_t message_tick;
static const char *banner_text;      /* cartel en pantalla: uno de los de arriba */
static uint32_t banner_tick;
static bool exit_pending;            /* sale de SETUP cuando termina el cartel */
static bool save_wait;               /* espera que termine el guardado para mostrar cómo salió */
static task_actuator_ev_t ind_green;  /* patrón pedido al LED verde */
static task_actuator_ev_t ind_red;    /* patrón pedido al LED rojo y al buzzer */
/* Lecturas de sensor_data que ya se procesaron */
static uint32_t seen_adc;
static uint32_t seen_mpu;
static uint32_t seen_mpu_error;
static bool motion_measuring;       /* verdadero mientras se mide el movimiento (NORMAL y FALLA) */
/* Último estado que se le avisó a task_ble */
static temp_status_t ble_last_temp;
static gas_status_t ble_last_gas;
static task_system_mode_t ble_last_mode;
static uint32_t ble_period_tick;    /* ms desde la última telemetría o trama de falla */
static uint32_t mov_tick;       /* ms que faltan para el próximo paso de la inmovilidad */
static uint32_t screen_tick;    /* ms desde la última vez que se armó el texto de la pantalla */

/********************** external data declaration ****************************/

task_system_dta_t task_system_dta_list[SYSTEM_MODE_QTY];
system_setup_dta_t menu_data;
volatile task_system_mode_t g_task_system_mode;
volatile task_system_mov_st_t g_task_system_mov;

/********************** internal functions definition ************************/

/* Verdadero si hay una alarma o una prealarma: con eso el Setup no se abre */
static bool task_system_alarm_active(void)
{
  if ((TEMP_HIGH == temp_sensor_get_status()) || (TEMP_LOW == temp_sensor_get_status()))
  {
    return true;
  }
  if (GAS_HIGH == gas_sensor_get_status())
  {
    return true;
  }
  return (ST_MOV_PREALARM == g_task_system_mov) || (ST_MOV_EMERGENCY == g_task_system_mov);
}

/* Segundos de un parámetro del perfil activo, en ms */
static uint32_t task_system_mov_ms(profile_param_t param)
{
  int16_t value = profile_get_param(profile_get_active(), param);
  uint32_t seconds = 0;

  if (0 < value)
  {
    seconds = (uint32_t)value;
  }
  return seconds * 1000ul;
}

/* Inmovilidad: solo en NORMAL y con los tiempos del perfil activo. Si el operario está quieto todo
 * el tiempo de inmovilidad, arranca la prealarma; si termina la prealarma, es emergencia. Moverse no
 * corta ni la prealarma ni la emergencia: las dos se cortan solo con el botón Cancelar */
static void task_system_update_motion(void)
{
  task_system_mov_ev_t event;
  motion_status_t motion = motion_sensor_get_status();

  if (NORMAL != g_task_system_mode)
  {
    g_task_system_mov = ST_MOV_MOVING;      // Fuera de NORMAL no se mide: al volver empieza de cero
    return;
  }

  // Calcular el evento según lo que dice el MPU
  if (MOT_STILL == motion)
  {
    event = EV_MOV_STILL;
  }
  else if (MOT_FAULT == motion)
  {
    event = EV_MOV_FAULT;
  }
  else
  {
    event = EV_MOV_MOVING;
  }

  switch (g_task_system_mov)
  {
    case ST_MOV_MOVING:
      if (EV_MOV_STILL == event)
      {
        g_task_system_mov = ST_MOV_STILL;
        mov_tick = task_system_mov_ms(PARAM_IMMOBILITY_SEC);
      }
      break;

    case ST_MOV_STILL:
      if (EV_MOV_MOVING == event)
      {
        g_task_system_mov = ST_MOV_MOVING;
      }
      else if (0ul < mov_tick)
      {
        mov_tick--;
      }
      else
      {
        g_task_system_mov = ST_MOV_PREALARM;
        mov_tick = task_system_mov_ms(PARAM_PREALARM_SEC);
        task_system_put_ble(EV_BLE_PREA, (uint16_t)profile_get_param(profile_get_active(), PARAM_PREALARM_SEC));
      }
      break;

    case ST_MOV_PREALARM:
      if (0ul < mov_tick)
      {
        mov_tick--;
      }
      else
      {
        g_task_system_mov = ST_MOV_EMERGENCY;
        task_system_put_ble(EV_BLE_ALRM_MOV, 0);
      }
      break;

    case ST_MOV_EMERGENCY:
      // Seguir en emergencia: solo la termina el botón Cancelar
      break;

    default:
      g_task_system_mov = ST_MOV_MOVING;
      break;
  }
}

/* Segundos que faltan para la emergencia, redondeados para arriba. 0 si no hay prealarma */
static uint32_t task_system_prealarm_secs(void)
{
  if (ST_MOV_PREALARM != g_task_system_mov)
  {
    return 0;
  }
  return (uint32_t)((mov_tick + 999ul) / 1000ul);
}

/* El botón Cancelar corta la prealarma y la emergencia: manda $CANC y el conteo arranca de nuevo. Si
 * el operario sigue quieto, todo vuelve a empezar. No toca las alarmas de gas ni de temperatura */
static void task_system_cancel_motion(void)
{
  if ((ST_MOV_PREALARM == g_task_system_mov) || (ST_MOV_EMERGENCY == g_task_system_mov))
  {
    task_system_put_ble(EV_BLE_CANC, 0);
    g_task_system_mov = ST_MOV_STILL;
    mov_tick = task_system_mov_ms(PARAM_IMMOBILITY_SEC);
  }
}

/* Elige el patrón de los LEDs y del buzzer según el modo y los sensores. Solo le avisa a
 * task_actuator cuando el patrón cambia. */
static void task_system_update_indication(void)
{
  task_actuator_ev_t green;
  task_actuator_ev_t red;

  if ((SETUP == g_task_system_mode) || (INICIO == g_task_system_mode))
  {
    // Titilar el verde en SETUP e INICIO, sin alertas
    green = EV_ACT_BLINK;
    red = EV_ACT_OFF;
  }
  else if (NORMAL == g_task_system_mode)
  {
    if ((TEMP_HIGH == temp_sensor_get_status()) || (TEMP_LOW == temp_sensor_get_status()) ||
        (GAS_HIGH == gas_sensor_get_status()) || (ST_MOV_EMERGENCY == g_task_system_mov))
    {
      // Alarma crítica: rojo fijo y buzzer continuo (la prealarma no cambia el patrón)
      green = EV_ACT_OFF;
      red = EV_ACT_ON;
    }
    else if (ST_MOV_PREALARM == g_task_system_mov)
    {
      green = EV_ACT_OFF;
      red = EV_ACT_BLINK;
    }
    else
    {
      green = EV_ACT_ON;
      red = EV_ACT_OFF;
    }
  }
  else
  {
    green = EV_ACT_OFF;
    red = EV_ACT_DOUBLE;
  }

  if (green != ind_green)
  {
    ind_green = green;
    put_event_task_actuator(green, ID_LED_GREEN);
  }
  if (red != ind_red)
  {
    ind_red = red;
    put_event_task_actuator(red, ID_LED_RED);
    put_event_task_actuator(red, ID_BUZZER);
  }
}

/* Sensores en falla: se lee el estado de cada uno, que no se pierde aunque haya un cartel en pantalla */
static bool task_system_fault_temp(void)
{
  return (TEMP_FAULT == temp_sensor_get_status());
}

static bool task_system_fault_gas(void)
{
  return (GAS_FAULT == gas_sensor_get_status());
}

static bool task_system_fault_mpu(void)
{
  return (MOT_FAULT == motion_sensor_get_status());
}

/* Pantalla FALLA: cada sensor roto ocupa siempre el mismo lugar de la línea 2 */
static void task_system_render_fault(char *line1, char *line2)
{
  (void)memcpy(line1, fault_line1, DSP_COLUMNS + 1u);
  (void)memcpy(line2, line_blank, DSP_COLUMNS + 1u);
  if (task_system_fault_temp())
  {
    (void)memcpy(&line2[0], "TEMP", 4);
  }
  if (task_system_fault_gas())
  {
    (void)memcpy(&line2[5], "GAS", 3);
  }
  if (task_system_fault_mpu())
  {
    (void)memcpy(&line2[9], "MPU", 3);
  }
}

/* Máquina de los modos. INICIO: el MQ-2 se calienta, no se mide y los botones no hacen nada; al terminar
 * pasa a NORMAL. Cualquier falla lleva de NORMAL a FALLA, que le gana a todo, y se sale de FALLA solo
 * cuando se recuperan todos los sensores. El paso de NORMAL a SETUP y de SETUP a NORMAL lo hacen los
 * botones (task_system_normal_statechart y task_system_setup_statechart). */
static void task_system_mode_statechart(void)
{
  task_system_mode_ev_t event;

  // Calcular el evento según lo que dicen los sensores para el modo vigente
  if (INICIO == g_task_system_mode)
  {
    if (GAS_WARMUP != gas_sensor_get_status())
    {
      event = EV_MODE_WARMUP_DONE;
    }
    else
    {
      event = EV_MODE_NONE;
    }
  }
  else if (task_system_fault_temp() || task_system_fault_gas() || task_system_fault_mpu())
  {
    event = EV_MODE_FAULT;
  }
  else
  {
    event = EV_MODE_RECOVER;
  }

  switch (g_task_system_mode)
  {
    case INICIO:
      if (EV_MODE_WARMUP_DONE == event)
      {
        task_system_set_mode(NORMAL);
        task_system_dta_list[NORMAL].state = ST_SYS_RUN;
        task_system_dta_list[NORMAL].flag = false;
        task_system_show_banner(banner_normal);
      }
      break;

    case NORMAL:
      if (EV_MODE_FAULT == event)
      {
        task_system_set_mode(FALLA);
        task_system_dta_list[FALLA].state = ST_SYS_FAULT;
        task_system_dta_list[FALLA].flag = false;
        message_tick = 0;
        banner_tick = 0;
      }
      break;

    case FALLA:
      if (EV_MODE_RECOVER == event)
      {
        task_system_set_mode(NORMAL);
        task_system_dta_list[NORMAL].state = ST_SYS_RUN;
        task_system_dta_list[NORMAL].flag = false;
        task_system_show_banner(banner_normal);
      }
      break;

    default:
      break;        // SETUP: no se miden los sensores
  }
}

/* Pantalla INICIO: texto fijo y los segundos que faltan */
static void task_system_render_init(char *line1, char *line2)
{
  (void)memcpy(line1, init_line1, DSP_COLUMNS + 1u);
  (void)snprintf(line2, DSP_COLUMNS + 1u, "Espere %u seg.", (unsigned int)gas_sensor_warmup_seconds());
}

/* Pantalla de alarmas: solo las que están activas, sin valores. La línea 1 es para la temperatura
 * y el gas, y la línea 2 para el movimiento */
static void task_system_render_alarm(char *line1, char *line2)
{
  (void)memcpy(line1, line_blank, DSP_COLUMNS + 1u);
  (void)memcpy(line2, line_blank, DSP_COLUMNS + 1u);
  if (TEMP_HIGH == temp_sensor_get_status())
  {
    (void)memcpy(&line1[0], "T:ALTA", 6);
  }
  else if (TEMP_LOW == temp_sensor_get_status())
  {
    (void)memcpy(&line1[0], "T:BAJA", 6);
  }
  if (GAS_HIGH == gas_sensor_get_status())
  {
    (void)memcpy(&line1[8], "G:ALTA", 6);
  }
  if (ST_MOV_PREALARM == g_task_system_mov)
  {
    // Mostrar la cuenta regresiva de la prealarma en las columnas 14 y 15
    (void)snprintf(line2, DSP_COLUMNS + 1u, "MOV:PREALARMA %2u", (unsigned int)task_system_prealarm_secs());
  }
  else if (ST_MOV_EMERGENCY == g_task_system_mov)
  {
    (void)memcpy(&line2[0], "MOV:EMERGENCIA", 14);
  }
}

/* Procesa las lecturas que publicó task_sensor. Se hace siempre, aunque haya un cartel en pantalla o se
 * esté guardando: las lecturas no se descartan. Según el modo, se usan o solo se cuentan. */
static void task_system_process_sensors(const sensor_data_t *data)
{
  bool measuring = (NORMAL == g_task_system_mode) || (FALLA == g_task_system_mode);

  if (NULL == data)
  {
    return;
  }

  if (data->adc_count != seen_adc)
  {
    seen_adc = data->adc_count;
    if (measuring)
    {
      temp_sensor_update(data->temp_raw);
      gas_sensor_update(data->gas_raw);
    }
    else
    {
      // Contar el precalentamiento del MQ-2 aunque no se mida
      gas_sensor_warmup_window();
      temp_sensor_forget_reference();
    }
  }

  if (data->mpu_count != seen_mpu)
  {
    seen_mpu = data->mpu_count;
    if (measuring)
    {
      motion_sensor_update(data->mpu);
    }
  }

  if (data->mpu_error_count != seen_mpu_error)
  {
    seen_mpu_error = data->mpu_error_count;
    motion_sensor_report_error();
  }
}

/* Al empezar a medir el movimiento, por ejemplo al salir del SETUP, el rato sin medir no cuenta */
static void task_system_motion_gate(void)
{
  bool measuring = (NORMAL == g_task_system_mode) || (FALLA == g_task_system_mode);

  if (measuring && !motion_measuring)
  {
    motion_sensor_calibrate();
  }
  motion_measuring = measuring;
}

/* Le pide una trama a task_ble junto con los datos que lleva: perfil, temperatura, gas, inmovilidad y
 * si hay una alarma. task_ble no consulta ningún módulo, solo escribe lo que recibe. */
static void task_system_put_ble(task_ble_ev_t event, uint16_t arg)
{
  task_ble_data_t data;

  data.profile = (uint8_t)(profile_get_active() + 1u);
  data.temp_valid = temp_sensor_is_valid();
  data.temp_x10 = temp_sensor_get_celsius_x10();
  data.gas_valid = gas_sensor_is_valid();
  data.gas_pct = gas_sensor_get_percent();
  data.mov = BLE_MOV_OK;
  data.alarm = task_system_alarm_active();
  if (ST_MOV_PREALARM == g_task_system_mov)
  {
    data.mov = BLE_MOV_PREALARM;
    data.alarm = true;
  }
  else if (ST_MOV_EMERGENCY == g_task_system_mov)
  {
    data.mov = BLE_MOV_EMERGENCY;
    data.alarm = true;
  }
  data.arg = arg;
  put_event_task_ble(event, &data);
}

/* Le pide a task_ble las tramas del Bluetooth. En NORMAL: la telemetría cada 1 s y una trama por cada
 * alarma de temperatura o de gas que aparece. En FALLA: un $FALL por cada fuente averiada cada 1 s, la
 * primera enseguida. En INICIO y SETUP no se manda nada. La prealarma, la emergencia y la cancelación
 * las pide la máquina de la inmovilidad cuando ocurren. */
static void task_system_update_ble(void)
{
  task_system_mode_t mode = g_task_system_mode;
  temp_status_t temp_now;
  gas_status_t gas_now;

  if (mode != ble_last_mode)
  {
    ble_last_mode = mode;
    if (FALLA == mode)
    {
      ble_period_tick = BLE_STAT_PERIOD_MS;     // Mandar la primera trama de falla enseguida
    }
    else
    {
      ble_period_tick = 0;
    }
  }

  if (NORMAL == mode)
  {
    temp_now = temp_sensor_get_status();
    if (temp_now != ble_last_temp)
    {
      ble_last_temp = temp_now;
      if (TEMP_HIGH == temp_now)
      {
        task_system_put_ble(EV_BLE_ALRM_TEMP, 0);
      }
      else if (TEMP_LOW == temp_now)
      {
        task_system_put_ble(EV_BLE_ALRM_TEMP_LOW, 0);
      }
    }

    gas_now = gas_sensor_get_status();
    if (gas_now != ble_last_gas)
    {
      ble_last_gas = gas_now;
      if (GAS_HIGH == gas_now)
      {
        task_system_put_ble(EV_BLE_ALRM_GAS, 0);
      }
    }
  }

  if ((NORMAL == mode) || (FALLA == mode))
  {
    ble_period_tick++;
    if (BLE_STAT_PERIOD_MS <= ble_period_tick)
    {
      ble_period_tick = 0;
      if (NORMAL == mode)
      {
        task_system_put_ble(EV_BLE_STAT, 0);
      }
      else
      {
        if (task_system_fault_temp())
        {
          task_system_put_ble(EV_BLE_FALL, BLE_SRC_TEMP);
        }
        if (task_system_fault_gas())
        {
          task_system_put_ble(EV_BLE_FALL, BLE_SRC_GAS);
        }
        if (task_system_fault_mpu())
        {
          task_system_put_ble(EV_BLE_FALL, BLE_SRC_MPU);
        }
      }
    }
  }
}

/* Pasa los umbrales del perfil activo a los sensores */
static void task_system_apply_profile(void)
{
  uint32_t idx = profile_get_active();

  temp_sensor_set_limits((int16_t)(10 * profile_get_param(idx, PARAM_TEMP_MIN)),
                         (int16_t)(10 * profile_get_param(idx, PARAM_TEMP_MAX)),
                         (int16_t)(10 * profile_get_param(idx, PARAM_TEMP_HYST)));
  gas_sensor_set_limits((uint8_t)profile_get_param(idx, PARAM_GAS_MAX),
                        (uint8_t)profile_get_param(idx, PARAM_GAS_HYST));
}

static void task_system_show_message(const char *text)
{
  message_text = text;
  message_tick = MESSAGE_TIME_MS;
}

/* Muestra el nombre del modo un rato; mientras tanto los eventos se ignoran */
static void task_system_show_banner(const char *text)
{
  banner_text = text;
  banner_tick = BANNER_TIME_MS;
}

static void task_system_enter_setup(void)
{
  task_system_set_mode(SETUP);
  task_system_dta_list[SETUP].state = ST_MENU1;
  task_system_dta_list[SETUP].flag = false;
  menu_data.profile_idx = (uint8_t)profile_get_active();
  menu_data.param_idx = 0;
  message_tick = 0;
  task_system_show_banner(banner_setup);
}

static void task_system_exit_setup(void)
{
  // Descartar los cambios sin confirmar al salir
  if (task_system_nvm_is_dirty())
  {
    task_system_nvm_discard();
    task_system_apply_profile();
  }
  task_system_set_mode(NORMAL);
  task_system_dta_list[NORMAL].state = ST_SYS_RUN;
  task_system_dta_list[NORMAL].flag = false;
  message_tick = 0;
  task_system_show_banner(banner_normal);
}

/* Modo NORMAL: Enter abre el SETUP, salvo que haya una alarma */
static void task_system_normal_statechart(task_system_dta_t *p_task_system_dta)
{
  if (!p_task_system_dta->flag)
  {
    return;
  }
  p_task_system_dta->flag = false;

  switch (p_task_system_dta->event)
  {
    case EV_SYS_ENTER:
      if (!task_system_alarm_active())
      {
        task_system_enter_setup();
      }
      break;

    case EV_SYS_ESCAPE:
      task_system_cancel_motion();
      break;

    default:
      break;     // Ignorar el resto de los eventos en NORMAL
  }
}

/* Modo SETUP: grilla de usuarios, lista de parámetros del usuario y edición del valor */
static void task_system_setup_statechart(task_system_dta_t *p_task_system_dta)
{
  const profile_limits_t *p_limits;
  profile_status_t status;
  uint32_t active;
  uint32_t user;

  if (!p_task_system_dta->flag)
  {
    return;
  }
  p_task_system_dta->flag = false;

  active = profile_get_active();
  user = menu_data.profile_idx;

  switch (p_task_system_dta->state)
  {
    case ST_MENU1:
      // Moverse por la grilla 2 x 2: el eje X cambia de columna y el eje Y de fila
      if ((EV_SYS_NEXT == p_task_system_dta->event) || (EV_SYS_PREV == p_task_system_dta->event))
      {
        // Cambiar de columna: 1 <-> 2 y 3 <-> 4
        if (0u == user)
        {
          menu_data.profile_idx = 1;
        }
        else if (1u == user)
        {
          menu_data.profile_idx = 0;
        }
        else if (2u == user)
        {
          menu_data.profile_idx = 3;
        }
        else
        {
          menu_data.profile_idx = 2;
        }
      }
      else if ((EV_SYS_UP == p_task_system_dta->event) || (EV_SYS_DOWN == p_task_system_dta->event))
      {
        // Cambiar de fila: 1 <-> 3 y 2 <-> 4
        if (0u == user)
        {
          menu_data.profile_idx = 2;
        }
        else if (1u == user)
        {
          menu_data.profile_idx = 3;
        }
        else if (2u == user)
        {
          menu_data.profile_idx = 0;
        }
        else
        {
          menu_data.profile_idx = 1;
        }
      }
      else if (EV_SYS_ENTER == p_task_system_dta->event)
      {
        menu_data.param_idx = 0;
        p_task_system_dta->state = ST_MENU2;
      }
      else if (EV_SYS_ESCAPE == p_task_system_dta->event)
      {
        // Salir del Setup: si se cambió algo, preguntar si guardar
        if (task_system_nvm_is_dirty())
        {
          p_task_system_dta->state = ST_SAVE_ASK;
        }
        else
        {
          task_system_exit_setup();
        }
      }
      break;

    case ST_MENU2:
      if (EV_SYS_UP == p_task_system_dta->event)
      {
        menu_data.param_idx = (uint8_t)((menu_data.param_idx + (uint32_t)ITEMS_QTY - 1u) % (uint32_t)ITEMS_QTY);
      }
      else if (EV_SYS_DOWN == p_task_system_dta->event)
      {
        menu_data.param_idx = (uint8_t)((menu_data.param_idx + 1u) % (uint32_t)ITEMS_QTY);
      }
      else if (EV_SYS_ENTER == p_task_system_dta->event)
      {
        if (ITEM_ACTIVATE == menu_data.param_idx)
        {
          // Activar el perfil (queda en RAM hasta guardar al salir del Setup)
          if (user != active)
          {
            (void)profile_set_active(user);
            task_system_apply_profile();
            task_system_show_message(msg_activated);
          }
        }
        else
        {
          // Copiar el valor actual para editarlo sin modificar el perfil
          menu_data.temp_val = profile_get_param(user, (profile_param_t)menu_data.param_idx);
          p_task_system_dta->state = ST_MENU3;
        }
      }
      else if (EV_SYS_ESCAPE == p_task_system_dta->event)
      {
        p_task_system_dta->state = ST_MENU1;      // Volver a la grilla: los cambios quedan en RAM
      }
      break;

    case ST_SAVE_ASK:
      if (EV_SYS_ENTER == p_task_system_dta->event)
      {
        task_system_nvm_request_save();
        save_wait = true;             // Mostrar el resultado cuando termine el guardado
        p_task_system_dta->state = ST_MENU1;
      }
      else if (EV_SYS_ESCAPE == p_task_system_dta->event)
      {
        task_system_nvm_discard();
        task_system_apply_profile();
        task_system_show_banner(banner_discard);
        exit_pending = true;
        p_task_system_dta->state = ST_MENU1;
      }
      break;

    case ST_MENU3:
      p_limits = profile_get_limits((profile_param_t)menu_data.param_idx);

      if (EV_SYS_NEXT == p_task_system_dta->event)
      {
        if ((menu_data.temp_val + p_limits->step) <= p_limits->max)
        {
          menu_data.temp_val = (int16_t)(menu_data.temp_val + p_limits->step);
        }
        else
        {
          // Volver al mínimo si se pasa del máximo
          menu_data.temp_val = p_limits->min;
        }
      }
      else if (EV_SYS_PREV == p_task_system_dta->event)
      {
        if ((menu_data.temp_val - p_limits->step) >= p_limits->min)
        {
          menu_data.temp_val = (int16_t)(menu_data.temp_val - p_limits->step);
        }
        else
        {
          // Saltar al máximo si se pasa del mínimo
          menu_data.temp_val = p_limits->max;
        }
      }
      else if (EV_SYS_ENTER == p_task_system_dta->event)
      {
        if (menu_data.temp_val == profile_get_param(user, (profile_param_t)menu_data.param_idx))
        {
          // Volver a la lista si el valor no cambió
          p_task_system_dta->state = ST_MENU2;
          break;
        }

        status = profile_validate(user, (profile_param_t)menu_data.param_idx, menu_data.temp_val);
        if (PROFILE_OK == status)
        {
          profile_set_param(user, (profile_param_t)menu_data.param_idx, menu_data.temp_val);
          task_system_apply_profile();
          task_system_show_message(msg_changed);
          p_task_system_dta->state = ST_MENU2;
        }
        else
        {
          // Seguir editando si el valor es inválido
          task_system_show_message(msg_range);
        }
      }
      else if (EV_SYS_ESCAPE == p_task_system_dta->event)
      {
        p_task_system_dta->state = ST_MENU2;      // Descartar temp_val y volver a la lista
      }
      break;

    default:
      p_task_system_dta->state = ST_MENU1;
      break;
  }
}

/* Pantalla del modo NORMAL */
static void task_system_render_normal(char *line1, char *line2)
{
  int16_t temp = temp_sensor_get_celsius_x10();
  bool temp_ok = temp_sensor_is_valid();
  bool gas_ok = gas_sensor_is_valid();

  // Mostrar guiones si no hay lectura (todavía no llegó la primera ventana o el sensor falló)
  if (temp_ok && gas_ok)
  {
    (void)snprintf(line1, DSP_COLUMNS + 1u, "T:%d.%dC  G:%u%%", (int)(temp / 10), (int)abs(temp % 10),
                (unsigned int)gas_sensor_get_percent());
  }
  else if (temp_ok)
  {
    (void)snprintf(line1, DSP_COLUMNS + 1u, "T:%d.%dC  G:--%%", (int)(temp / 10), (int)abs(temp % 10));
  }
  else if (gas_ok)
  {
    (void)snprintf(line1, DSP_COLUMNS + 1u, "T:--.-C  G:%u%%", (unsigned int)gas_sensor_get_percent());
  }
  else
  {
    (void)snprintf(line1, DSP_COLUMNS + 1u, "T:--.-C  G:--%%");
  }
  (void)snprintf(line2, DSP_COLUMNS + 1u, "MOV:%-6s USR:%u", "OK", (unsigned int)(profile_get_active() + 1u));
}

/* Pantallas del menú de configuración */
static void task_system_render_setup(char *line1, char *line2)
{
  uint32_t active = profile_get_active();
  const profile_limits_t *p_limits;
  const char *p_text;
  char cursor[USER_PROFILES_QTY];
  char mark[USER_PROFILES_QTY];
  uint32_t i;

  switch (task_system_dta_list[SETUP].state)
  {
    case ST_MENU1:
      // Poner '>' en el usuario elegido y '*' en el perfil activo
      for (i = 0; USER_PROFILES_QTY > i; i++)
      {
        cursor[i] = ' ';
        mark[i] = ' ';
        if (i == menu_data.profile_idx)
        {
          cursor[i] = '>';
        }
        if (i == active)
        {
          mark[i] = '*';
        }
      }
      (void)snprintf(line1, DSP_COLUMNS + 1u, "%cUser1%c %cUser2%c ", cursor[0], mark[0], cursor[1], mark[1]);
      (void)snprintf(line2, DSP_COLUMNS + 1u, "%cUser3%c %cUser4%c ", cursor[2], mark[2], cursor[3], mark[3]);
      break;

    case ST_MENU2:
      if (menu_data.profile_idx == active)
      {
        p_text = " activo";
      }
      else
      {
        p_text = "";
      }
      (void)snprintf(line1, DSP_COLUMNS + 1u, "Usuario %u%s", (unsigned int)(menu_data.profile_idx + 1u), p_text);
      if (ITEM_ACTIVATE == menu_data.param_idx)
      {
        if (menu_data.profile_idx == active)
        {
          p_text = "Ya activo";
        }
        else
        {
          p_text = "Activar";
        }
        (void)snprintf(line2, DSP_COLUMNS + 1u, "%u/%u %s", (unsigned int)(menu_data.param_idx + 1u), (unsigned int)ITEMS_QTY, p_text);
      }
      else
      {
        (void)snprintf(line2, DSP_COLUMNS + 1u, "%u/%u %s", (unsigned int)(menu_data.param_idx + 1u), (unsigned int)ITEMS_QTY,
                    param_name[menu_data.param_idx]);
      }
      break;

    case ST_SAVE_ASK:
      (void)memcpy(line1, ask_line1, DSP_COLUMNS + 1u);
      (void)memcpy(line2, ask_line2, DSP_COLUMNS + 1u);
      break;

    case ST_MENU3:
      p_limits = profile_get_limits((profile_param_t)menu_data.param_idx);
      (void)snprintf(line1, DSP_COLUMNS + 1u, "%s", param_name[menu_data.param_idx]);
      (void)snprintf(line2, DSP_COLUMNS + 1u, "> %d %s [%d-%d]", (int)menu_data.temp_val, param_unit[menu_data.param_idx],
                  (int)p_limits->min, (int)p_limits->max);
      break;

    default:
      (void)memcpy(line1, line_blank, DSP_COLUMNS + 1u);
      (void)memcpy(line2, line_blank, DSP_COLUMNS + 1u);
      break;
  }
}

static void task_system_render(void)
{
  char line1[DSP_COLUMNS + 1u];
  char line2[DSP_COLUMNS + 1u];

  if ((0ul < banner_tick) && (NULL != banner_text))
  {
    // Copiar el cartel tal cual
    (void)memcpy(line1, banner_text, DSP_COLUMNS + 1u);
    (void)memcpy(line2, line_blank, DSP_COLUMNS + 1u);
  }
  else if (SETUP == g_task_system_mode)
  {
    task_system_render_setup(line1, line2);
  }
  else if (FALLA == g_task_system_mode)
  {
    task_system_render_fault(line1, line2);
  }
  else if (INICIO == g_task_system_mode)
  {
    task_system_render_init(line1, line2);
  }
  else if (task_system_alarm_active())
  {
    task_system_render_alarm(line1, line2);
  }
  else
  {
    task_system_render_normal(line1, line2);
  }

  // Tapar la línea 2 con el aviso durante un segundo
  if ((0ul == banner_tick) && (0ul < message_tick) && (NULL != message_text))
  {
    (void)memcpy(line2, message_text, DSP_COLUMNS + 1u);
  }

  // Borrar la imagen y escribir el texto de las dos líneas
  put_event_task_display(0, 0, line_blank);
  put_event_task_display(1, 0, line_blank);
  put_event_task_display(0, 0, line1);
  put_event_task_display(1, 0, line2);
}

/********************** external functions definition ************************/

void task_system_init(void *parameters)
{
  uint32_t mode;

  (void)parameters;

  LOGGER_INFO(" ");
  LOGGER_INFO("  task_system_init is running - Tick [ms] = %lu", (unsigned long)HAL_GetTick());

  init_event_task_system();
  profile_init();
  temp_sensor_init();
  gas_sensor_init();
  motion_sensor_init();

  // Leer los perfiles de la Flash (si no hay un registro válido, quedan los valores iniciales)
  if (task_system_nvm_load())
  {
    LOGGER_INFO("Perfiles cargados de la Flash. Perfil activo = %lu", (unsigned long)(profile_get_active() + 1u));
  }
  else
  {
    LOGGER_INFO("Flash sin registro valido: valores iniciales");
  }
  task_system_apply_profile();

  for (mode = 0; SYSTEM_MODE_QTY > mode; mode++)
  {
    task_system_dta_list[mode].tick = 0;
    task_system_dta_list[mode].state = ST_SYS_RUN;
    task_system_dta_list[mode].event = EV_SYS_IDLE;
    task_system_dta_list[mode].flag = false;
  }

  menu_data.profile_idx = (uint8_t)profile_get_active();
  menu_data.param_idx = 0;
  menu_data.temp_val = 0;

  message_text = NULL;
  message_tick = 0;
  banner_text = NULL;
  banner_tick = 0;
  exit_pending = false;
  save_wait = false;
  screen_tick = SCREEN_REFRESH_MS;       // Armar la primera pantalla en el primer tick
  ind_green = EV_ACT_OFF;
  ind_red = EV_ACT_OFF;

  seen_adc = 0;
  seen_mpu = 0;
  seen_mpu_error = 0;
  motion_measuring = false;
  ble_last_temp = TEMP_OK;
  ble_last_gas = GAS_OK;
  ble_last_mode = INICIO;
  ble_period_tick = 0;
  g_task_system_mov = ST_MOV_MOVING;
  mov_tick = 0;
  g_task_system_mode = INICIO;
}

void task_system_update(void *parameters)
{
  task_system_dta_t *p_task_system_dta;
  task_system_ev_t event;

  (void)parameters;

  task_system_motion_gate();

  // Atender un evento por tick, para el modo vigente
  // Update Task System Data Pointer
  p_task_system_dta = &task_system_dta_list[g_task_system_mode];
  if (any_event_task_system())
  {
    event = get_event_task_system();
    if (EV_SYS_SENSORS == event)
    {
      task_system_process_sensors(get_data_task_system());
    }
    else if (EV_SYS_BLE_STATUS == event)
    {
      // Contestar el estado que pide el teléfono (solo en NORMAL)
      if (NORMAL == g_task_system_mode)
      {
        task_system_put_ble(EV_BLE_STAT, 0);
      }
    }
    else
    {
      p_task_system_dta->event = event;
      // Ignorar el evento con un cartel en pantalla o guardando
      p_task_system_dta->flag = (0ul == banner_tick) && !save_wait;
    }
  }

  // Avanzar un paso del guardado en la Flash
  task_system_nvm_update();

  // Run Task Statechart
  switch (g_task_system_mode)
  {
    case NORMAL:
      task_system_normal_statechart(p_task_system_dta);
      break;

    case SETUP:
      task_system_setup_statechart(p_task_system_dta);
      break;

    default:
      p_task_system_dta->flag = false;      // Ignorar los botones en INICIO y FALLA
      break;
  }

  // Mostrar cómo salió el guardado cuando termina
  if (save_wait && !task_system_nvm_busy())
  {
    save_wait = false;
    if (NVM_RESULT_OK == task_system_nvm_take_result())
    {
      task_system_show_banner(banner_saved);
    }
    else
    {
      task_system_show_banner(banner_error);
    }
    exit_pending = true;
  }

  // Salir del Setup cuando termina el cartel de guardado, de error o de descartado
  if (exit_pending && (0ul == banner_tick) && !save_wait)
  {
    exit_pending = false;
    if (SETUP == g_task_system_mode)
    {
      task_system_exit_setup();
    }
  }

  // Borrar el nombre del modo a los BANNER_TIME_MS
  if (0ul < banner_tick)
  {
    banner_tick--;
  }

  // Borrar el aviso de la línea 2 al segundo
  if (0ul < message_tick)
  {
    message_tick--;
  }

  task_system_mode_statechart();
  task_system_update_motion();

  // Tapar el cartel del modo con una alarma en NORMAL
  if ((NORMAL == g_task_system_mode) && task_system_alarm_active())
  {
    banner_tick = 0;
  }

  task_system_update_ble();
  task_system_update_indication();

  // Armar el texto de la pantalla cada SCREEN_REFRESH_MS
  screen_tick++;
  if (SCREEN_REFRESH_MS <= screen_tick)
  {
    screen_tick = 0;
    task_system_render();
  }
}

void task_system_set_mode(task_system_mode_t mode)
{
  if (SYSTEM_MODE_QTY > mode)
  {
    g_task_system_mode = mode;
  }
}

/********************** end of file ******************************************/
