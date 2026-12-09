

#ifndef INC_TECLADO_H_
#define INC_TECLADO_H_

#include "main.h"


#define ROW_PORT GPIOA
#define L0 GPIO_PIN_3
#define L1 GPIO_PIN_4
#define L2 GPIO_PIN_12
#define L3 GPIO_PIN_15

#define COL_PORT GPIOB
#define C0 GPIO_PIN_3
#define C1 GPIO_PIN_4
#define C2 GPIO_PIN_5
#define C3 GPIO_PIN_6

void init_teclado(void);
char ler_teclado(void);



#endif /* INC_TECLADO_H_ */
