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
 * task_display_attribute.h - Estados y datos de task_display.
 */

#ifndef TASK_DISPLAY_ATTRIBUTE_H_
#define TASK_DISPLAY_ATTRIBUTE_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/

#include <stdint.h>
#include <stdbool.h>

/********************** macros ***********************************************/

#define DSP_ROWS        (2u)
#define DSP_COLUMNS     (16u)

/********************** typedef **********************************************/

/* Events to excite Task Display */
typedef enum task_display_ev {
  EV_DSP_IDLE = 0,      /* la imagen está al día */
  EV_DSP_UPDATE         /* hay que mandar la imagen al LCD */
} task_display_ev_t;

/* State of Task Display: one character is sent on each tick */
typedef enum task_display_st {
  ST_DSP_IDLE = 0,
  ST_DSP_UPDATE
} task_display_st_t;

typedef struct task_display_dta {
  task_display_st_t   state;
  task_display_ev_t   event;
  bool                flag;                           /* hay un pedido de EV_DSP_UPDATE sin atender */
  bool                lcd_ok;                         /* el LCD respondió al iniciar */
  char                ddram[DSP_ROWS][DSP_COLUMNS + 1u];
  uint8_t             row;
  uint8_t             column;
} task_display_dta_t;

/********************** external data declaration ****************************/

extern task_display_dta_t task_display_dta;

/********************** external functions declaration ***********************/

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* TASK_DISPLAY_ATTRIBUTE_H_ */

/********************** end of file ******************************************/
