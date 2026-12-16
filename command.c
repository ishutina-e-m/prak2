#include "command.h"
#include <stdio.h>
#include <string.h>

int parse_command(char *text, struct Command *cmd)
{
    cmd->replacement = NULL;

    if (strncmp(text, "s/", 2) == 0)
    {
        cmd->type = 's';
        cmd->pattern = text + 2;
    }
    else if (text[0] == '/')
    {
        cmd->type = 'd';
        cmd->pattern = text + 1;
    }
    else
    {
        fprintf(stderr, "Неизвестная команда\n");
        return 1;
    }

    char *separator = strchr(cmd->pattern, '/');

    if (separator == NULL)
    {
        fprintf(stderr, "Нет разделителя после шаблона\n");
        return 1;
    }

    if (separator == cmd->pattern)
    {
        fprintf(stderr, "Пустой шаблон поиска\n");
        return 1;
    }

    *separator = '\0';

    char *rest = separator + 1;

    if (cmd->type == 'd')
    {
        if (strcmp(rest, "d") != 0)
        {
            fprintf(stderr, "Ожидается команда /шаблон/d\n");
            return 1;
        }
    }
    else
    {
        char *end = strchr(rest, '/');

        if (end == NULL || end[1] != '\0')
        {
            fprintf(stderr, "Ожидается команда s/шаблон/текст/\n");
            return 1;
        }

        *end = '\0';
        cmd->replacement = rest;
    }

    return 0;
}
