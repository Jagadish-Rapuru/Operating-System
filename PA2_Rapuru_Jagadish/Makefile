CC = gcc
CFLAGS = -Wall -pthread
TARGET = threaded_sum

$(TARGET): $(TARGET).c
	$(CC) $(CFLAGS) -o $(TARGET) $(TARGET).c

clean:
	rm -f $(TARGET)