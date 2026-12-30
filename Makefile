# .DEFAULT_GOAL := all

CC = gcc

CDIR = src
IDIR = include
BDIR = build

CFLAGS := -Wall -Wextra -I$(IDIR) -I/usr/include/libdrm -pthread -O3 
DEBUG_FLAGS := -Wall -Wextra -I/usr/include/libdrm -g -pthread
LDLIBS := -lm -lpam -ldrm

TARGET = fbi-dm
DEPS = $(wildcard $(IDIR)/*.h)
SRCS = $(wildcard $(CDIR)/*.c)
OBJS = $(SRCS:$(CDIR)/%.c=$(BDIR)/%.o)

# Auto-generated header dependencies (-MMD -MP), so touching a header
# only rebuilds the objects that actually include it.
DEPFILES = $(OBJS:.o=.d)

all: $(TARGET)

.PHONY: all debug clean install uninstall

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(BDIR)/%.o: $(CDIR)/%.c | $(BDIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

$(BDIR):
	mkdir -p $(BDIR)

-include $(DEPFILES)

debug:
	$(MAKE) clean
	$(MAKE) CFLAGS="$(DEBUG_FLAGS)" $(TARGET)

clean:
	rm -rf $(BDIR)
	rm -f $(CDIR)/*.o
	rm -f $(TARGET)

uninstall:
	rm -f /usr/bin/fbi-dm
	rm -rf /etc/fbi-dm
	rm -f /usr/lib/systemd/system/fbi-dm@.service

install:
	install -Dm755 fbi-dm /usr/bin/fbi-dm
	install -Dm644 res/config.ini /etc/fbi-dm/config.ini
	install -Dm644 res/fbi-dm@.service /usr/lib/systemd/system/fbi-dm@.service
	install -dm755 /etc/fbi-dm/img
	cp -rf img/. /etc/fbi-dm/img/