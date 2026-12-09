#ifndef MEMORIA__H
#define MEMORIA__H

typedef struct {
	int preferida1_time;
	int preferida1_temp;
	int preferida1_etapa;
	int preferida1_ar;
	int preferida1_etapas;

	int preferida2_time;
	int preferida2_temp;
	int preferida2_etapa;
	int preferida2_ar;
	int preferida2_etapas;
}Memoria;

extern Memoria memoria_stm;

Memoria ler_memoria();
Memoria salvar_memoria();

#endif
