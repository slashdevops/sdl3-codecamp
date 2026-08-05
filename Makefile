CC := /opt/homebrew/bin/gcc-16

# pkg-config tells us where SDL3's headers and library actually live.
SDL_CFLAGS := $(shell pkg-config --cflags sdl3)
SDL_LIBS   := $(shell pkg-config --libs sdl3)

SRC_DIR := src
INC_DIR := include
BUILD   := build

# -g     keeps debug symbols so the VS Code debugger can show your variables.
# -MMD   writes a .d file per object listing the headers it included.
# -MP    adds dummy rules so deleting a header doesn't break the build.
CFLAGS := -std=c23 -Wall -Wextra -g -MMD -MP -I$(INC_DIR) $(SDL_CFLAGS)
LDLIBS := $(SDL_LIBS)

TARGET := $(BUILD)/framebuffer

# Every .c under src/. Add a new file and it gets built automatically.
SRCS := $(wildcard $(SRC_DIR)/*.c)
OBJS := $(patsubst $(SRC_DIR)/%.c,$(BUILD)/%.o,$(SRCS))
DEPS := $(OBJS:.o=.d)

DOXYGEN   ?= doxygen
DOCS_DIR  := $(BUILD)/docs
DOCS_HTML := $(DOCS_DIR)/html/index.html

.PHONY: all run clean docs docs-open

all: $(TARGET)

# Link step. Libraries go AFTER the objects, or the linker drops them.
$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $@ $(LDLIBS)

# Compile step: each .c becomes its own .o, so touching framelib.c does not
# force main.c to rebuild.
$(BUILD)/%.o: $(SRC_DIR)/%.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD):
	mkdir -p $(BUILD)

run: $(TARGET)
	./$(TARGET)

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

clean:
	rm -rf $(BUILD)

# Pull in the generated header dependencies. The leading '-' ignores them on a
# clean tree, where they don't exist yet.
-include $(DEPS)
