.POSIX:
#PHONY became POSIX in 2024, implementations missing PHONY will just ignore it.
# gcc -Dmacro_name=definition for test when they get implemented.
.PHONY: clean all install install-man install-psmem

CC = cc
CFLAGS = -O2 -g -Wall -Werror -Wextra -Winit-self -Wuninitialized -pedantic -ansi -D_DEFAULT_SOURCE -Wunreachable-code -Wconversion
OBJS = smaps.o psmem.o output.o prog_table.o string.o

DESTDIR = 
PREFIX = /usr/local
MANDIR = $(PREFIX)/share/man
BINDIR = $(PREFIX)/bin

all: psmem

install: install-man install-psmem

install-man:
	mkdir -p $(DESTDIR)$(MANDIR)/man1
	install -m644 psmem.1 $(DESTDIR)$(MANDIR)/man1/.

install-psmem: psmem
	mkdir -p $(DESTDIR)$(BINDIR)
	install -m755 psmem $(DESTDIR)$(BINDIR)/.

psmem: $(OBJS)
	$(CC) $(CFLAGS) -o psmem $(OBJS)

$(OBJS): psmem.h Makefile

clean:
	-rm -f $(OBJS) psmem
