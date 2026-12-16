#include <stdio.h>
#include <stdlib.h>

int read_file(FILE *input)
{
    char *buffer = NULL;
    size_t size = 0;
    int result = 0;

    while (getline(&buffer, &size, input) != -1)
    {
        printf("%s", buffer);
    }

    if (ferror(input) || !feof(input))
    {
        fprintf(stderr, "Ошибка при чтении файла\n");
        result = 1;
    }

    free(buffer);

    return result;
}

int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        fprintf(stderr, "Неверное количество аргументов\n");
        fprintf(stderr, "Использование: %s файл команда\n", argv[0]);
        return 1;
    }

    const char *filename = argv[1];
    const char *command = argv[2];

    FILE *input = fopen(filename, "r");

    if (input == NULL)
    {
        perror("Не удалось открыть файл");
        return 1;
    }

    printf("Имя файла: %s\n", filename);
    printf("Полученная команда: %s\n", command);

    int result = read_file(input);

    if (fclose(input) != 0)
    {
        perror("Ошибка закрытия файла");
        return 1;
    }

    return result;
}
