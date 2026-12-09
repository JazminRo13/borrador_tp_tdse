/*
 * TA134 - Taller de Sistemas Embebidos - FIUBA
 * Trabajo Final - 2026-2doC - 01A-08
 *
 * adc_dma.c - ADC1 con DMA circular, disparado por el canal 2 del TIM2 (sin usar el pin).
 *
 * En el .ioc: hadc1 en modo exploración con 4 conversiones (IN0, IN1, IN4 e IN8), disparo
 * externo por TIM2 CC2, DMA circular de media palabra y el canal 2 del TIM2 en
 * "PWM Generation CH2" sin salida.
 */

/********************** inclusions *******************************************/

#include "main.h"
#include "board.h"
#include "adc_dma.h"

/********************** macros and definitions *******************************/

#define ADC_TOTAL_SAMPLES   (ADC_WIN_SAMPLES * ADC_CH_QTY)
#define ADC_MID_RAW         (2048u)     /* mitad de escala de 12 bits */

/********************** internal data declaration ****************************/

extern ADC_HandleTypeDef hadc1;
extern TIM_HandleTypeDef htim2;

/********************** internal functions declaration ***********************/

/********************** internal data definition *****************************/

static volatile uint16_t adc_buf[ADC_TOTAL_SAMPLES];
static volatile bool adc_win_ready;

/********************** external data declaration ****************************/

/********************** internal functions definition ************************/

/********************** external functions definition ************************/

void adc_dma_init(void)
{
  uint32_t i;

  // Llenar el buffer con el valor del centro (esyo se hace porque el joystick no debe leer un extremo al arrancar, 2048 es el centro)
  for (i = 0; ADC_TOTAL_SAMPLES > i; i++)
  {
    adc_buf[i] = ADC_MID_RAW;
  }
  adc_win_ready = false;
}

void adc_dma_start(void)
{
  // Calibrar el ADC, arrancarlo con DMA y arrancar el canal 2 del TIM2 en PWM1 (dispara el ADC)
  (void)HAL_ADCEx_Calibration_Start(&hadc1);
  (void)HAL_ADC_Start_DMA(&hadc1, (uint32_t *)(void *)adc_buf, ADC_TOTAL_SAMPLES);
  (void)HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);
}

/* Se calcula el promedio. El buffer siempre tien las últimas 10 mediciones */
uint16_t adc_dma_get_avg(uint32_t channel)
{
  uint32_t sum = 0;
  uint32_t s;

  if (ADC_CH_QTY <= channel)
  {
    return 0;
  }

  for (s = 0; ADC_WIN_SAMPLES > s; s++)
  {
    sum += adc_buf[(s * ADC_CH_QTY) + channel];
  }
  return (uint16_t)(sum / ADC_WIN_SAMPLES);
}

bool adc_dma_window_ready(void)
{
  return adc_win_ready;
}

void adc_dma_window_clear(void)
{
  adc_win_ready = false;
}

/* La llama la interrupción del DMA cuando se llena el buffer (cada 100 ms). Solo avisa que hay
 * ventana nueva: el promedio lo calcula adc_dma_get_avg() afuera */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
  if (ADC1 != hadc->Instance)
  {
    return;
  }

  adc_win_ready = true;
}

/********************** end of file ******************************************/
