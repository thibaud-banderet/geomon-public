CC = arm-linux-gnueabihf-gcc

CFLAGS =

BUILDDIR = build
SRCDIR = src

EXECUTABLE = gm_base_station_bbb
SRCS = $(wildcard $(SRCDIR)/*.c)
OBJS = $(patsubst $(SRCDIR)/%.c,$(BUILDDIR)/%.o,$(SRCS))

.PHONY: all
all: dir $(EXECUTABLE)

LIBS = -lpthread -lcurl -lrt

dir:
	mkdir -p $(BUILDDIR)

$(EXECUTABLE): $(OBJS)
	$(CC) $(CFLAGS) $^ -o $@ $(LIBS)

$(OBJS): $(BUILDDIR)/%.o : $(SRCDIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@ $(LIBS)

clean:
	rm -f $(BUILDDIR)/*.o $(EXECUTABLE)
