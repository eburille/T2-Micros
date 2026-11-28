

#ifndef INC_LCD_H_
#define INC_LCD_H_

#include "main.h"

#define PRIMEIRA_LINHA 0x80
#define SEGUNDA_LINHA  0xC0

#define LCD_PORT GPIOA

#define RS GPIO_PIN_1
#define E  GPIO_PIN_2

#define D4 GPIO_PIN_8
#define D5 GPIO_PIN_9
#define D6 GPIO_PIN_10
#define D7 GPIO_PIN_11

void lcd_init(void);
void lcd_cmd(unsigned char cmd);
void lcd_data(unsigned char disp_data);
void envia_string(const char *string);
void limpa_lcd(void);

#endif /* INC_LCD_H_ */
