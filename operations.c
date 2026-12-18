#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>
#include "operations.h"

// Делает копию строки, чтобы сохранить текст замены отдельно от argv.
static char *copy_text(const char *text, size_t length)
{
    char *copy = malloc(length + 1);

    if (copy == NULL) {
        fprintf(stderr, "Не удалось выделить память\n");
        return NULL;
    }

    memcpy(copy, text, length);
    copy[length] = '\0';
    return copy;
}

// Компилирует шаблон один раз, до обработки всех строк файла.
static int compile_pattern(const char *pattern, operation *op)
{
    int code = regcomp(&op->regex, pattern, REG_EXTENDED); // REG_EXTENDED включает синтаксис ERE

    if (code != 0) {
        char error[256];
        regerror(code, &op->regex, error, sizeof(error));
        fprintf(stderr, "Ошибка регулярного выражения: %s\n", error);
        return 1;
    }

    op->compiled = 1;
    return 0;
}

int prepare_operation(const char *command, operation *op)
{
    memset(op, 0, sizeof(*op)); // сначала обнуляем поля структуры

    if (command[0] == 's' && command[1] == '/') {
        char *pattern = (char *)command + 2; // после s/ начинается шаблон
        char *separator = strchr(pattern, '/'); // ищем, где заканчивается шаблон

        if (separator == NULL) {
            fprintf(stderr, "Неверная команда замены\n");
            return 1;
        }

        char *replacement = separator + 1; // после первого / начинается текст замены
        char *last_separator = strchr(replacement, '/');

        if (last_separator == NULL || last_separator[1] != '\0' || separator == pattern) {
            fprintf(stderr, "Неверная команда замены или пустой шаблон\n");
            return 1;
        }

        char *pattern_text = copy_text(pattern, (size_t)(separator - pattern));
        if (pattern_text == NULL) {
            return 1;
        }

        op->replacement = copy_text(replacement, (size_t)(last_separator - replacement));
        if (op->replacement == NULL) {
            free(pattern_text);
            return 1;
        }

        op->type = REPLACE_TEXT;

        int status = compile_pattern(pattern_text, op);
        free(pattern_text);

        if (status != 0) {
            free(op->replacement);
            op->replacement = NULL;
            return 1;
        }

        return 0;
    }

    if (command[0] == '/') {
        char *pattern = (char *)command + 1; // после первого / начинается шаблон
        char *separator = strchr(pattern, '/');

        if (separator == NULL || separator[1] != 'd' || separator[2] != '\0' || separator == pattern) {
            fprintf(stderr, "Неверная команда удаления или пустой шаблон\n");
            return 1;
        }

        char *pattern_text = copy_text(pattern, (size_t)(separator - pattern));
        if (pattern_text == NULL) {
            return 1;
        }

        op->type = DELETE_LINE;

        int status = compile_pattern(pattern_text, op);
        free(pattern_text);

        if (status != 0) {
            return 1;
        }

        return 0;
    }

    fprintf(stderr, "Неизвестная команда\n");
    return 1;
}

void free_operation(operation *op)
{
    if (op->compiled == 1) {
        regfree(&op->regex); // освобождаем память, которую занял regcomp
        op->compiled = 0;
    }

    free(op->replacement);
    op->replacement = NULL;
}

// Добавляет кусок текста в конец строки, при необходимости увеличивает память.
static int add_text(char **result, size_t *length, size_t *capacity,
                    const char *text, size_t text_length)
{
    if (text_length > (size_t)-1 - *length - 1) {
        return 1; // проверка переполнения размера
    }

    size_t need = *length + text_length + 1; // плюс один байт под конец строки

    if (need > *capacity) {
        size_t new_capacity = *capacity;

        if (new_capacity == 0) {
            new_capacity = 64;
        }

        while (new_capacity < need) {
            if (new_capacity > (size_t)-1 / 2) {
                new_capacity = need;
                break;
            }
            new_capacity *= 2;
        }

        char *new_result = realloc(*result, new_capacity);
        if (new_result == NULL) {
            fprintf(stderr, "Не удалось увеличить память для строки\n");
            return 1;
        }

        *result = new_result;
        *capacity = new_capacity;
    }

    memcpy(*result + *length, text, text_length);
    *length += text_length;
    (*result)[*length] = '\0';
    return 0;
}

