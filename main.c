#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <regex.h>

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

void regex_error(int code, const regex_t *regex)
{
	char message[256];

	regerror(code, regex, message, sizeof(message));

	fprintf(stderr, "Ошибка регулярного выражения: %s\n", message);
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
		fprintf(stderr, "Ошибка чтения файла\n");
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

	regex_t regex;

	int code = regcomp(&regex, command.pattern, REG_EXTENDED);

	if (code != 0)
	{
		regex_error(code, &regex);
		return 1;
	}

	FILE *input = fopen(argv[1], "r");

	if (input == NULL)
	{
		perror("Не удалось открыть файл");
		regfree(&regex);
		return 1;
	}

	printf("Команда: %c\n", command.type);
	printf("Шаблон: %s\n", command.pattern);

	if (command.type == 's')
	{
		printf("Замена: \"%s\"\n", command.replacement);
	}

	int result = read_file(input);

	regfree(&regex);

	if (fclose(input) != 0)
	{
		perror("Ошибка закрытия файла");
		return 1;
	}

	return result;
}
