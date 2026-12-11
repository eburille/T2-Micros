
#include "air_flyer.h"
#include "teclado.h"
#include <stdio.h>
#include "lcd.h"
#include "led_aviso.h"
#include "porta.h"
#include "memoria.h"
#include "timer.h"
#include "pwm.h"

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
#define TECLA_VIRAR      '#'


#define DESLIGADO          0 //estado onde a maquina está desligada
#define CONFIGURANDO       1 //estado onde a maquina está sendo escolhido o modo de funcionamento
#define OPERANDO           2 //estado onde a maquina está operando
#define PAUSADO      	   3 //estado onde a maquina está pausada
#define ESCOLHENDO_RECEITA 4 //estado onde está selecionando a receita
#define EDITA_PREFERIDO    5 //estado onde está editando as receitas preferidas
#define PRE_AQUECIMENTO    6 //estado onde está pre aquecendo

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
static int vento_desejado = 0;
static int pagina_receita = 0; // 0, 1 ou 2
static int receita_selecionada = -1; // receitas vao do indice 0 a 6
static int metade_avisada = 0; //vira 1 assim que o led de metade for ligado nesse cozimento
static int porta_aberta_anterior = 0; //estado da porta na rodada anterior do loop, pra detectar abriu/fechou
static int pausado_pela_porta = 0; //1 quando o PAUSADO atual foi causado pela porta aberta (nao pelo botao power)
static int flag_2min = 0;

static char *nomes_receitas[9] = {
	"Batata Palito",
	"Coxinha Frango",
	"Carne",
	"Camarao",
	"Pao de Queijo",
	"Pizza",
	"Vegetais",
	"Preferido 1",
	"Preferido 2"
};

// 0 - 7 = receitas padrão             8 - 9 = Receitas preferidas
int times_receitas[9]  = {240, 300, 300, 120, 180, 60, 180, 0, 0};
int temps_receitas[9]  = {200, 200, 180, 160, 160, 180, 180, 0, 0};
int virar_receitas[9]  = {1, 1, 1, 1, 0, 0, 1, 0, 0}; //1 = essa receita precisa virar na metade, 0 = nao precisa
int ar_receitas[10]     = {90, 90, 80, 80, 80, 80, 60, 0, 0, 80};

char edit_pref_index = 1;

static int ler_temperatura (){

	uint32_t val = HAL_ADC_GetValue(&hadc1);
	return 20 + val*200/4095; //converte pra faixa de 20 graus a 220

}

/* Liga o led de aviso quando o cozimento de uma receita pre-programada
   (receita_selecionada >= 0) chega na metade do tempo original (time_desejado),
   mas so para as receitas marcadas com virar_receitas[idx] == 1 (que precisam
   ser viradas na metade do preparo). So dispara uma vez por cozimento, por
   causa da flag metade_avisada. */
static void verifica_metade_receita(){

	if (!metade_avisada && receita_selecionada >= 0
			&& virar_receitas[receita_selecionada] == 1
			&& time_restante <= time_desejado/2){
		liga_led_aviso();
		metade_avisada = 1;
	}
}

//escreve no lcd as informacoes baseado no estado em que está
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
	else if (estado_atual == EDITA_PREFERIDO){
		int ar = ar_receitas[6 + edit_pref_index];
		int vira = virar_receitas[6 + edit_pref_index];
		int temperatura = temps_receitas[6 + edit_pref_index];
		int min = times_receitas[6 + edit_pref_index] / 60;
		int seg = times_receitas[6 + edit_pref_index] % 60;
		snprintf(linha1, sizeof(linha1), "%d-AR:%3d etap:%d", edit_pref_index, ar, vira);
		snprintf(linha2, sizeof(linha2), "T:%3dC  %3d:%02d  ", temperatura, min, seg);
	}
	else if (estado_atual == PRE_AQUECIMENTO){
		int min = time_restante / 60;
		int seg = time_restante % 60;
		snprintf(linha1, sizeof(linha1), "Aquecendo       ");
		snprintf(linha2, sizeof(linha2), "T:%3dC  %3d:%02d  ", temp_atual, min, seg);
	}


	lcd_cmd(PRIMEIRA_LINHA);
	envia_string(linha1);

	lcd_cmd(SEGUNDA_LINHA);
	envia_string(linha2);
}

// salva as receitas preferidas no buffer `memoria_stm` e chama a função que escreve o buffer na memoria não volátil
void salva_preferidos(){
	memoria_stm.preferida1_time    = times_receitas[7];
	memoria_stm.preferida1_temp    = temps_receitas[7];
	memoria_stm.preferida1_etapas  = virar_receitas[7];
	memoria_stm.preferida1_ar      = ar_receitas[7];
	memoria_stm.preferida2_time    = times_receitas[8];
	memoria_stm.preferida2_temp    = temps_receitas[8];
	memoria_stm.preferida2_etapas  = virar_receitas[8];
	memoria_stm.preferida2_ar      = ar_receitas[8];

	salvar_memoria();
}

