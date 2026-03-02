PREFIX  ?= /usr/local
DESTDIR ?=

install_dir = $(DESTDIR)$(PREFIX)
install_bin_dir = $(install_dir)/bin
install_systemd_dir = $(install_dir)/lib/systemd/system
install_modules_dir = /etc/modules-load.d

DEBUG ?= 0

CC      ?= gcc
CFLAGS  ?=
LDFLAGS ?=

CFLAGS 	+= -Wall -Wextra -Werror
LDFLAGS += -lpthread

ifeq ($(DEBUG),1)
  CFLAGS += -O0 -g -ggdb -gdwarf
else
  CFLAGS += -O2 -DNDEBUG
endif

BUILDDIR := .build

TARGET := vi-ddcci
SRCS := vi-ddcci.c

.phony: all build clean rebuild install
all: build

$(BUILDDIR):
	@[ -d $@ ] || mkdir -p $@

$(BUILDDIR)/$(TARGET): $(SRCS) | $(BUILDDIR)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^

build: $(BUILDDIR)/$(TARGET)

clean:
	@[ ! -d $(BUILDDIR) ] || rm -rf $(BUILDDIR)

rebuild: clean build

install: build
	@install -CDvm 755 $(BUILDDIR)/$(TARGET) $(install_bin_dir)
	@install -CDvm 755 env/vi-ddcci-configure $(install_bin_dir)
	@install -CDvm 664 env/vi-ddcci-configure.service $(install_systemd_dir)
	@install -CDvm 664 env/vi-ddcci.conf $(install_modules_dir)
	systemctl enable vi-ddcci-configure.service
	systemctl daemon-reload
