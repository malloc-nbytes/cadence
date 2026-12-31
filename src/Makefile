# NOTE: run premake.py to generate config.mk
-include config.mk

DEBUG_FLAGS := -O0 -g3

SRCDIR := .
OBJDIR := obj
BINDIR := bin
INCLUDE := include

TARGET := cadence

# Find all .c files
TINYFD := ../third_party/tinyfiledialogs
SOURCES := $(shell find $(SRCDIR) -type f -name '*.c')
OBJECTS := $(patsubst $(SRCDIR)/%.c, $(OBJDIR)/%.o, $(SOURCES))
OBJECTS += $(OBJDIR)/tinyfiledialogs.o

# Find all .org files in the parent directory

PREFIX ?= /usr/local
DESTDIR ?=

# Default target
.PHONY: all
all: $(BINDIR)/$(TARGET)

# Create directories
$(OBJDIR) $(BINDIR):
	mkdir -p $@

$(OBJDIR)/main.o $(OBJDIR)/player.o: $(INCLUDE)/logos.h
$(OBJDIR)/main.o $(OBJDIR)/player.o $(OBJDIR)/commands.o: $(INCLUDE)/commands.h
$(OBJDIR)/editor.o $(OBJDIR)/library.o $(OBJDIR)/player.o $(OBJDIR)/main.o $(OBJDIR)/m3u8.o: $(INCLUDE)/library.h
$(OBJDIR)/editor.o $(OBJDIR)/player.o: $(INCLUDE)/editor.h
$(OBJDIR)/editor.o: CFLAGS += -I$(TINYFD)
$(OBJDIR)/editor.o: $(TINYFD)/tinyfiledialogs.h
$(OBJDIR)/editor.o $(OBJDIR)/m3u8.o: $(INCLUDE)/m3u8.h
$(OBJDIR)/tinyfiledialogs.o: $(TINYFD)/tinyfiledialogs.c $(TINYFD)/tinyfiledialogs.h | $(OBJDIR)
	$(CC) $(filter-out -W%,$(CFLAGS)) -c $< -o $@

# Compile .c to .o
$(OBJDIR)/%.o: $(SRCDIR)/%.c | $(OBJDIR)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# Link everything
$(BINDIR)/$(TARGET): $(OBJECTS) | $(BINDIR)
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@

.PHONY: test
test: | $(BINDIR)
	$(CC) $(CFLAGS) -UNDEBUG ../tests/playlist.c playlist.c arena.c io.c paths.c str.c $(LDFLAGS) -o $(BINDIR)/test-playlist
	@dir=$$(mktemp -d) || exit 1; trap 'rm -rf "$$dir"' EXIT; \
		CADENCE_TEST_HOME="$$dir" timeout 10 ./$(BINDIR)/test-playlist

.PHONY: debug
debug: CFLAGS := $(filter-out -O2,$(CFLAGS)) $(DEBUG_FLAGS)
debug: all

.PHONY: install
install: all
	install -d "$(DESTDIR)$(PREFIX)/bin"
	install -m 755 "$(BINDIR)/$(TARGET)" "$(DESTDIR)$(PREFIX)/bin/$(TARGET)"

.PHONY: uninstall
uninstall:
	-rm -f "$(DESTDIR)$(PREFIX)/bin/$(TARGET)"

.PHONY: clean
clean:
	rm -rf $(OBJDIR) $(BINDIR)

.PHONY: distclean
distclean:
	rm -f config.mk
	rm -f include/config.h
	rm -f ../*.html

.PHONY: run
run: all
	./$(BINDIR)/$(TARGET)

.PHONY: run-debug
run-debug: debug
	./$(BINDIR)/$(TARGET)

.PHONY: help
help:
	@echo "Available targets:"
	@echo "  all         - Build optimized release version (default)"
	@echo "  debug       - Build with -O0 and full debug symbols (-g3)"
	@echo "  run         - Build and run release version"
	@echo "  run-debug   - Build and run debug version"
	@echo "  clean       - Remove build artifacts"
	@echo "  distclean   - Remove premake artifacts"
	@echo "  help        - Show this help"

# Prevent deleting intermediate files
.PRECIOUS: $(OBJDIR)/%.o
