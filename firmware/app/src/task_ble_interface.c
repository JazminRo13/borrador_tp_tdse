/*
 * TA134 - Taller de Sistemas Embebidos - FIUBA
 * Trabajo Final - 2026-2doC - 01A-08
 *
 * task_ble_interface.c - Cola de tramas de task_ble. Las tramas se arman copiando texto y
 * convirtiendo los números a mano, sin printf, que es lento y alarga la vuelta del ejecutivo.
 */

/********************** inclusions *******************************************/

/* Project includes */
#include <stdio.h>
#include "main.h"

/* Application & Tasks includes */
#include "board.h"
#include "task_ble_attribute.h"
#include "task_ble_interface.h"

/********************** macros and definitions *******************************/

/********************** internal data declaration ****************************/

/********************** internal functions declaration ***********************/

static void build_frame(task_ble_ev_t event, const task_ble_data_t *data, char *dst);

/********************** internal data definition *****************************/

static char frame_queue[BLE_QUEUE_QTY][BLE_FRAME_MAX];
static uint32_t queue_head;             // próximo lugar libre (donde se escribe)
static uint32_t queue_tail;             // próxima trama a mandar (de donde se lee)
static uint32_t queue_count;            // tramas esperando

/********************** external data declaration ****************************/


/********************** internal functions definition ************************/

/* Arma en dst la trama en ASCII, terminada en \r\n, con los datos del pedido. snprintf no escribe
 * más allá de BLE_FRAME_MAX, y las tramas más largas miden unos 45 caracteres */
static void build_frame(task_ble_ev_t event, const task_ble_data_t *data, char *dst)
{
  char temp[16];// temperatura en texto: 26.5, -3.2 o --.-
  char gas[4];                  // gas en texto: 12 o --
  const char *sign = "";
  const char *text;
  const char *state;
  int32_t magnitude = data->temp_x10;
  unsigned int profile = (unsigned int)data->profile;

  if (0 > magnitude)
  {
    sign = "-";
    magnitude = -magnitude;
  }
  if ((EV_BLE_STAT == event) && !data->temp_valid)
  {
    (void)snprintf(temp, sizeof(temp), "--.-");
  }
  else
  {
    (void)snprintf(temp, sizeof(temp), "%s%d.%d", sign, (int)(magnitude / 10), (int)(magnitude % 10));
  }
  if ((EV_BLE_STAT == event) && !data->gas_valid)
  {
    (void)snprintf(gas, sizeof(gas), "--");
  }
  else
  {
    (void)snprintf(gas, sizeof(gas), "%u", (unsigned int)data->gas_pct);
  }

  switch (event)
  {
    case EV_BLE_STAT:
      text = "OK";
      if (BLE_MOV_PREALARM == data->mov)
      {
        text = "PREA";
      }
      else if (BLE_MOV_EMERGENCY == data->mov)
      {
        text = "EMER";
      }
      state = "NORM";
      if (data->alarm)
      {
        state = "ALRM";
      }
      (void)snprintf(dst, BLE_FRAME_MAX, "$STAT,P%u,T:%sC,G:%s,MOV:%s,ST:%s\r\n", profile, temp, gas, text, state);
      break;

    case EV_BLE_ALRM_TEMP:
      (void)snprintf(dst, BLE_FRAME_MAX, "$ALRM,P%u,TYPE:TEMP,T:%sC,ST:CRIT\r\n", profile, temp);
      break;

    case EV_BLE_ALRM_TEMP_LOW:
      (void)snprintf(dst, BLE_FRAME_MAX, "$ALRM,P%u,TYPE:TEMP_LOW,T:%sC,ST:CRIT\r\n", profile, temp);
      break;

    case EV_BLE_ALRM_GAS:
      (void)snprintf(dst, BLE_FRAME_MAX, "$ALRM,P%u,TYPE:GAS,G:%s,ST:CRIT\r\n", profile, gas);
      break;

    case EV_BLE_ALRM_MOV:
      (void)snprintf(dst, BLE_FRAME_MAX, "$ALRM,P%u,TYPE:MOV,ST:CRIT\r\n", profile);
      break;

    case EV_BLE_PREA:
      (void)snprintf(dst, BLE_FRAME_MAX, "$PREA,P%u,TYPE:MOV,T:%u\r\n", profile, (unsigned int)data->arg);
      break;

    case EV_BLE_CANC:
      (void)snprintf(dst, BLE_FRAME_MAX, "$CANC,P%u,TYPE:MOV\r\n", profile);
      break;

    case EV_BLE_FALL:
    default:
      text = "MPU";
      if (BLE_SRC_TEMP == data->arg)
      {
        text = "TEMP";
      }
      else if (BLE_SRC_GAS == data->arg)
      {
        text = "GAS";
      }
      (void)snprintf(dst, BLE_FRAME_MAX, "$FALL,P%u,SRC:%s\r\n", profile, text);
      break;
  }
}

/********************** external functions definition ************************/

void init_queue_task_ble(void)
{
  queue_head = 0;
  queue_tail = 0;
  queue_count = 0;
}

void put_event_task_ble(task_ble_ev_t event, const task_ble_data_t *data)
{
  if (BLE_QUEUE_QTY <= queue_count)
  {
    return;        // Cola llena: perder la trama
  }

  build_frame(event, data, frame_queue[queue_head]);
  queue_head++;
  if (BLE_QUEUE_QTY <= queue_head)
  {
    queue_head = 0;
  }
  queue_count++;
}

bool any_frame_task_ble(void)
{
  return (0u < queue_count);
}

uint32_t get_frame_task_ble(char *dst)
{
  uint32_t length = 0;

  if (0u == queue_count)
  {
    dst[0] = '\0';
    return 0;
  }

  while ('\0' != frame_queue[queue_tail][length])
  {
    dst[length] = frame_queue[queue_tail][length];
    length++;
  }
  dst[length] = '\0';

  queue_tail++;
  if (BLE_QUEUE_QTY <= queue_tail)
  {
    queue_tail = 0;
  }
  queue_count--;
  return length;
}

/********************** end of file ******************************************/
