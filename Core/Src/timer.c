#include "timer.h"
#include "main.h"

int contador_meio_ms;

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim){
	if (htim->Instance == TIM3){ // Entra no If a cada 0.5ms
		contador_meio_ms++;

		if (contador_meio_ms > 1){
			HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
			contador_meio_ms = 0;
		}
	}
}

void delay_ms(int ms){
	contador_meio_ms = 0;
	while (contador_meio_ms < ms * 2){}

}
