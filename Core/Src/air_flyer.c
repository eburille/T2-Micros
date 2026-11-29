
#include "air_flyer.h"
#include "teclado.h"
#include <stdio.h>
#include "lcd.h"

#define TECLA_POWER      '1'
#define TECLA_TEMP_MAIS  '2'
#define TECLA_TEMP_MENOS '3'
#define TECLA_RECEITAS   'A'
#define TECLA_MAIS_2MIN  '4'
#define TECLA_TIME_MAIS  '5'
#define TECLA_TIME_MENOS '6'
#define TECLA_EDIT_OK    'B'
#define TECLA_PREF_1     '7'
#define TECLA_VENT_MAIS   '8'
#define TECLA_VENT_MENOS  '9'
#define TECLA_PREF_2     '0'


#define DESLIGADO          0 //estado onde a maquina está desligada
#define CONFIGURANDO       1 //estado onde a maquina está sendo escolhido o modo de funcionamento
#define OPERANDO           2 //estado onde a maquina está operando
#define PAUSADO      	   3 //estado onde a maquina está pausada
#define ESCOLHENDO_RECEITA 4

extern ADC_HandleTypeDef hadc1; //variavel do adc1 criada na main


static int estado_atual = DESLIGADO;
static char tecla_anterior = '\0';
static uint32_t tempo_inicio_power = 0; //vai determinar o tempo em que power foi pressionado
static uint32_t ultimo_tick_1s = 0;
static int acabou_de_ligar = 0;
static int acabou_de_pausar = 0;
static int acabou_de_desligar = 0;
static int atualizar_lcd = 0;
static int temp_desejada = 180;
static int temp_atual = 20; //provisorio por enquanto
static int time_desejado = 0;
static int time_restante = 0; //tempo que falta pra terminar a operacao
static int pagina_receita = 0; // 0, 1 ou 2
static int receita_selecionada = -1; // receitas vao do indice 0 a 6


static const char *nomes_receitas[7] = {
	"Batata Palito",
	"Coxinha Frango",
	"Carne",
	"Camarao",
	"Pao de Queijo",
	"Pizza",
	"Vegetais"
};

static const int times_receitas[7] = {240, 300, 300, 120, 180, 60, 180};
static const int temps_receitas[7]  = {200, 200, 180, 160, 160, 180, 180};

static int ler_temperatura (){

	uint32_t val = HAL_ADC_GetValue(&hadc1);
	return 20 + val*200/4095; //converte pra faixa de 20 graus a 220

}


static void escreve_lcd(){

	char linha1[17];
	char linha2[17];

	if (estado_atual == DESLIGADO){
		limpa_lcd();
		return;
	}



	if (estado_atual == CONFIGURANDO){

		if (receita_selecionada >=0){
			snprintf(linha1, sizeof(linha1), "%-16.16s", nomes_receitas[receita_selecionada]);
		}
		else{
			snprintf(linha1, sizeof(linha1), "Configurando    ");
		}


		int min = time_desejado / 60;
		int seg = time_desejado % 60;
		snprintf(linha2, sizeof(linha2), "T:%3dC  %3d:%02d  ", temp_desejada, min, seg);
	}
	else if (estado_atual == ESCOLHENDO_RECEITA){
		if (pagina_receita == 0){
			snprintf(linha1, sizeof(linha1), "2:Batata 3:Frang");
			snprintf(linha2, sizeof(linha2), "4:Carne   A:Prox");
		}
		else if (pagina_receita == 1){
			snprintf(linha1, sizeof(linha1), "5:Camar. 6:P.Que");
			snprintf(linha2, sizeof(linha2), "7:Pizza   A:Prox");
		}
		else if (pagina_receita == 2){
			snprintf(linha1, sizeof(linha1), "8:Vegetais      ");
			snprintf(linha2, sizeof(linha2), "B:Voltar  A:Prox");
		}
	}
	else if (estado_atual == OPERANDO){
		int min = time_restante / 60;
		int seg = time_restante % 60;
		snprintf(linha1, sizeof(linha1), "Operando        ");
		snprintf(linha2, sizeof(linha2), "T:%3dC  %3d:%02d  ", temp_atual, min, seg);
	}
	else if (estado_atual == PAUSADO){
		int min = time_restante / 60;
		int seg = time_restante % 60;
		snprintf(linha1, sizeof(linha1), "Pausado         ");
		snprintf(linha2, sizeof(linha2), "T:%3dC  %3d:%02d  ", temp_atual, min, seg);
	}



	lcd_cmd(PRIMEIRA_LINHA);
	envia_string(linha1);

	lcd_cmd(SEGUNDA_LINHA);
	envia_string(linha2);
}



