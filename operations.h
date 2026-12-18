#ifndef OPERATIONS_H
#define OPERATIONS_H

#include <regex.h>

#define DELETE_LINE 1
#define REPLACE_TEXT 2

typedef struct {
    int type;               // какая команда выбрана: удаление или замена
    regex_t regex;          // сюда regcomp сохраняет готовое регулярное выражение
    char *replacement;      // текст, которым будем заменять совпадения
    int compiled;           // 1, если регулярное выражение уже подготовлено
} operation;

int prepare_operation(const char *command, operation *op);
void free_operation(operation *op);
int edit_file(const char *path, operation *op);

#endif
