#ifndef PORTA__H
#define PORTA__H

#include "main.h"

/* Ajuste a porta/pino abaixo para o pino livre que voce realmente ligou o
   sensor/botao da porta. PA4 esta livre no projeto atual.
   Usa pull-up interno: contato FECHADO (porta fechada, "ativo") puxa o pino
   pra nivel baixo; contato ABERTO (porta aberta, "desacionada") deixa o
   pull-up levar o pino a nivel alto. Se voce fiar ao contrario no seu
   hardware, so inverter a comparacao dentro de porta_esta_aberta(). */
#define PORTA_PORT GPIOA
#define PORTA_PIN  GPIO_PIN_5

void init_porta(void);
int porta_esta_aberta(void); //retorna 1 se a porta estiver aberta, 0 se estiver fechada

#endif
