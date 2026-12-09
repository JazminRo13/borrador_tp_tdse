/*
 * TA134 - Taller de Sistemas Embebidos - FIUBA
 * Trabajo Final - 2026-2doC - 01A-08
 *
 * task_ble.c - Manda las tramas al HM-10 por la USART1 (9600 bps), sin esperas.
 *
 * Es una tarea de la etapa Actuar: no decide qué mandar. task_system le pide cada trama con
 * put_event_task_ble() y task_ble las transmite de a una, con una pausa entre tramas. Lo único
 * que recibe es la letra 'b' del teléfono, que le avisa a task_system con EV_SYS_BLE_STATUS.
 *
 * La idea sale del módulo ble_com del libro "A Beginner's Guide to Designing Embedded System
 * Applications on Arm Cortex-M Microcontrollers" (Arm Education; Lutenberg, Gomez y Pernia),
 * capítulo 10, ejemplos 10.1 y 10.2. Acá está hecho en C con la HAL y la UART trabaja por
 * interrupción.
 */

/********************** inclusions *******************************************/

/* Project includes */
#include "main.h"
#include "usart.h"

/* Demo includes */
#include "logger.h"

/* Application & Tasks includes */
#include "board.h"
#include "task_system_attribute.h"
#include "task_system_interface.h"
#include "task_ble.h"
#include "task_ble_attribute.h"
#include "task_ble_interface.h"

/********************** macros and definitions *******************************/

/********************** internal data declaration ****************************/

/********************** internal functions declaration ***********************/


/********************** internal data definition *****************************/

/* Los callbacks de la UART solo levantan banderas; el trabajo se hace en la tarea */
static volatile bool ble_tx_done;
static volatile bool ble_rx_flag;
static uint8_t ble_rx_buf;              /* destino de HAL_UART_Receive_IT */
static volatile uint8_t ble_rx_char;    /* último carácter recibido */

static char tx_buf[BLE_FRAME_MAX];      /* trama que se está mandando: no se toca hasta que termine */
static uint32_t tx_len;

/********************** external data declaration ****************************/

task_ble_dta_t task_ble_dta;

/********************** internal functions definition ************************/

/********************** external functions definition ************************/

void task_ble_init(void *parameters)
{
  (void)parameters;

  LOGGER_INFO(" ");
  LOGGER_INFO("  task_ble_init is running - Tick [ms] = %lu", (unsigned long)HAL_GetTick());

  init_queue_task_ble();

  task_ble_dta.tick = 0;
  task_ble_dta.state = ST_BLE_IDLE;
  task_ble_dta.event = EV_BLE_TX_NONE;

  ble_tx_done = false;
  ble_rx_flag = false;
  ble_rx_char = 0;
  tx_len = 0;

  // Armar la recepción de un carácter (el HM-10 arranca solo, no hay que configurarlo)
  (void)HAL_UART_Receive_IT(&huart1, &ble_rx_buf, 1);
}

void task_ble_update(void *parameters)
{
  // Update Task BLE Data Pointer
  task_ble_dta_t *p_task_ble_dta = &task_ble_dta;
  uint8_t received;

  (void)parameters;

  // Leer un carácter: la letra 'b' pide el estado y se le avisa a task_system
  if (ble_rx_flag)
  {
    received = ble_rx_char;
    ble_rx_flag = false;
    if (BLE_CMD_STATUS == received)
    {
      put_event_task_system(EV_SYS_BLE_STATUS);
    }
  }

  // Volver a armar la recepción de un carácter
  if (HAL_UART_STATE_READY == huart1.RxState)
  {
    (void)HAL_UART_Receive_IT(&huart1, &ble_rx_buf, 1);
  }

  // Calcular el evento del envío: la UART terminó o hay una trama esperando
  if ((ST_BLE_SENDING == p_task_ble_dta->state) && ble_tx_done)
  {
    p_task_ble_dta->event = EV_BLE_TX_DONE;
  }
  else if (any_frame_task_ble())
  {
    p_task_ble_dta->event = EV_BLE_TX_FRAME;
  }
  else
  {
    p_task_ble_dta->event = EV_BLE_TX_NONE;
  }

  switch (p_task_ble_dta->state)
  {
    case ST_BLE_IDLE:
      if (0ul < p_task_ble_dta->tick)
      {
        p_task_ble_dta->tick--;
      }
      else if (EV_BLE_TX_FRAME == p_task_ble_dta->event)
      {
        tx_len = get_frame_task_ble(tx_buf);
        ble_tx_done = false;
        if (HAL_OK == HAL_UART_Transmit_IT(&huart1, (uint8_t *)tx_buf, (uint16_t)tx_len))
        {
          p_task_ble_dta->state = ST_BLE_SENDING;
          p_task_ble_dta->tick = BLE_TX_TIMEOUT_MS;
        }
        else
        {
          // Perder la trama si la UART no estaba lista
          p_task_ble_dta->tick = BLE_TX_GAP_MS;
        }
      }
      break;

    case ST_BLE_SENDING:
      if (EV_BLE_TX_DONE == p_task_ble_dta->event)
      {
        ble_tx_done = false;
        p_task_ble_dta->state = ST_BLE_IDLE;
        p_task_ble_dta->tick = BLE_TX_GAP_MS;
      }
      else if (0ul < p_task_ble_dta->tick)
      {
        p_task_ble_dta->tick--;
      }
      else
      {
        // Cancelar el envío que se pasó de tiempo y seguir con la próxima trama
        (void)HAL_UART_AbortTransmit_IT(&huart1);
        p_task_ble_dta->state = ST_BLE_IDLE;
        p_task_ble_dta->tick = BLE_TX_GAP_MS;
      }
      break;

    default:
      p_task_ble_dta->state = ST_BLE_IDLE;
      p_task_ble_dta->event = EV_BLE_TX_NONE;
      break;
  }
}

/********************** UART callbacks ***************************************/

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
  if (USART1 == huart->Instance)
  {
    ble_tx_done = true;
  }
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (USART1 == huart->Instance)
  {
    ble_rx_char = ble_rx_buf;
    ble_rx_flag = true;
  }
}

/********************** end of file ******************************************/
