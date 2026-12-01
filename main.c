#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "calc.h"

int main(int wrdc, char *wrdst[])
{
	if (wrdc % 3 != 0 || wrdc<6 || strcmp(wrdst[wrdc - 2], "-k") != 0) { // проверка на кол-во элементов, а также проверка ключа
		printf("Пример: ./cmdcalc 41 + 33 -k 2\n");
		return 1;
	}

	char *endk;
	char *keytxt = wrdst[wrdc - 1]; // какой именно ключ, пр. 2
	long key = strtol(keytxt, &endk, 10); // превращем ключ в число
	if (endk == keytxt || *endk != '\0') {
		printf("Ключ должен быть целым числом\n");
		return 4;
	}

	int amount = wrdc / 3 - 1;
	long *results = malloc(amount * sizeof(long)); // делаем список, а маллок выделяет под amount ячеек sizeof памяти, куда может попасть только long

	if (results == NULL) {
		printf("Не удалось выделить память\n");
		return 5;
	}

	int status = trusted(wrdst, results, amount);
	if (status !=0) {
		free(results); // это чтобы для будущих выводов оно было свободно, если так не делать, то рано или поздно память закончится -- это оптимизация
		return status;	
	}
	
	for (int fn = 0; fn < amount; fn += 1) {
		printf("Ответ №%d: %ld --> %c\n", fn + 1, results[fn] - key, (char)(results[fn] - key));
	}
	
	finalstr(results, amount, key);

	free(results);
	return 0;
}
