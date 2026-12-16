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

int write_text(const char *text, size_t count)
{
	if (fwrite(text, 1, count, stdout) != count)
	{
		perror("Ошибка вывода");
		return 1;
	}
	return 0;
}

int replace_all(const char *line, const regex_t *regex, const char *replacement)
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
			return write_text(cursor, strlen(cursor));

		if (code != 0)
		{
			regex_error(code, regex);
			return 1;
		}

		// Выводим всё до найденного фрагмента.
		if (write_text(cursor, match.rm_so) != 0)
			return 1;

		int empty = (match.rm_so == match.rm_eo);
		// Пропускаем пустое совпадение сразу после непустого.
		if (!(empty && previous_nonempty && match.rm_so == 0))
		{
			if (write_text(replacement, replacement_length) != 0)
				return 1;
		}

		cursor += match.rm_eo;
		previous_nonempty = !empty;

		if (empty)
		{
			if (*cursor == '\0')
				return 0;

			// Продвигаемся на один байт, чтобы не зациклиться.
			if (write_text(cursor, 1) != 0)
				return 1;
			cursor++;
		}
	}
}

int read_file(FILE *input, const struct Command *cmd, const regex_t *regex)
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
			result = write_text(buffer, end);
		}
		else
		{
			result = replace_all(buffer, regex, cmd->replacement);
		}

		if (result != 0)
			break;

		// Сохраняем исходное окончание строки, если оно было.
		buffer[end] = saved;
		result = write_text(buffer + end, length - end);
		if (result != 0)
			break;
	}

	if (result == 0 && (ferror(input) || !feof(input)))
	{
		fprintf(stderr, "Ошибка чтения файла\n");
		result = 1;
	}

	if (fflush(stdout) != 0)
	{
		perror("Ошибка вывода");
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

	int result = read_file(input, &command, &regex);

	regfree(&regex);

	if (fclose(input) != 0)
	{
		perror("Ошибка закрытия файла");
		return 1;
	}

	return result;
}
