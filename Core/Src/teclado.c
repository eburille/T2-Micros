#include "teclado.h"

#define BOUNCE 7

static char debouncer(uint16_t pin) {
    char count = 0;
    char key_last = HAL_GPIO_ReadPin(COL_PORT, pin);
    char key_now;

    while (1) {
        HAL_Delay(1);
        key_now = HAL_GPIO_ReadPin(COL_PORT, pin);

        if (key_now == key_last) {
            count = count + 1;
        } else {
            count = 0;
        }

        if (count == BOUNCE) {
            return key_now;
        }

        key_last = key_now;
    }
}

void init_teclado(void) {
    __HAL_RCC_GPIOB_CLK_ENABLE();

    GPIO_InitTypeDef GPIO_InitStruct = {0};

    // Colunas como entradas com pull-up interno
    GPIO_InitStruct.Pin = C0 | C1 | C2 | C3;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(COL_PORT, &GPIO_InitStruct);

    // Linhas como saídas push-pull
    GPIO_InitStruct.Pin = L0 | L1 | L2 | L3;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(ROW_PORT, &GPIO_InitStruct);
}

char ler_teclado(void) {
    // Ativa linha 0
    HAL_GPIO_WritePin(ROW_PORT, L0, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(ROW_PORT, L1 | L2 | L3, GPIO_PIN_SET);

    if (debouncer(C0) == 0) return '1';
    if (debouncer(C1) == 0) return '2';
    if (debouncer(C2) == 0) return '3';
    if (debouncer(C3) == 0) return 'A';

    // Ativa linha 1
    HAL_GPIO_WritePin(ROW_PORT, L1, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(ROW_PORT, L0 | L2 | L3, GPIO_PIN_SET);

    if (debouncer(C0) == 0) return '4';
    if (debouncer(C1) == 0) return '5';
    if (debouncer(C2) == 0) return '6';
    if (debouncer(C3) == 0) return 'B';

    // Ativa linha 2
    HAL_GPIO_WritePin(ROW_PORT, L2, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(ROW_PORT, L0 | L1 | L3, GPIO_PIN_SET);

    if (debouncer(C0) == 0) return '7';
    if (debouncer(C1) == 0) return '8';
    if (debouncer(C2) == 0) return '9';

    // Ativa linha 3
    HAL_GPIO_WritePin(ROW_PORT, L3, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(ROW_PORT, L0 | L2 | L1, GPIO_PIN_SET);

    if (debouncer(C0) == 0) return '*';
    if (debouncer(C1) == 0) return '0';
    if (debouncer(C2) == 0) return '#';

    return '\0';
}