// Записывает одну строку с учётом выбранной команды.
static int process_line(const char *line, size_t length, int has_newline,
                        operation *op, FILE *output)
{
    if (op->type == DELETE_LINE) {
        int code = regexec(&op->regex, line, 0, NULL, 0);

        if (code == 0) {
            return 0; // совпало — строку не записываем, значит она удаляется
        }

        if (code != REG_NOMATCH) {
            char error[256];
            regerror(code, &op->regex, error, sizeof(error));
            fprintf(stderr, "Ошибка поиска: %s\n", error);
            return 1;
        }

        if (fwrite(line, 1, length, output) != length) {
            perror("Ошибка записи");
            return 1;
        }

        if (has_newline && fputc('\n', output) == EOF) {
            perror("Ошибка записи");
            return 1;
        }

        return 0;
    }

    char *result = malloc(1);
    if (result == NULL) {
        fprintf(stderr, "Не удалось выделить память\n");
        return 1;
    }

    result[0] = '\0';
    size_t result_length = 0;
    size_t capacity = 1;
    size_t copy_pos = 0;
    size_t search_pos = 0;
    size_t skip_empty_pos = 0;
    int skip_empty = 0;
    int status = 0;

    while (search_pos <= length) {
        regmatch_t match[1];
        int flags = 0;

        if (search_pos > 0) {
            flags |= REG_NOTBOL; // ^ должен означать начало всей строки, а не её части
        }
        if (search_pos > 0 && search_pos < length) {
            flags |= REG_NOTEOL; // $ должен означать конец всей строки
        }

        int code = regexec(&op->regex, line + search_pos, 1, match, flags);

        if (code == REG_NOMATCH) {
            break;
        }

        if (code != 0) {
            char error[256];
            regerror(code, &op->regex, error, sizeof(error));
            fprintf(stderr, "Ошибка поиска: %s\n", error);
            status = 1;
            break;
        }

        size_t match_start = search_pos + (size_t)match[0].rm_so;
        size_t match_end = search_pos + (size_t)match[0].rm_eo;

        if (add_text(&result, &result_length, &capacity,
                     line + copy_pos, match_start - copy_pos) != 0) {
            status = 1;
            break;
        }

        if (match_start == match_end) {
            if (skip_empty == 1 && match_start == skip_empty_pos) {
                // пустое совпадение сразу после непустого пропускаем
                if (match_start == length) {
                    copy_pos = length;
                    break;
                }
            } else {
                if (add_text(&result, &result_length, &capacity,
                             op->replacement, strlen(op->replacement)) != 0) {
                    status = 1;
                    break;
                }

                if (match_start == length) {
                    copy_pos = length;
                    break;
                }
            }

            // При пустом совпадении копируем следующий байт и двигаемся дальше.
            if (add_text(&result, &result_length, &capacity,
                         line + match_start, 1) != 0) {
                status = 1;
                break;
            }

            copy_pos = match_start + 1;
            search_pos = match_start + 1;
            skip_empty = 0;
        } else {
            if (add_text(&result, &result_length, &capacity,
                         op->replacement, strlen(op->replacement)) != 0) {
                status = 1;
                break;
            }

            copy_pos = match_end;
            search_pos = match_end;
            skip_empty = 1;
            skip_empty_pos = match_end;
        }
    }

    if (status == 0) {
        if (add_text(&result, &result_length, &capacity,
                     line + copy_pos, length - copy_pos) != 0) {
            status = 1;
        }
    }

    if (status == 0 && fwrite(result, 1, result_length, output) != result_length) {
        perror("Ошибка записи");
        status = 1;
    }

    if (status == 0 && has_newline && fputc('\n', output) == EOF) {
        perror("Ошибка записи");
        status = 1;
    }

    free(result);
    return status;
}

int edit_file(const char *path, operation *op)
{
    FILE *input = fopen(path, "r"); // исходный файл открываем только для чтения

    if (input == NULL) {
        perror("Не удалось открыть исходный файл");
        return 1;
    }

    struct stat info;
    if (fstat(fileno(input), &info) != 0) {
        perror("Не удалось получить свойства файла");
        fclose(input);
        return 1;
    }

    size_t path_length = strlen(path);
    char *temp_path = malloc(path_length + sizeof(".tmpXXXXXX"));

    if (temp_path == NULL) {
        fprintf(stderr, "Не удалось выделить память\n");
        fclose(input);
        return 1;
    }

    snprintf(temp_path, path_length + sizeof(".tmpXXXXXX"), "%s.tmpXXXXXX", path);
    int temp_fd = mkstemp(temp_path); // создаём временный файл рядом с исходным

    if (temp_fd == -1) {
        perror("Не удалось создать временный файл");
        free(temp_path);
        fclose(input);
        return 1;
    }

    FILE *output = fdopen(temp_fd, "w"); // связываем файловый дескриптор с FILE*

    if (output == NULL) {
        perror("Не удалось открыть временный файл");
        close(temp_fd);
        unlink(temp_path);
        free(temp_path);
        fclose(input);
        return 1;
    }

    char *line = NULL;
    size_t line_capacity = 0;
    ssize_t line_length;
    int status = 0;

    while ((line_length = getline(&line, &line_capacity, input)) != -1) {
        int has_newline = 0;

        if (line_length > 0 && line[line_length - 1] == '\n') {
            has_newline = 1;
            line[line_length - 1] = '\0'; // убираем \n на время обработки
            line_length -= 1;
        }

        if (process_line(line, (size_t)line_length, has_newline, op, output) != 0) {
            status = 1;
            break;
        }
    }

    if (ferror(input)) {
        perror("Ошибка чтения исходного файла");
        status = 1;
    }

    free(line); // getline выделяет и увеличивает память для строки

    if (fclose(input) != 0) {
        perror("Ошибка закрытия исходного файла");
        status = 1;
    }

    if (status == 0 && fchmod(fileno(output), info.st_mode & 07777) != 0) {
        perror("Не удалось сохранить права файла");
        status = 1;
    }

    if (fclose(output) != 0) {
        perror("Ошибка закрытия временного файла");
        status = 1;
    }

    if (status == 0) {
        if (rename(temp_path, path) != 0) { // подменяем исходник только после успешной записи
            perror("Не удалось заменить исходный файл");
            status = 1;
        }
    }

    if (status != 0) {
        unlink(temp_path); // при ошибке удаляем временный файл, исходник не трогаем
    }

    free(temp_path);
    return status;
}
