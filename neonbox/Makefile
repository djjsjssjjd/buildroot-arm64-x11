# NeonBox Makefile
# Compile with: make
# Or manually: clang -o neonbox neonbox.c -lSDL2 -lSDL2_ttf -lSDL2_image -lm

CC = clang
CFLAGS = -O2 -Wall -Wextra
LDFLAGS = -lSDL2 -lSDL2_ttf -lSDL2_image -lm

TARGET = neonbox
SRC = neonbox.c

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC) $(LDFLAGS)

clean:
	rm -f $(TARGET)

install: $(TARGET)
	install -Dm755 $(TARGET) $(PREFIX)/bin/$(TARGET)

.PHONY: all clean install
