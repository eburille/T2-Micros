#ifndef MEMORIA__H
#define MEMORIA__H

typedef struct {
	int preferida1_time;
	int preferida1_temp;
	int preferida1_etapas;
	int preferida1_ar;

	int preferida2_time;
	int preferida2_temp;
	int preferida2_etapas;
	int preferida2_ar;

}Memoria;

extern Memoria memoria_stm;

void ler_memoria();
void salvar_memoria();

#endif
