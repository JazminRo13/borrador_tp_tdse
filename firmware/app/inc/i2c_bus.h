/*
 * TA134 - Taller de Sistemas Embebidos - FIUBA
 * Trabajo Final - 2026-2doC - 01A-08
 *
 * i2c_bus.h - Bus I2C1 compartido por el LCD y el MPU-6500.
 *
 * Las dos tareas piden transferencias y este módulo las hace de a una, por interrupción,
 * sin trabar el programa. Los pedidos esperan en una cola de 8 lugares y se atienden
 * en el orden en que llegan. Si una transferencia tarda más de 5 ms, se cancela y se avisa
 * el error con la dirección del dispositivo.
 */

#ifndef I2C_BUS_H_
#define I2C_BUS_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/

#include <stdint.h>
#include <stdbool.h>

/********************** macros ***********************************************/

#define I2C_BUS_DATA_MAX    (8u)    /* bytes máximos por escritura */

/********************** typedef **********************************************/

/* Una transferencia pendiente en la cola */
typedef struct i2c_bus_trans {
  bool        is_read;
  uint8_t     dev_addr;
  uint8_t     reg;
  uint8_t     len;
  uint8_t     data[I2C_BUS_DATA_MAX];
  uint8_t    *rd_buf;
  volatile bool *done;      /* se pone en verdadero al terminar la lectura (puede ser NULL) */
} i2c_bus_trans_t;

/* Events to excite I2C Bus: qué avisó la HAL en este tick */
typedef enum i2c_bus_ev {
  EV_I2C_NONE = 0,      /* nada nuevo */
  EV_I2C_DONE,          /* terminó la transferencia */
  EV_I2C_ERROR          /* la HAL avisó un error */
} i2c_bus_ev_t;

/* States of I2C Bus */
typedef enum i2c_bus_st {
  ST_I2C_IDLE = 0,      /* sin transferencia en curso */
  ST_I2C_START,         /* pide la transferencia a la HAL; si está ocupada, reintenta en el próximo tick */
  ST_I2C_BUSY           /* transferencia en curso: espera que termine */
} i2c_bus_st_t;

/* Recibe la dirección de 7 bits del dispositivo que falló */
typedef void (*i2c_bus_error_cb_t)(uint8_t dev_addr);

/********************** external data declaration ****************************/

/********************** external functions declaration ***********************/

/* i2c_bus_init()  deja la cola vacía. Las transferencias se atienden en el orden en que se encolan. */
extern void i2c_bus_init(void);
/* i2c_bus_write(addr, data, len)  encola una escritura. Devuelve falso si la cola está llena
 * o si len supera I2C_BUS_DATA_MAX. */
extern bool i2c_bus_write(uint8_t dev_addr, const uint8_t *data, uint8_t len);
/* i2c_bus_mem_read(addr, reg, buf, len, done)  encola una lectura de len bytes desde el
 * registro reg. buf tiene que seguir existiendo hasta que termine. Si done no es NULL, se pone en
 * falso al encolar y en verdadero cuando terminó la lectura (eso pasa en i2c_bus_update(), nunca en
 * la interrupción). Si hay un error, done no cambia y se llama a la función de error. */
extern bool i2c_bus_mem_read(uint8_t dev_addr, uint8_t reg, uint8_t *buf, uint8_t len,
                             volatile bool *done);
/* i2c_bus_update()  atiende la cola y controla los 5 ms. Va una vez por tick. */
extern void i2c_bus_update(void);
/* i2c_bus_set_error_callback(cb)  función que se llama cuando falla una transferencia. */
extern void i2c_bus_set_error_callback(i2c_bus_error_cb_t callback);

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* I2C_BUS_H_ */

/********************** end of file ******************************************/
