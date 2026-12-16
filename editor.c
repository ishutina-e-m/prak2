#include "editor.h"
#include <stdlib.h>
#include <string.h>

void regex_error(int code, const regex_t *regex)
{
    char message[256];

    regerror(code, regex, message, sizeof(message));

    fprintf(stderr, "Ошибка регулярного выражения: %s\n", message);
}

static int write_text(FILE *output, const char *text, size_t count)
{
    if (fwrite(text, 1, count, output) != count)
    {
        perror("Ошибка вывода");
        return 1;
    }
    return 0;
}

static int replace_all(FILE *output, const char *line, const regex_t *regex, const char *replacement)
{
    const char *cursor = line;
    size_t replacement_length = strlen(replacement);
    int previous_nonempty = 0;

    while (1)
    {
        regmatch_t match;
        int flags = (cursor == line) ? 0 : REG_NOTBOL;
        int code = regexec(regex, cursor, 1, &match, flags);

        if (code == REG_NOMATCH)
            return write_text(output, cursor, strlen(cursor));

        if (code != 0)
        {
            regex_error(code, regex);
            return 1;
        }

        // Выводим всё до найденного фрагмента.
        if (write_text(output, cursor, match.rm_so) != 0)
            return 1;

        int empty = (match.rm_so == match.rm_eo);
        // Пропускаем пустое совпадение сразу после непустого.
        if (!(empty && previous_nonempty && match.rm_so == 0))
        {
            if (write_text(output, replacement, replacement_length) != 0)
                return 1;
        }

        cursor += match.rm_eo;
        previous_nonempty = !empty;

        if (empty)
        {
            if (*cursor == '\0')
                return 0;

            // Продвигаемся на один байт, чтобы не зациклиться.
            if (write_text(output, cursor, 1) != 0)
                return 1;
            cursor++;
        }
    }
}

int read_file(FILE *output, FILE *input, const struct Command *cmd, const regex_t *regex)
{
    char *buffer = NULL;
    size_t size = 0;
    int result = 0;
    ssize_t length;

    while ((length = getline(&buffer, &size, input)) != -1)
    {
        size_t end = length;
        if (end > 0 && buffer[end - 1] == '\n')
        {
            end--;
            if (end > 0 && buffer[end - 1] == '\r')
                end--;
        }

        char saved = buffer[end];
        buffer[end] = '\0';

        if (cmd->type == 'd')
        {
            int code = regexec(regex, buffer, 0, NULL, 0);
            if (code == 0)
                continue;

            if (code != REG_NOMATCH)
            {
                regex_error(code, regex);
                result = 1;
                break;
            }
            result = write_text(output, buffer, end);
        }
        else
        {
            result = replace_all(output, buffer, regex, cmd->replacement);
        }

        if (result != 0)
            break;

        // Сохраняем исходное окончание строки, если оно было.
        buffer[end] = saved;
        result = write_text(output, buffer + end, length - end);
        if (result != 0)
            break;
    }

    if (result == 0 && (ferror(input) || !feof(input)))
    {
        fprintf(stderr, "Ошибка чтения файла\n");
        result = 1;
    }

    if (result == 0 && (fflush(output) != 0 || ferror(output)))
    {
        perror("Ошибка вывода");
        result = 1;
    }

    free(buffer);
    return result;
}
