CC = gcc
FLEX = flex
BISON = bison
BISONFLAGS = -Wall -Werror=conflicts-sr -Werror=conflicts-rr
SRCDIR = src
INCDIR = include
LIBDIR = lib
CFLAGS = -Wall -Wextra -I$(INCDIR) -I.
LDLIBS = -ltds -lgci
OBJS = alex.o asin.tab.o principal.o
HEADERS = $(INCDIR)/header.h $(INCDIR)/libtds.h $(INCDIR)/libgci.h

.PHONY: all clean
all: cmc

cmc: $(OBJS) $(LIBDIR)/libtds.a $(LIBDIR)/libgci.a
	$(CC) $(LDFLAGS) $(OBJS) -L$(LIBDIR) $(LDLIBS) -o $@

principal.o: $(SRCDIR)/principal.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

alex.o: alex.c asin.tab.h $(HEADERS)
	$(CC) $(CFLAGS) -c alex.c -o $@

asin.tab.o: asin.tab.c asin.tab.h $(HEADERS)
	$(CC) $(CFLAGS) -c asin.tab.c -o $@

alex.c: $(SRCDIR)/alex.l asin.tab.h
	$(FLEX) -o $@ $<

asin.tab.c asin.tab.h &: $(SRCDIR)/asin.y
	$(BISON) $(BISONFLAGS) -d -o asin.tab.c $<

clean:
	rm -f cmc alex.c asin.tab.c asin.tab.h *.o