void air_flyer_loop(){

	TIM3->ARR = 3996;


	char tecla = ler_teclado();
	int nova_temp = ler_temperatura();
	if (nova_temp != temp_atual){
		temp_atual = nova_temp;
		if (estado_atual == OPERANDO || estado_atual == PAUSADO){
			atualizar_lcd = 1;
		}
	}



	if (tecla ==TECLA_POWER){
		if (tecla_anterior != TECLA_POWER){
			tempo_inicio_power = HAL_GetTick();
			acabou_de_ligar = 0;
			acabou_de_pausar = 0;
			acabou_de_desligar = 0;

			if (estado_atual == OPERANDO){
				estado_atual = PAUSADO;
				acabou_de_pausar = 1;
				atualizar_lcd = 1;
				//dai as funcoes de pausar pwm e tals
			}
		}
		else{
			uint32_t duracao = HAL_GetTick() - tempo_inicio_power;
			if (duracao >= 2000 && estado_atual == DESLIGADO && !acabou_de_desligar){ //se está segurando há 2s e estava desligado e nao recém desligou
				estado_atual = CONFIGURANDO;
				acabou_de_ligar = 1;
				receita_selecionada = -1;
				atualizar_lcd = 1;
				temp_desejada = 180;
				time_desejado = 0;
				//ligar lcd
			}
			else if (estado_atual != DESLIGADO && !acabou_de_ligar && duracao >=3000 ){
				estado_atual = DESLIGADO;
				atualizar_lcd = 1;
				acabou_de_desligar = 1;
			}

		}
	}
	else if (tecla_anterior == TECLA_POWER){ //soltou o botao power
		if (!acabou_de_ligar && !acabou_de_pausar){
			if (estado_atual == CONFIGURANDO && time_desejado >0){ //so inicia a operacao se o tempo desejado for maior que 0
				time_restante = time_desejado; //ao iniciar, o tempo restante é o tempo desejado
				estado_atual = OPERANDO; //inicia o funcionamento
				atualizar_lcd = 1;

			}
			else if (estado_atual == PAUSADO){
				estado_atual = OPERANDO; //despausa
				atualizar_lcd = 1;
			}
		}

	}
	if (tecla != '\0' && tecla_anterior != tecla){
		if (estado_atual == CONFIGURANDO ){
			switch (tecla) {
				case TECLA_TEMP_MAIS:
					if (temp_desejada <=215){
						temp_desejada += 5;
						receita_selecionada = -1;
						atualizar_lcd = 1;
					} break;

				case TECLA_TEMP_MENOS:
				    if (temp_desejada >= 25){
				    	temp_desejada -=5;
				    	receita_selecionada = -1;
				    	atualizar_lcd = 1;
				    }break;

				case TECLA_TIME_MAIS:
				    if (time_desejado <= 7170){
				    	time_desejado +=30;
				    	receita_selecionada = -1;
					    atualizar_lcd = 1;
				    }break;

				case TECLA_TIME_MENOS:
					if (time_desejado >= 30){
						time_desejado -=30;
						receita_selecionada = -1;
						atualizar_lcd = 1;
				}break;

				case TECLA_MAIS_2MIN:  /* +2 min */ break;

				case TECLA_RECEITAS:
					pagina_receita = 0;
					estado_atual = ESCOLHENDO_RECEITA;
					atualizar_lcd= 1;
					break;

				case TECLA_PREF_1:     /* carrega preferido 1 */ break;

				case TECLA_PREF_2:     /* carrega preferido 2 */ break;

				case TECLA_EDIT_OK:    /* edita/salva preferido */ break;

				case TECLA_VENT_MAIS:   /* +10%  */ break;

				case TECLA_VENT_MENOS:  /* -10%  */ break;

				default: break;
			}
		}
		else if (estado_atual == ESCOLHENDO_RECEITA){
			char min_tecla = (pagina_receita * 3) + '2';
			char max_tecla = min_tecla + 2;
			if (pagina_receita == 2){
				max_tecla = '8';
			}
			if (tecla >= min_tecla && tecla <= max_tecla){
				int idx = tecla - '2';
				receita_selecionada = idx;
				temp_desejada = temps_receitas[idx];
				time_desejado = times_receitas[idx];
				estado_atual = CONFIGURANDO;
				atualizar_lcd = 1;
			}
			else if (tecla == TECLA_RECEITAS){
				pagina_receita = (pagina_receita + 1) % 3; //avanca pra proxima pagina e reinicia do 0 quando passar de 3
				atualizar_lcd = 1;
			}
			else if (tecla == TECLA_EDIT_OK){
				estado_atual = CONFIGURANDO; //volta pro estado de configurar
				atualizar_lcd = 1;
			}

		}
	}


	if (estado_atual == OPERANDO) {
	    if ((HAL_GetTick() - ultimo_tick_1s) >= 1000) {
	        ultimo_tick_1s += 1000; //para nao acumular atraso deifne sempre como 1s

	        if (time_restante > 0) {
	            time_restante--;
	            atualizar_lcd = 1;
	        }
	        else{ //terminou a contagem
	        	estado_atual = CONFIGURANDO;
	        	atualizar_lcd = 1;
	        }
	    }
	} else {
	    // matem sincronizado se estiver pausado
	    ultimo_tick_1s = HAL_GetTick();
	}
	if (atualizar_lcd){
		escreve_lcd();
		atualizar_lcd = 0;
	}
	tecla_anterior = tecla;
}
