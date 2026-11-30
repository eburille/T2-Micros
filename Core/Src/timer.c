#include "timer.h"
#include "main.h"
#include "pwm.h"

int contador_meio_ms;
int contador_temporizador;
int tempo_desejado_temporizador;
int periodo_concluido;


void testa_pwm(){
	static int pwm_ind = 0;
	if (contador_meio_ms > 5000*2){

		contador_meio_ms = 0;
		set_pwm_ventilacao(pwm_ind * 25);
		set_pwm_cozimento(pwm_ind * 25);

		pwm_ind++;

		if (pwm_ind == 5){pwm_ind = 0;}
	}
}


void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim){

	if (htim->Instance == TIM2){ // Entra no If a cada 0.5ms
		contador_meio_ms++;

		HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);

		//testa_pwm();

		if (contador_temporizador > tempo_desejado_temporizador * 2){
			periodo_concluido = TEMPO_CONCLUIDO;
		}
		contador_temporizador++;

	}
}



// Não bloqueante
void temporizador(int ms){
	periodo_concluido = TEMPO_N_CONCLUIDO;

	tempo_desejado_temporizador = ms;
	contador_temporizador = 0;
}

// Essa funçao é bloqueante
void delay_ms(int ms){
	contador_meio_ms = 0;
	while (contador_meio_ms < ms * 2){}

}
