#include "lcd.h"

static void lcd_escreve_nibble(unsigned char nibble) {
    HAL_GPIO_WritePin(LCD_PORT, D4, (nibble & 0x01) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LCD_PORT, D5, (nibble & 0x02) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LCD_PORT, D6, (nibble & 0x04) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LCD_PORT, D7, (nibble & 0x08) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void lcd_cmd(unsigned char cmd) {
    HAL_GPIO_WritePin(LCD_PORT, RS, GPIO_PIN_RESET);

    // Envia nibble superior (bits 7..4)
    lcd_escreve_nibble((cmd >> 4) & 0x0F);
    HAL_GPIO_WritePin(LCD_PORT, E, GPIO_PIN_SET);
    HAL_Delay(1);
    HAL_GPIO_WritePin(LCD_PORT, E, GPIO_PIN_RESET);

    HAL_Delay(1);

    // Envia nibble inferior (bits 3..0)
    lcd_escreve_nibble(cmd & 0x0F);
    HAL_GPIO_WritePin(LCD_PORT, E, GPIO_PIN_SET);
    HAL_Delay(1);
    HAL_GPIO_WritePin(LCD_PORT, E, GPIO_PIN_RESET);
    HAL_Delay(1);
}

void lcd_data(unsigned char disp_data) {
    HAL_GPIO_WritePin(LCD_PORT, RS, GPIO_PIN_SET);
    HAL_Delay(1);

    // Envia nibble superior (bits 7..4)
    lcd_escreve_nibble((disp_data >> 4) & 0x0F);
    HAL_GPIO_WritePin(LCD_PORT, E, GPIO_PIN_SET);
    HAL_Delay(1);
    HAL_GPIO_WritePin(LCD_PORT, E, GPIO_PIN_RESET);

    HAL_Delay(1);

    // Envia nibble inferior (bits 3..0)
    lcd_escreve_nibble(disp_data & 0x0F);
    HAL_GPIO_WritePin(LCD_PORT, E, GPIO_PIN_SET);
    HAL_Delay(1);
    HAL_GPIO_WritePin(LCD_PORT, E, GPIO_PIN_RESET);
    HAL_Delay(1);
}

void lcd_init(void) {
    __HAL_RCC_GPIOA_CLK_ENABLE();

    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = RS | E | D4 | D5 | D6 | D7;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(LCD_PORT, &GPIO_InitStruct);

    HAL_Delay(15);

    HAL_GPIO_WritePin(LCD_PORT, RS, GPIO_PIN_RESET);

    // Ativa modo 4 bits
    lcd_escreve_nibble(0x02);
    HAL_GPIO_WritePin(LCD_PORT, E, GPIO_PIN_SET);
    HAL_Delay(1);
    HAL_GPIO_WritePin(LCD_PORT, E, GPIO_PIN_RESET);
    HAL_Delay(1);

    lcd_cmd(0x28);
    lcd_cmd(0x0C);
    lcd_cmd(0x06);
}

void envia_string(const char *string) {
    for (int i = 0; i < 16; i++) {
        if (string[i] == '\0') {
            return;
        }
        lcd_data(string[i]);
    }
}

void limpa_lcd(void) {
    lcd_cmd(0x01); // Limpa o display
    HAL_Delay(1);
}
