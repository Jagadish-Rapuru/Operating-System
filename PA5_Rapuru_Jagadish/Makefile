# Compiler and Flags
CC = gcc
CFLAGS = -Wall 

# Source and Object Files
SRC = myfs.c
OBJ = myfs.o

# Target Binary
TARGET = myfs

# Default Rule to Build the Target
$(TARGET): $(OBJ)
	$(CC) -o $@ $^ $(CFLAGS)

# Rule for Building Object Files
%.o: %.c
	$(CC) -c -o $@ $< $(CFLAGS)

# Clean Rule
.PHONY: clean
clean:
	rm -f *.o $(TARGET)

# Test Rule (Optional)
.PHONY: test
test: $(TARGET)
	./$(TARGET)
