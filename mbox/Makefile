# mbox Makefile - Termux/Bionic static build
CC = clang
CFLAGS = -O2 -Wall -Wextra -static -D_GNU_SOURCE
LDFLAGS = 
TARGET = mbox

SRCS = main.c lib.c applets_file.c applets_text.c applets_proc.c \
       applets_sys.c applets_fs.c applets_shell.c applets_misc.c applets_net.c
OBJS = $(SRCS:.c=.o)

PREFIX ?= /data/data/com.termux/files/usr

.PHONY: all clean install

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $^

%.o: %.c lib.h
	$(CC) $(CFLAGS) -c -o $@ $<

install: $(TARGET)
	install -Dm755 $(TARGET) $(PREFIX)/bin/$(TARGET)
	@echo "Installing symlinks..."
	@./install.sh $(PREFIX)/bin

clean:
	rm -f $(TARGET) $(OBJS)

test: $(TARGET)
	./$(TARGET) echo hello world
	./$(TARGET) ls -la
	./$(TARGET) pwd
	./$(TARGET) uname -a
