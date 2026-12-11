#ifndef PORTA__H
#define PORTA__H

#include "main.h"


#define PORTA_PORT GPIOA
#define PORTA_PIN  GPIO_PIN_5

void init_porta(void);
int porta_esta_aberta(void); //retorna 1 se a porta estiver aberta, 0 se estiver fechada

#endif
