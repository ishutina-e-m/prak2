CC = cc
CFLAGS = -Wall -Wextra -std=gnu11
TARGET = sed_simplified
SOURCES = main.c command.c editor.c
OBJECTS = $(SOURCES:.c=.o)

.PHONY: all clean test

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJECTS): command.h
main.o editor.o: editor.h

clean:
	rm -f $(OBJECTS) $(TARGET)

test: $(TARGET)
	@set -e; dir=$$(mktemp -d); \
	trap 'rm -rf "$$dir"' EXIT; \
	printf 'id=12 x=3\nDEBUG 7\nEnd' > "$$dir/input"; \
	./$(TARGET) "$$dir/input" 's/[0-9]+/N/'; \
	printf 'id=N x=N\nDEBUG N\nEnd' > "$$dir/expected"; \
	diff -u "$$dir/expected" "$$dir/input"; \
	./$(TARGET) "$$dir/input" '/^DEBUG/d'; \
	printf 'id=N x=N\nEnd' > "$$dir/expected"; \
	diff -u "$$dir/expected" "$$dir/input"; \
	echo 'Замена и удаление проверены'