//le as informacoes das receitas preferidas da memoria nao volatil e atribuiu nos arrays de receitas cuidando o intervalo de valores
void le_preferidos(){
	ler_memoria();

	times_receitas[7] = memoria_stm.preferida1_time;
	if (times_receitas[7] < 0 || times_receitas[7] > 7200){
		times_receitas[7] = 0;
	}
	temps_receitas[7] = memoria_stm.preferida1_temp;
	if (temps_receitas[7] < 0 || temps_receitas[7] > 220){
		temps_receitas[7] = 0;
	}
	virar_receitas[7] = memoria_stm.preferida1_etapas;
	if (virar_receitas[7] < 0 || virar_receitas[7] > 1){
		virar_receitas[7] = 0;
	}
	ar_receitas[7]    = memoria_stm.preferida1_ar;
	if (ar_receitas[7] < 0 || ar_receitas[7] > 100){
		ar_receitas[7] = 0;
	}
	times_receitas[8] = memoria_stm.preferida2_time;
	if (times_receitas[8] < 0 || times_receitas[8] > 7200){
			times_receitas[8] = 0;
	}
	temps_receitas[8] = memoria_stm.preferida2_temp;
	if (temps_receitas[8] < 0 || temps_receitas[8] > 220){
		temps_receitas[8] = 0;
	}
	virar_receitas[8] = memoria_stm.preferida2_etapas;
	if (virar_receitas[8] < 0 || virar_receitas[8] > 1){
		virar_receitas[8] = 0;
	}
	ar_receitas[8]    = memoria_stm.preferida2_ar;
	if (ar_receitas[8] < 0 || ar_receitas[8] > 100){
		ar_receitas[8] = 0;
	}
}

//controlador proporcional para a temperatura
void controla_temp(){
	int erro = temp_desejada - temp_atual;
	int pwm;
	if (erro <= 0){
		set_pwm_cozimento(0);
		return;
	}
	pwm = (int) erro / 2;
	set_pwm_cozimento(pwm);
}

