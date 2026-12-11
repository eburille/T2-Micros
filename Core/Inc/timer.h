#ifndef TIMER__H
#define TIMER__H

#define TEMPO_CONCLUIDO    0
#define TEMPO_N_CONCLUIDO  1

extern int periodo_concluido;

void delay_ms(int ms);
void temporizador(int ms);
void delay_ms(int meio_ms);
void pause_temporizador();
void start_temporizador();

#endif
