#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct Command
{
	char type;
	char *pattern;
	char *replacement;
};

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
		fprintf(stderr, "Использование: %s файл команда\n", argv[0]);
		return 1;
	}

	struct Command command;

	if (parse_command(argv[2], &command) != 0)
	{
		return 1;
	}

	FILE *input = fopen(argv[1], "r");

	if (input == NULL)
	{
		perror("Не удалось открыть файл");
		return 1;
	}

	printf("Команда: %c\n", command.type);
	printf("Шаблон: %s\n", command.pattern);

	if (command.type == 's')
	{
		printf("Замена: \"%s\"\n", command.replacement);
	}

	int result = read_file(input);

	if (fclose(input) != 0)
	{
		perror("Ошибка закрытия файла");
		return 1;
	}

	return result;
}
