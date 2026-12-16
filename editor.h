#ifndef EDITOR_H
#define EDITOR_H

#include <stdio.h>
#include <regex.h>
#include "command.h"

void regex_error(int code, const regex_t *regex);
int read_file(FILE *output, FILE *input, const struct Command *cmd, const regex_t *regex);

#endif