//loop principal do programa
void air_flyer_loop(){

	char tecla = ler_teclado();
	int nova_temp = ler_temperatura();
	char estado_anterior;

	//le a temperatura
	if (nova_temp != temp_atual){
		temp_atual = nova_temp;
		if (estado_atual == OPERANDO || estado_atual == PAUSADO || estado_atual == PRE_AQUECIMENTO){
			atualizar_lcd = 1; //flag que indica que pode atuaalizar o lcd
		}
	}

	if (estado_atual == OPERANDO){
		if (receita_selecionada == -1){
			set_pwm_ventilacao(80);
		}else{
			set_pwm_ventilacao(ar_receitas[receita_selecionada]);
		}
		controla_temp();
	}else if (estado_atual == PRE_AQUECIMENTO){
		controla_temp();
		if (periodo_concluido == TEMPO_CONCLUIDO){
			if ((temp_desejada - temp_atual) <= 0){
				estado_atual = OPERANDO;
				atualizar_lcd = 1;
				set_pwm_ventilacao(100);
			}
		}
	}else{
		set_pwm_ventilacao(0);
		set_pwm_cozimento(0);
	}

	int porta_aberta_agora = porta_esta_aberta();
	if (porta_aberta_agora ){ //a porta acabou de abrir
		desliga_led_aviso(); //se o aviso de metade estiver aceso, apaga
		if (estado_atual == OPERANDO || estado_atual == PRE_AQUECIMENTO){
			estado_anterior = estado_atual;
			pause_temporizador();
			estado_atual = PAUSADO; //pausa automaticamente enquanto a porta estiver aberta
			pausado_pela_porta = 1;
			atualizar_lcd = 1;
		}
	}
	else if (!porta_aberta_agora ){ //a porta acabou de fechar
		if (pausado_pela_porta){ //so despausa sozinho se quem pausou foi a porta (nao um pause manual no power)
			estado_atual = estado_anterior;
			pausado_pela_porta = 0;
			atualizar_lcd = 1;
			start_temporizador();
		}
	}
	porta_aberta_anterior = porta_aberta_agora;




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
				desliga_led_aviso(); //se desligou no meio de um cozimento, apaga o aviso
			}

		}
	}
	else if (tecla_anterior == TECLA_POWER){ //soltou o botao power
		if (!acabou_de_ligar && !acabou_de_pausar){
			if (estado_atual == CONFIGURANDO && time_desejado >0){ //so inicia a operacao se o tempo desejado for maior que 0
				time_restante = time_desejado; //ao iniciar, o tempo restante é o tempo desejado
				estado_atual = PRE_AQUECIMENTO; //inicia o funcionamento
				atualizar_lcd = 1;
				metade_avisada = 0; //novo cozimento comecando: reseta o aviso de metade
				desliga_led_aviso();
				temporizador(20 * 1000);
			}
			else if (estado_atual == PAUSADO){
				set_pwm_ventilacao(100);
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
						temp_desejada += 5; //incrementa temperatura de 5 em 5, limitando em 220
						receita_selecionada = -1;
						atualizar_lcd = 1;
					} break;

				case TECLA_TEMP_MENOS:
				    if (temp_desejada >= 25){
				    	temp_desejada -=5; //decrementa temperatura de 5 em 5, limitando em 20
				    	receita_selecionada = -1;
				    	atualizar_lcd = 1;
				    }break;

				case TECLA_TIME_MAIS:
				    if (time_desejado <= 7170){
				    	time_desejado +=30; //incrementa tempo de 30 em 30 segundos, limitando em 2horas
				    	receita_selecionada = -1;
					    atualizar_lcd = 1;
				    }break;

				case TECLA_TIME_MENOS:
					if (time_desejado >= 30){
						time_desejado -=30;
						receita_selecionada = -1;
						atualizar_lcd = 1;
				}break;

				case TECLA_MAIS_2MIN:
					if (time_desejado <= 7080){ //limita em 2horas
						time_restante = 120; //+2 minutos de uma vez
						temp_desejada = 180;
						receita_selecionada = -1; //deixou de ser a receita selecionada
						atualizar_lcd = 1;
						estado_atual = OPERANDO;
						flag_2min = 1;
					} break;

				case TECLA_RECEITAS:
					pagina_receita = 0;
					estado_atual = ESCOLHENDO_RECEITA;
					atualizar_lcd= 1;
					break;


				case TECLA_PREF_1:     /* carrega preferido 1 */
					receita_selecionada = 7;
					temp_desejada = temps_receitas[7];
					time_desejado = times_receitas[7];
					atualizar_lcd = 1;
					break;

				case TECLA_PREF_2:     /* carrega preferido 2 */
					receita_selecionada = 8;
					temp_desejada = temps_receitas[8];
					time_desejado = times_receitas[8];
					atualizar_lcd = 1;
					break;

				case TECLA_EDIT_OK:    /* edita/salva preferido */
					estado_atual = EDITA_PREFERIDO;
					edit_pref_index = 1;
					atualizar_lcd = 1;
					break;

				case TECLA_VENT_MAIS:   /* +10%  */ break;
					break;

				case TECLA_VENT_MENOS:  /* -10%  */ break;
					break;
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

		}else if (estado_atual == EDITA_PREFERIDO){ //atualiza as informacoes do preferido dependendo da tecla pressionada
			switch (tecla){
				case TECLA_VENT_MAIS:
					if (ar_receitas[edit_pref_index + 6] >= 100){break;}
					ar_receitas[edit_pref_index + 6] = ar_receitas[edit_pref_index + 6] + 10;
					break;

				case TECLA_VENT_MENOS:
					if (ar_receitas[edit_pref_index + 6] <= 0){break;}
					ar_receitas[edit_pref_index + 6] = ar_receitas[edit_pref_index + 6] - 10;
					break;

				case TECLA_TEMP_MAIS:
					if (temps_receitas[edit_pref_index + 6] >= 220){break;}
					temps_receitas[edit_pref_index + 6] = temps_receitas[edit_pref_index + 6] + 5;
					break;

				case TECLA_TEMP_MENOS:
					if (temps_receitas[edit_pref_index + 6] <= 20){break;}
					temps_receitas[edit_pref_index + 6] = temps_receitas[edit_pref_index + 6] - 5;
					break;

				case TECLA_TIME_MAIS:
					if (times_receitas[edit_pref_index + 6] >= 7200){break;}
					times_receitas[edit_pref_index + 6] = times_receitas[edit_pref_index + 6] + 30;
					break;

				case TECLA_TIME_MENOS:
					if (times_receitas[edit_pref_index + 6] <= 0){break;}
					times_receitas[edit_pref_index + 6] = times_receitas[edit_pref_index + 6] - 30;
					break;

				case TECLA_EDIT_OK:
					salva_preferidos();
					estado_atual = CONFIGURANDO;
					break;

				case TECLA_PREF_1:
					edit_pref_index = 1;
					break;

				case TECLA_PREF_2:
					edit_pref_index = 2;
					break;

				case TECLA_VIRAR:
					if (virar_receitas[edit_pref_index + 6] == 0){
						virar_receitas[edit_pref_index + 6] = 1;
					}else{
						virar_receitas[edit_pref_index + 6] = 0;
					}
					break;

				default: break;


			}
			atualizar_lcd = 1;
		}else if (estado_atual == OPERANDO && flag_2min == 1){
			switch (tecla){
				case TECLA_MAIS_2MIN:
					time_restante += 120;
					if (time_restante >= 2*60*60){
						time_restante = 2*60*60;
					}
			}
		}
	}



	if (estado_atual == OPERANDO) {
	    if ((HAL_GetTick() - ultimo_tick_1s) >= 1000) {
	        ultimo_tick_1s += 1000; //para nao acumular atraso deifne sempre como 1s

	        if (time_restante > 0) {
	            time_restante--;
	            atualizar_lcd = 1;
	            verifica_metade_receita();
	        }
	        else{ //terminou a contagem
	        	estado_atual = CONFIGURANDO;
	        	flag_2min = 0;
	        	receita_selecionada = -1;
	        	atualizar_lcd = 1;
	        	metade_avisada = 0;
	        	desliga_led_aviso();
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
