CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -pedantic
LDFLAGS = 
TARGET = tedit
SOURCES = main.c terminal.c buffer.c editor.c command.c syntax.c config.c
OBJECTS = $(SOURCES:.c=.o)
HEADERS = terminal.h buffer.h editor.h command.h syntax.h config.h

.PHONY: all clean install

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $(TARGET) $(LDFLAGS)

%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)

install: $(TARGET)
	cp $(TARGET) /usr/local/bin/

