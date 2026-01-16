# Makefile for Simple Shell


CC = gcc

CFLAGS = -Wall -Wextra -pedantic -std=c99


SRC = simpleshell.c


OBJ = $(SRC:.c=.o)


EXEC = simpleshell


all: $(EXEC)


$(EXEC): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^


%.o: %.c
	$(CC) $(CFLAGS) -c $<


clean:
	rm -f $(OBJ) $(EXEC)


rebuild: clean all


.PHONY: all clean rebuild