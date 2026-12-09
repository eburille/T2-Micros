#ifndef LED_AVISO__H
#define LED_AVISO__H

#include "main.h"

/* Ajuste a porta/pino abaixo para o pino livre que voce realmente ligou o LED novo.
   PA3 esta livre no projeto atual (nao e usado pelo teclado, LCD, ADC nem PWM) -
   troque GPIOA/GPIO_PIN_3 se voce soldar o LED em outro lugar. */
#define LED_AVISO_PORT GPIOB
#define LED_AVISO_PIN  GPIO_PIN_0

void init_led_aviso(void);
void liga_led_aviso(void);
void desliga_led_aviso(void);

#endif
