include mk/wildcard-rec.mk

CC := clang
CFLAGS ?=
LDLIBS ?=
BUILDDIR = .build
TARGETDIR =

CFLAGS += -std=gnu17 -fmacro-backtrace-limit=0

ifeq ($(NDEBUG),1)
  CFLAGS += -O2 -DNDEBUG
  TARGETDIR = release
else
  CFLAGS += -O0 -g -ggdb
  TARGETDIR = debug
endif

CFLAGS += --gcc-install-dir=/usr/lib/gcc/x86_64-linux-gnu/11
CFLAGS += -Wall -Wextra -Wno-unused -Wno-unused-parameter
CFLAGS += -Werror

TARGET ?= vi-ddcci
OUTDIR  = $(BUILDDIR)/$(TARGETDIR)
SRCDIR := src

OBJS  = $(OUTDIR)/$(TARGET).o
OBJS += $(patsubst %.c,$(OUTDIR)/%.o,$(call wildcard-rec,$(SRCDIR)/**.c))
DEPS  = $(patsubst %.o,%.d,$(OBJS))

CFLAGS += -I$(SRCDIR)
CFLAGS += -D_GNU_SOURCE -D_DEFAULT_SOURCE
CFLAGS += -MMD -MP

$(OUTDIR)/%.o: %.c
	@mkdir -p "${@D}"
	$(CC) -o $@ -c $< $(CFLAGS)

$(OUTDIR)/$(TARGET): $(OBJS)
	@mkdir -p "${@D}"
	$(CC) -o $@ $(OBJS) $(CFLAGS) $(LDLIBS)

.PRECIOUS: $(OUTDIR)/$(TARGET) $(OBJS)

.PHONY: build clean distclean rebuild all run

build: $(OUTDIR)/$(TARGET)

clean:
	rm -r $(OUTDIR)/*
	rmdir $(OUTDIR)

distclean:
	rm -r $(BUILDDIR)/*
	rmdir $(BUILDDIR)

rebuild: clean build

all: build

run: build
	@./$(OUTDIR)/$(TARGET)

-include $(DEPS)
