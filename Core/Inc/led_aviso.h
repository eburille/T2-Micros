#ifndef LED_AVISO__H
#define LED_AVISO__H

#include "main.h"


#define LED_AVISO_PORT GPIOB
#define LED_AVISO_PIN  GPIO_PIN_0

void init_led_aviso(void);
void liga_led_aviso(void);
void desliga_led_aviso(void);

#endif
