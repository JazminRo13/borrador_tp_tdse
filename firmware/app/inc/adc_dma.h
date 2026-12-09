/*
 * TA134 - Taller de Sistemas Embebidos - FIUBA
 * Trabajo Final - 2026-2doC - 01A-08
 *
 * adc_dma.h - Lectura de los 4 canales analógicos (LM35, MQ-2 y los dos ejes del joystick).
 *
 * El ADC1 recorre los 4 canales cada 10 ms, disparado por un temporizador, y el DMA
 * deja las muestras en un buffer circular. Cada 100 ms se completa una ventana de
 * 10 muestras por canal. La interrupción del DMA solo avisa que hay ventana nueva;
 * los promedios se calculan afuera.
 */

#ifndef ADC_DMA_H_
#define ADC_DMA_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/

#include <stdint.h>
#include <stdbool.h>

/********************** macros ***********************************************/

/********************** typedef **********************************************/

/********************** external data declaration ****************************/

/********************** external functions declaration ***********************/

/* adc_dma_init()  prepara el ADC1, el temporizador y el DMA. */
extern void adc_dma_init(void);
/* adc_dma_start()  arranca la conversión. */
extern void adc_dma_start(void);
/* adc_dma_get_avg(channel)  promedio de las 10 muestras del canal en la última ventana. */
extern uint16_t adc_dma_get_avg(uint32_t channel);
/* adc_dma_window_ready()  verdadero si llegó una ventana nueva desde el último
 * adc_dma_window_clear(). */
extern bool adc_dma_window_ready(void);
/* adc_dma_window_clear()  marca la ventana como atendida. */
extern void adc_dma_window_clear(void);

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* ADC_DMA_H_ */

/********************** end of file ******************************************/
