
LIBS= -llnp

CINC = -I. -I./liblnp
CFLAGS=-O2 -Wall -pedantic $(CINC)
LDFLAGS = -L./liblnp

TARGET = brickfsd
SRCS = brickfsd.c
OBJS=$(SRCS:.c=.o)

MAKEDEPEND = gcc -M $(CINC)

all: $(TARGET)

clean:
	rm -f *.o *~ *.bak $(TARGET)

realclean: clean
	rm -f .depend*

depend:
	$(MAKEDEPEND) $(SRCS) > .depend


$(TARGET): $(OBJS)
	gcc -o $(TARGET) $(OBJS) $(LDFLAGS) $(LIBS)

%.o: %.c
	gcc -o $*.o -c $*.c $(CFLAGS)
