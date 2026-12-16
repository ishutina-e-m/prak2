#include "command.h"
#include "editor.h"
#include <unistd.h>
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Создаём временный файл рядом с исходным, чтобы rename работал
// в пределах одной файловой системы.
static int update_file(const char *path, const struct Command *cmd, const regex_t *regex)
{
    struct stat info;
    if (lstat(path, &info) != 0)
    {
        perror("Не удалось проверить файл");
        return 1;
    }
    if (!S_ISREG(info.st_mode))
    {
        fprintf(stderr, "Укажите обычный файл без символической ссылки\n");
        return 1;
    }

    FILE *input = fopen(path, "r");
    if (input == NULL)
    {
        perror("Не удалось открыть файл");
        return 1;
    }

    const char *slash = strrchr(path, '/');
    size_t prefix = slash ? (size_t)(slash - path) + 1 : 0;
    const char suffix[] = ".sed-XXXXXX";
    char *temp = malloc(prefix + sizeof(suffix));
    if (temp == NULL)
    {
        perror("Не удалось выделить память");
        fclose(input);
        return 1;
    }
    memcpy(temp, path, prefix);
    memcpy(temp + prefix, suffix, sizeof(suffix));

    int fd = mkstemp(temp);
    if (fd == -1)
    {
        perror("Не удалось создать временный файл");
        free(temp);
        fclose(input);
        return 1;
    }

    FILE *output = fdopen(fd, "w");
    int result = 1;
    if (output == NULL)
    {
        perror("Не удалось открыть поток записи");
        close(fd);
    }
    else
    {
        result = read_file(output, input, cmd, regex);
        if (result == 0 && fchmod(fd, info.st_mode & 0777) != 0)
        {
            perror("Не удалось сохранить права доступа");
            result = 1;
        }
        if (fclose(output) != 0)
        {
            perror("Ошибка закрытия временного файла");
            result = 1;
        }
    }

    if (fclose(input) != 0)
    {
        perror("Ошибка закрытия исходного файла");
        result = 1;
    }

    // До этой точки исходный файл остаётся без изменений.
    if (result == 0 && rename(temp, path) != 0)
    {
        perror("Не удалось заменить исходный файл");
        result = 1;
    }
    if (result != 0 && unlink(temp) != 0)
        perror("Не удалось удалить временный файл");

    free(temp);
    return result;
}

int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        fprintf(stderr, "Использование: %s файл команда\n", argv[0]);
        return 1;
    }

    struct Command command;

    if (parse_command(argv[2], &command) != 0)
    {
        return 1;
    }

    regex_t regex;

    int code = regcomp(&regex, command.pattern, REG_EXTENDED);

    if (code != 0)
    {
        regex_error(code, &regex);
        return 1;
    }

    int result = update_file(argv[1], &command, &regex);
    regfree(&regex);
    return result;
}
