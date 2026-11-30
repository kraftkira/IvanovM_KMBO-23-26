#ifndef CALC_H
#define CALC_H

int calculate (long left, char op, long right, long *res);
// тут в функцию помещаме левое/правое число, опперанд, а также адресс переменной, в которую типо запишет ответ

int trusted (char *wrdst[], long results[], int amount);
// проверка на целое число в левт и райт, а также на целый ключ или вызов его	

#endif
