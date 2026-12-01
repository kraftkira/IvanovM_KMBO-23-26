#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "calc.h"

int calculate (long left, char op, long right, long *res) {
	long primer;
	switch(op) {
		case '+':
			primer = left + right;
			*res = primer;
			return 0;
		case '-':
			primer = left - right;
			*res = primer;		
			return 0;
		case '*':
			primer = left * right;
			*res = primer;			
			return 0;
		case '%':
			if (right == 0) {
				printf("Невозможно получить остаток от нуля\nПопробуйте ввести другие данные\n");
				return 2; 
			}
			primer = left % right;
			*res = primer;			
			return 0;
		default:
			printf("Низвестный опперанд --> %c\nПопробуйте ввести другие данные\n", op);
			return 3;
		
	}
}

int trusted (char *wrdst[], long results[], int amount) { // первый элемент - наш список, в котором будут заменять
	for (int fn = 0; fn < amount; fn += 1) {
		int pos = 1 + 3 * fn; // то есть самый первый пример поз 1, а след уже 4, и так мы деламе цикл
		char *endl, *endr;
		long left = strtol(wrdst[pos], &endl, 10);
		long right = strtol(wrdst[pos + 2], &endr, 10);

		if (endl == wrdst[pos] || *endl != '\0' ||
		   endr == wrdst[pos + 2] || *endr != '\0') {
			printf("Введите только ЦЕЛЫЕ числа в примере");
			return 4;
		}
	
		if (strlen(wrdst[pos + 1]) != 1) {
			printf("Неизвестный операнд, пр.: + | - | %% | *\n");
			return 3;
		}
		char op = wrdst[pos + 1][0];

		int status = calculate(left, op, right, &results[fn]); // тут типо вызывается функция калькулейт, в ней будет внутри вызван элемент массива результс, в который поместится ответ, и так с каждым
		if (status != 0) {
			return status;
		}
	}
	return 0;
}


void finalstr (long results[], int amount, long key){
	printf("Результирующая строка: ");
	
	for (int fn = 0; fn < amount; fn += 1) {
		long code = results[fn] - key;
		char letter = (char)code;
		printf("%c", letter);
	}
	printf("\n");
}
