PKGS    = xcb xcb-keysyms xcb-cursor xcb-render
PREFIX ?= /usr/local
CFLAGS ?= -O2
override CFLAGS += -std=c11 -Wall -Wextra -MMD -MP $(shell pkg-config --cflags $(PKGS))
LDLIBS  = $(shell pkg-config --libs $(PKGS)) -lm

SRC = $(wildcard src/*.c)
OBJ = $(SRC:.c=.o)
BIN = QSWM

.PHONY: all clean install

all: $(BIN)

$(BIN): $(OBJ)
	$(CC) $(LDFLAGS) $(OBJ) -o $@ $(LDLIBS)

%.o: %.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

install: all
	install -d $(DESTDIR)$(PREFIX)/bin $(DESTDIR)$(PREFIX)/share/xsessions $(DESTDIR)$(PREFIX)/share/doc/qswm
	install -m 755 $(BIN) $(DESTDIR)$(PREFIX)/bin/$(BIN)
	install -m 644 packaging/qswm.desktop $(DESTDIR)$(PREFIX)/share/xsessions/qswm.desktop
	install -m 644 LICENSE $(DESTDIR)$(PREFIX)/share/doc/qswm/LICENSE

clean:
	rm -f $(OBJ) $(OBJ:.o=.d) $(BIN)

-include $(OBJ:.o=.d)
