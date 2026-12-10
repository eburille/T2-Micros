#include "memoria.h"

#include "stm32f1xx_hal.h"
#include "stm32f1xx_hal_flash.h"
#include "stm32f1xx_hal_flash_ex.h"

#define FLASH_USER_ADDR  0x0800FC00

Memoria memoria_stm = {};

void salvar_memoria(){
	HAL_FLASH_Unlock();

	FLASH_EraseInitTypeDef eraseInit;
	uint32_t pageError = 0;

	eraseInit.TypeErase   = FLASH_TYPEERASE_PAGES;
	eraseInit.PageAddress = FLASH_USER_ADDR;
	eraseInit.NbPages     = 1;

	HAL_FLASHEx_Erase(&eraseInit, &pageError); // apaga a page inteira antes de escrever

	uint32_t *dados   = (uint32_t *)&memoria_stm;
	uint16_t numWords = sizeof(Memoria) / 4;   // 10 ints = 10 words (40 bytes)

	for (uint16_t i = 0; i < numWords; i++) {
	    HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, FLASH_USER_ADDR + (i * 4), dados[i]);
	}

	HAL_FLASH_Lock();
}

void ler_memoria(){
	uint32_t *flashPtr = (uint32_t *)FLASH_USER_ADDR;
	uint32_t *destino  = (uint32_t *)&memoria_stm;
	uint16_t numWords  = sizeof(Memoria) / 4;

	for (uint16_t i = 0; i < numWords; i++) {
		destino[i] = flashPtr[i];
	}

}
