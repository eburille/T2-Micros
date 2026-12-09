#include "porta.h"

void init_porta(void){
	__HAL_RCC_GPIOA_CLK_ENABLE(); // troque pelo clock da porta certa se mudar PORTA_PORT

	GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.Pin = PORTA_PIN;
	GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	HAL_GPIO_Init(PORTA_PORT, &GPIO_InitStruct);
}

int porta_esta_aberta(void){
	//contato fechado (porta fechada) = nivel baixo; contato aberto (porta aberta) = nivel alto (pull-up)
	return (HAL_GPIO_ReadPin(PORTA_PORT, PORTA_PIN) == GPIO_PIN_SET) ? 1 : 0;
}
