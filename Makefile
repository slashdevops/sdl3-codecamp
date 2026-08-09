# -std=c23 needs GCC >= 14 or Clang >= 18.
#
# make always defines CC (to "cc"), so `?=` would never fire here. Testing
# $(origin CC) instead means `make CC=clang` still wins, and the hard-coded
# path below is only a default -- this used to be `CC := /opt/homebrew/bin/
# gcc-16`, which broke outright on any machine with a different GCC installed.
ifeq ($(origin CC),default)
  BREW_PREFIX  := $(shell brew --prefix 2>/dev/null || echo /opt/homebrew)
  HOMEBREW_GCC := $(firstword $(shell ls $(BREW_PREFIX)/bin/gcc-[0-9]* 2>/dev/null | sort -Vr))
  CC := $(if $(HOMEBREW_GCC),$(HOMEBREW_GCC),cc)
endif

FORMAT ?= clang-format

# pkg-config tells us where SDL3's headers and library actually live. Without
# the guard a missing SDL3 yields empty flags and then a pile of "SDL3/SDL.h:
# No such file or directory", which points nowhere useful.
ifeq ($(shell pkg-config --exists sdl3 && echo yes),)
  $(error SDL3 not found by pkg-config. Install it with: brew install sdl3)
endif
SDL_CFLAGS := $(shell pkg-config --cflags sdl3)
SDL_LIBS   := $(shell pkg-config --libs sdl3)

SRC_DIR := src
INC_DIR := include

# A sanitizer build compiles with different flags, so it gets its own tree.
# Sharing one would leave `make` and `make sanitize` swapping the same .o
# files back and forth, each silently reusing the other's objects.
BUILD := build
ifeq ($(SANITIZE),1)
  BUILD := build/sanitize
endif

# -g            keeps debug symbols so the VS Code debugger can show variables.
# -MMD          writes a .d file per object listing the headers it included.
# -MP           adds dummy rules so deleting a header doesn't break the build.
# -Wconversion  catches silent narrowing -- it is what caught the double being
#               passed to SDL_Delay, which takes whole milliseconds.
# -Wpedantic    rejects GNU extensions, so this stays portable C23. It passes
#               because C23 standardised typeof and the [[...]] attributes.
CFLAGS := -std=c23 -Wall -Wextra -Wpedantic -Wshadow -Wconversion \
          -Wstrict-prototypes -Wvla -g -MMD -MP -I$(INC_DIR) $(SDL_CFLAGS)
LDFLAGS :=
LDLIBS := $(SDL_LIBS)

ifeq ($(SANITIZE),1)
  # Both sanitizers instrument at compile time and need the same flags again
  # at link time, hence CFLAGS *and* LDFLAGS.
  SAN_FLAGS := -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all
  CFLAGS    += $(SAN_FLAGS)
  LDFLAGS   += $(SAN_FLAGS)
endif

TARGET := $(BUILD)/framebuffer

# Every .c under src/. Add a new file and it gets built automatically.
SRCS := $(wildcard $(SRC_DIR)/*.c)
OBJS := $(patsubst $(SRC_DIR)/%.c,$(BUILD)/%.o,$(SRCS))
DEPS := $(OBJS:.o=.d)

DOXYGEN   ?= doxygen
DOCS_DIR  := $(BUILD)/docs
DOCS_HTML := $(DOCS_DIR)/html/index.html

FORMAT_FILES := $(SRCS) $(wildcard $(INC_DIR)/*.h)

.PHONY: all run sanitize format format-check clean docs docs-open

all: $(TARGET)

# Link step. Libraries go AFTER the objects, or the linker drops them.
$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) $(OBJS) -o $@ $(LDLIBS)

# Compile step: each .c becomes its own .o, so touching framelib.c does not
# force main.c to rebuild.
$(BUILD)/%.o: $(SRC_DIR)/%.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD):
	mkdir -p $(BUILD)

run: $(TARGET)
	./$(TARGET)

# Recursive make so the sanitizer flags are set before anything is compiled.
# SANITIZE=1 also redirects BUILD, so this never clobbers the normal build.
# ASan reports the out-of-bounds write that fb_put_pixel does not check for.
sanitize:
	@$(MAKE) --no-print-directory run SANITIZE=1

format:
	$(FORMAT) -i $(FORMAT_FILES)

format-check:
	$(FORMAT) --dry-run --Werror $(FORMAT_FILES)

# Generate HTML API docs from the Doxygen comments in include/ and src/.
# The guard turns a confusing "doxygen: command not found" into instructions.
# Doxygen only creates the last component of OUTPUT_DIRECTORY, so build/docs
# has to exist before it runs or a clean tree fails.
docs: | $(DOCS_DIR)
	@command -v $(DOXYGEN) >/dev/null 2>&1 || { \
		echo "$(DOXYGEN) not found. Install it with: brew install doxygen"; \
		exit 1; \
	}
	$(DOXYGEN) Doxyfile
	@echo "Docs written to $(DOCS_HTML)"

$(DOCS_DIR):
	mkdir -p $(DOCS_DIR)

# Build the docs and open them in the default browser.
docs-open: docs
	open $(DOCS_HTML)

# Always "build", never $(BUILD) -- otherwise `make clean SANITIZE=1` would
# leave the normal tree behind and vice versa.
clean:
	rm -rf build

# Pull in the generated header dependencies. The leading '-' ignores them on a
# clean tree, where they don't exist yet.
-include $(DEPS)
