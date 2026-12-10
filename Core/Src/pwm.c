#include "pwm.h"
#include "main.h"

extern TIM_HandleTypeDef htim3;

char pwm_ventilacao = 0;
char pwm_cozimento = 0;

void set_pwm_ventilacao(float duty_cycle){
	// Alterar Channel 1 (PA6) - valores de 0 a 63937
	int novo_pulso_ch = (int) duty_cycle * 63937 / 100;
	if (novo_pulso_ch == pwm_ventilacao){
		return;
	}
	pwm_ventilacao = novo_pulso_ch;
	__HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, novo_pulso_ch);
}

void set_pwm_cozimento(float duty_cycle){
	// Alterar Channel 2 (PA7) - valores de 0 a 63937
	int novo_pulso_ch = (int) duty_cycle * 63937 / 100;
	if (novo_pulso_ch == pwm_cozimento){
			return;
	}
	pwm_cozimento = novo_pulso_ch;
	__HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, novo_pulso_ch);
}

void init_pwm(){
	__HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, 0);
	__HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, 0);
}
