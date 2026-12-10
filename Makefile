CC = gcc
CFLAGS ?= -O2 -g
WARNINGS = -Wall -Wextra -Werror

.PHONY: all clean
all: libfakebattery.so

libfakebattery.so: fakebattery.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARNINGS) -fPIC -shared $(LDFLAGS) -o $@ $< -ldl -pthread

clean:
	rm -f libfakebattery.so
