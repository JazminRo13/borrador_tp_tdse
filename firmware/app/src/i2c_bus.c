/*
 * TA134 - Taller de Sistemas Embebidos - FIUBA
 * Trabajo Final - 2026-2doC - 01A-08
 *
 * i2c_bus.c - Cola de transferencias I2C por interrupción, con tiempo máximo.
 *
 * En el .ioc: I2C1 en modo estándar (100 kHz), remapeado a PB8 y PB9, con las
 * interrupciones de eventos y de errores habilitadas.
 */

/********************** inclusions *******************************************/

#include "main.h"
#include "board.h"
#include "i2c_bus.h"

/********************** macros and definitions *******************************/

#define I2C_QUEUE_LEN       (8u)
#define I2C_START_RETRIES   (3u)

/********************** internal data declaration ****************************/

extern I2C_HandleTypeDef hi2c1;

/********************** internal functions declaration ***********************/

static bool i2c_enqueue(const i2c_bus_trans_t *trans);

/********************** internal data definition *****************************/

static i2c_bus_trans_t i2c_queue[I2C_QUEUE_LEN];
static i2c_bus_trans_t i2c_current;
static i2c_bus_st_t i2c_state;
static uint32_t i2c_head;               /* próximo lugar libre (donde se escribe) */
static uint32_t i2c_tail;               /* próxima transferencia a atender (de donde se lee) */
static uint32_t i2c_count;              /* transferencias esperando */
static uint32_t i2c_timeout_ticks;
static uint32_t i2c_start_retries;
static volatile bool i2c_done_flag;
static volatile bool i2c_error_flag;
static i2c_bus_error_cb_t i2c_error_cb;

/********************** external data declaration ****************************/

/********************** internal functions definition ************************/

static bool i2c_enqueue(const i2c_bus_trans_t *trans)
{
  if (I2C_QUEUE_LEN <= i2c_count)
  {
    return false;     // Cola llena
  }

  i2c_queue[i2c_head] = *trans;
  i2c_head++;
  if (I2C_QUEUE_LEN <= i2c_head)
  {
    i2c_head = 0;
  }
  i2c_count++;
  return true;
}

/********************** external functions definition ************************/

void i2c_bus_init(void)
{
  i2c_head = 0;
  i2c_tail = 0;
  i2c_count = 0;
  i2c_state = ST_I2C_IDLE;
  i2c_timeout_ticks = 0;
  i2c_start_retries = 0;
  i2c_done_flag = false;
  i2c_error_flag = false;
}

void i2c_bus_set_error_callback(i2c_bus_error_cb_t callback)
{
  i2c_error_cb = callback;
}

bool i2c_bus_write(uint8_t dev_addr, const uint8_t *data, uint8_t len)
{
  i2c_bus_trans_t trans;
  uint8_t i;

  if ((NULL == data) || (0u == len) || (I2C_BUS_DATA_MAX < len))
  {
    return false;
  }

  trans.is_read = false;
  trans.dev_addr = dev_addr;
  trans.reg = 0;
  trans.len = len;
  trans.rd_buf = NULL;
  trans.done = NULL;
  for (i = 0; len > i; i++)
  {
    trans.data[i] = data[i];
  }

  return i2c_enqueue(&trans);
}

bool i2c_bus_mem_read(uint8_t dev_addr, uint8_t reg, uint8_t *buf, uint8_t len, volatile bool *done)
{
  i2c_bus_trans_t trans;

  if ((NULL == buf) || (0u == len))
  {
    return false;
  }

  trans.is_read = true;
  trans.dev_addr = dev_addr;
  trans.reg = reg;
  trans.len = len;
  trans.rd_buf = buf;
  trans.done = done;
  if (NULL != done)
  {
    *done = false;
  }

  return i2c_enqueue(&trans);
}

void i2c_bus_update(void)
{
  i2c_bus_ev_t event;
  HAL_StatusTypeDef status;

  // Calcular el evento según lo que avisó la HAL desde el tick anterior
  if (i2c_error_flag)
  {
    event = EV_I2C_ERROR;
  }
  else if (i2c_done_flag)
  {
    event = EV_I2C_DONE;
  }
  else
  {
    event = EV_I2C_NONE;
  }

  // Atender la transferencia en curso: terminó, falló o se pasó de tiempo
  if (ST_I2C_BUSY == i2c_state)
  {
    i2c_timeout_ticks++;
    if (EV_I2C_DONE == event)
    {
      i2c_done_flag = false;
      i2c_state = ST_I2C_IDLE;
      if (NULL != i2c_current.done)
      {
        *i2c_current.done = true;
      }
    }
    else if ((EV_I2C_ERROR == event) || (I2C_TIMEOUT_MS <= i2c_timeout_ticks))
    {
      i2c_error_flag = false;
      i2c_done_flag = false;
      (void)HAL_I2C_DeInit(&hi2c1);        // Reiniciar el periférico
      (void)HAL_I2C_Init(&hi2c1);
      i2c_state = ST_I2C_IDLE;
      if (NULL != i2c_error_cb)
      {
        i2c_error_cb(i2c_current.dev_addr);
      }
    }
    else
    {
      return;       // Seguir esperando
    }
  }

  // Tomar la transferencia más vieja de la cola
  if ((ST_I2C_IDLE == i2c_state) && (0ul < i2c_count))
  {
    i2c_current = i2c_queue[i2c_tail];
    i2c_tail++;
    if (I2C_QUEUE_LEN <= i2c_tail)
    {
      i2c_tail = 0;
    }
    i2c_count--;
    i2c_start_retries = 0;
    i2c_state = ST_I2C_START;
  }

  // Pedirle la transferencia a la HAL (si está ocupada, reintentar en el próximo tick)
  if (ST_I2C_START == i2c_state)
  {
    if (i2c_current.is_read)
    {
      status = HAL_I2C_Mem_Read_IT(&hi2c1, (uint16_t)(i2c_current.dev_addr * 2u), i2c_current.reg,
                                   I2C_MEMADD_SIZE_8BIT, i2c_current.rd_buf, i2c_current.len);
    }
    else
    {
      status = HAL_I2C_Master_Transmit_IT(&hi2c1, (uint16_t)(i2c_current.dev_addr * 2u),
                                          i2c_current.data, i2c_current.len);
    }

    if (HAL_OK == status)
    {
      i2c_state = ST_I2C_BUSY;
      i2c_timeout_ticks = 0;
    }
    else if ((HAL_BUSY == status) && (I2C_START_RETRIES > i2c_start_retries))
    {
      i2c_start_retries++;
    }
    else
    {
      i2c_state = ST_I2C_IDLE;
      if (NULL != i2c_error_cb)
      {
        i2c_error_cb(i2c_current.dev_addr);
      }
    }
  }
}

/********************** HAL callbacks ****************************************/

void HAL_I2C_MasterTxCpltCallback(I2C_HandleTypeDef *hi2c)
{
  if (I2C1 == hi2c->Instance)
  {
    i2c_done_flag = true;
  }
}

void HAL_I2C_MemRxCpltCallback(I2C_HandleTypeDef *hi2c)
{
  if (I2C1 == hi2c->Instance)
  {
    i2c_done_flag = true;
  }
}

void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *hi2c)
{
  if (I2C1 == hi2c->Instance)
  {
    i2c_error_flag = true;
  }
}

/********************** end of file ******************************************/
