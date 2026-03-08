include mk/wildcard-rec.mk

CC = clang
CFLAGS ?=
LDLIBS ?=

ifeq ($(NDEBUG),1)
  CFLAGS += -O2 -DNDEBUG
else
  CFLAGS += -O2 -g -ggdb -gdwarf
endif

CFLAGS += -Wall -Wextra -Werror -Wno-unused
ifeq ($(CC),clang)
  CFLAGS += -Wno-unused-parameter
endif

TARGET ?= main
OUTDIR := .build
SRCDIR := src

OBJECTS = $(OUTDIR)/$(TARGET).o
OBJECTS += $(patsubst %.c,$(OUTDIR)/%.o,$(call wildcard-rec,$(SRCDIR)/**.c))
HEADERS += $(call wildcard-rec,$(SRCDIR)/**.h)

CFLAGS += -I$(SRCDIR)

$(OUTDIR)/%.o: %.c $(HEADERS)
	@mkdir -p "${@D}"
	$(CC) -o $@ -c $< $(CFLAGS)

$(OUTDIR)/$(TARGET): $(OBJECTS)
	@mkdir -p "${@D}"
	$(CC) -o $@ $(OBJECTS) $(CFLAGS) $(LDLIBS)

.PRECIOUS: $(OUTDIR)/$(TARGET) $(OBJECTS)

.PHONY: build clean rebuild all run

build: $(OUTDIR)/$(TARGET)

clean:
	rm -rf $(OUTDIR)

rebuild: clean build

all: build

run: build
	@./$(OUTDIR)/$(TARGET)
