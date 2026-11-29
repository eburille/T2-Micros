

#ifndef INC_TECLADO_H_
#define INC_TECLADO_H_

#include "main.h"


#define ROW_PORT GPIOB
#define L0 GPIO_PIN_8
#define L1 GPIO_PIN_9
#define L2 GPIO_PIN_10
#define L3 GPIO_PIN_11

#define COL_PORT GPIOB
#define C0 GPIO_PIN_12
#define C1 GPIO_PIN_13
#define C2 GPIO_PIN_14
#define C3 GPIO_PIN_15

void init_teclado(void);
char ler_teclado(void);



#endif /* INC_TECLADO_H_ */
