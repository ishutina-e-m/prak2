#ifndef COMMAND_H
#define COMMAND_H

struct Command
{
    char type;
    char *pattern;
    char *replacement;
};

int parse_command(char *text, struct Command *cmd);

#endif
