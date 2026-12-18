#include <stdio.h>
#include "operations.h"

int main(int wrdc, char *wrdst[])
{
    if (wrdc != 3) { // имя проги, путь к файлу и одна команда
        fprintf(stderr, "Пример: ./sed_simplified input.txt '/^DEBUG/d'\n");
        return 1;
    }

    operation op;

    if (prepare_operation(wrdst[2], &op) != 0) { // разбираем команду и готовим регулярное выражение
        return 1;
    }

    int status = edit_file(wrdst[1], &op); // читаем файл, меняем строки и сохраняем результат

    free_operation(&op); // освобождаем то, что выделили для команды

    return status;
}
