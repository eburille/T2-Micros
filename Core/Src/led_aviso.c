#include "led_aviso.h"

void init_led_aviso(void){
	__HAL_RCC_GPIOA_CLK_ENABLE(); // troque pelo clock da porta certa se mudar LED_AVISO_PORT

	GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.Pin = LED_AVISO_PIN;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(LED_AVISO_PORT, &GPIO_InitStruct);

	HAL_GPIO_WritePin(LED_AVISO_PORT, LED_AVISO_PIN, GPIO_PIN_RESET); //comeca apagado
}

void liga_led_aviso(void){
	HAL_GPIO_WritePin(LED_AVISO_PORT, LED_AVISO_PIN, GPIO_PIN_SET);
}

void desliga_led_aviso(void){
	HAL_GPIO_WritePin(LED_AVISO_PORT, LED_AVISO_PIN, GPIO_PIN_RESET);
}
