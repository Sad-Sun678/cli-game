# ---- project ------------------------------------------------------------
SRC_DIR   := src
BUILD_DIR := build

# Every source listed here defines its own main() and becomes its own binary.
# Add a name (no .cpp) to test a new scratch file.
ENTRIES   := main dialog_test

# Of those, the ones that actually need notcurses linked in.
NC_ENTRIES := main

# What plain `make run` launches.
DEFAULT_ENTRY := main

# ---- toolchain ----------------------------------------------------------
# g++-16, not plain g++ (still 15 on this box): since 2026-11-05 libopenal, pulled in
# through notcurses -> ffmpeg, needs GCC 16's libstdc++ symbols to link.
# Override with `make CXX=...` if needed.
CXX       := g++-16
PKG_CONFIG?= pkg-config
PKGS      := notcurses notcurses-core

# BUILD=debug (default), BUILD=gdb or BUILD=release
# gdb is debug at -O0: every line runs as written, so stepping follows the source
# and no variable shows up as <optimized out>.
BUILD     ?= debug
ifeq ($(BUILD),release)
  OPT := -O2 -DNDEBUG
else ifeq ($(BUILD),debug)
  OPT := -Og -g3 -fsanitize=address,undefined
  LDFLAGS += -fsanitize=address,undefined
else ifeq ($(BUILD),gdb)
  OPT := -O0 -g3 -fsanitize=address,undefined
  LDFLAGS += -fsanitize=address,undefined
else
  $(error BUILD must be 'debug', 'gdb' or 'release', got '$(BUILD)')
endif

OUT_DIR := $(BUILD_DIR)/$(BUILD)

WARN     := -Wall -Wextra -Wpedantic -Wshadow -Wconversion
CXXFLAGS += -std=c++20 $(WARN) $(OPT) -MMD -MP -I$(SRC_DIR)
NC_CFLAGS := $(shell $(PKG_CONFIG) --cflags $(PKGS) 2>/dev/null)
NC_LIBS   := $(shell $(PKG_CONFIG) --libs   $(PKGS) 2>/dev/null)

# ---- source partitioning ------------------------------------------------
# *.old.cpp files are reference copies of earlier versions, never compiled.
SRCS        := $(shell find $(SRC_DIR) -name '*.cpp' ! -name '*.old.cpp')
ENTRY_SRCS  := $(addprefix $(SRC_DIR)/,$(addsuffix .cpp,$(ENTRIES)))
# Shared code: everything that is not an entry point. Linked into every binary.
COMMON_SRCS := $(filter-out $(ENTRY_SRCS),$(SRCS))
COMMON_OBJS := $(COMMON_SRCS:$(SRC_DIR)/%.cpp=$(OUT_DIR)/%.o)

BINS := $(addprefix $(OUT_DIR)/,$(ENTRIES))
OBJS := $(COMMON_OBJS) $(addprefix $(OUT_DIR)/,$(addsuffix .o,$(ENTRIES)))
DEPS := $(OBJS:.o=.d)

.DEFAULT_GOAL := all

# Only notcurses entries get its flags, so a plain test file builds even
# when notcurses is missing.
$(foreach e,$(NC_ENTRIES),\
  $(eval $(OUT_DIR)/$(e).o: CXXFLAGS += $(NC_CFLAGS))\
  $(eval $(OUT_DIR)/$(e): LDLIBS += $(NC_LIBS))\
  $(eval $(OUT_DIR)/$(e).o: | deps))

# ---- tests --------------------------------------------------------------
# Tests live in tests/, outside src/, so they never get linked into the game.
# doctest is included with -isystem so its own code doesn't trip our warnings.
TEST_DIR  := tests
TEST_SRCS := $(wildcard $(TEST_DIR)/*.cpp)
TEST_OBJS := $(TEST_SRCS:$(TEST_DIR)/%.cpp=$(OUT_DIR)/$(TEST_DIR)/%.o)
TEST_BIN  := $(OUT_DIR)/$(TEST_DIR)/run_tests

# The game headers pull in notcurses, so the tests need its flags too.
$(TEST_OBJS): CXXFLAGS += $(NC_CFLAGS) -isystem $(TEST_DIR)/third_party
$(TEST_OBJS): | deps
$(TEST_BIN): LDLIBS += $(NC_LIBS)

$(OUT_DIR)/$(TEST_DIR)/%.o: $(TEST_DIR)/%.cpp
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(TEST_BIN): $(TEST_OBJS) $(COMMON_OBJS)
	@mkdir -p $(@D)
	$(CXX) $(LDFLAGS) $^ $(LDLIBS) -o $@

# `make test` builds the tests and runs them. Plain `make` skips them.
test: $(TEST_BIN)
	@echo "--- running tests ---"
	@$(TEST_BIN)

# ---- rules --------------------------------------------------------------
.PHONY: all old run clean distclean deps release debug compile_commands list docs test analyze tidy cppcheck $(ENTRIES)

all: $(BINS)

# `make main` as a shorthand for building that one binary.
$(ENTRIES): %: $(OUT_DIR)/%

$(BINS): $(OUT_DIR)/%: $(OUT_DIR)/%.o $(COMMON_OBJS)
	@mkdir -p $(@D)
	$(CXX) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(OUT_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# `make run` runs the game; `make run-<entry>` runs any entry.
run: run-$(DEFAULT_ENTRY)

# stderr (where ASan/UBSan report) goes to RUN_LOG while the program runs, then
# gets printed once it exits. Printing it live doesn't work: notcurses draws on
# the terminal's alternate screen, which gets wiped when the program leaves it.
# A crash also skips notcurses_stop, leaving mouse tracking on, so after a
# non-zero exit we switch that back off before printing anything.
RUN_LOG := asan.log
TERMINAL_RESTORE := '\033[?1000l\033[?1002l\033[?1003l\033[?1006l\033[?1049l\033[?25h'

run-%: $(OUT_DIR)/%
	@echo "--- running $* ---"
	@$(OUT_DIR)/$* 2> $(RUN_LOG); exit_status=$$?; \
	if [ $$exit_status -ne 0 ]; then \
	  printf $(TERMINAL_RESTORE); \
	  stty sane 2>/dev/null || true; \
	fi; \
	if [ -s $(RUN_LOG) ]; then \
	  cat $(RUN_LOG) >&2; \
	  echo "--- stderr also saved to $(RUN_LOG) ---"; \
	fi; \
	if [ $$exit_status -ne 0 ]; then \
	  echo "--- $* exited with status $$exit_status ---"; \
	fi; \
	exit $$exit_status

# `make old` builds and runs src/main.old.cpp, the reference copy of main.
# Kept out of ENTRIES so plain `make` doesn't build it.
OLD_BIN := $(OUT_DIR)/main.old
$(OLD_BIN).o: CXXFLAGS += $(NC_CFLAGS)
$(OLD_BIN).o: | deps
$(OLD_BIN): LDLIBS += $(NC_LIBS)

$(OLD_BIN): $(OLD_BIN).o $(COMMON_OBJS)
	@mkdir -p $(@D)
	$(CXX) $(LDFLAGS) $^ $(LDLIBS) -o $@

old: $(OLD_BIN)
	@echo "--- running main.old ---"
	@$(OLD_BIN)

list:
	@echo "entries: $(ENTRIES)"
	@echo "shared : $(if $(COMMON_SRCS),$(COMMON_SRCS),<none>)"

# Fail early with a useful message instead of a wall of missing-header errors.
deps:
	@$(PKG_CONFIG) --exists $(PKGS) || { \
	  echo "";                                                            \
	  echo "  ERROR: notcurses development files not found.";             \
	  echo "  Install them with:";                                        \
	  echo "";                                                            \
	  echo "      sudo apt install libnotcurses-dev libnotcurses++-dev";   \
	  echo "";                                                            \
	  exit 1; }

debug:
	@$(MAKE) BUILD=debug

release:
	@$(MAKE) BUILD=release

# Rebuilds from clean under bear, so every compile (tests included) gets recorded.
# Rerun this after adding a new .cpp file, or the analyzers won't see it.
compile_commands:
	@command -v bear >/dev/null || { echo "install 'bear' first: sudo apt install bear"; exit 1; }
	@$(MAKE) clean
	bear -- $(MAKE) all $(TEST_BIN)

compile_commands.json:
	@$(MAKE) compile_commands

# ---- static analysis ----------------------------------------------------
# `make analyze` runs both analyzers. They read compiler flags from
# compile_commands.json and check headers through the .cpp files that include them.
# clang-tidy's checks are configured in .clang-tidy.
ANALYZE_SRCS := $(SRCS) $(TEST_SRCS)

analyze: cppcheck tidy

tidy: compile_commands.json
	@command -v clang-tidy >/dev/null || { echo "install clang-tidy first: sudo apt install clang-tidy"; exit 1; }
	@echo "--- clang-tidy ---"
	clang-tidy -p . --quiet $(ANALYZE_SRCS)

cppcheck: compile_commands.json
	@command -v cppcheck >/dev/null || { echo "install cppcheck first: sudo apt install cppcheck"; exit 1; }
	@mkdir -p $(BUILD_DIR)/cppcheck
	@echo "--- cppcheck ---"
	cppcheck --project=compile_commands.json --quiet --inline-suppr \
	  --enable=warning,performance,portability \
	  --suppress=missingIncludeSystem --suppress='*:$(TEST_DIR)/third_party/*' \
	  --cppcheck-build-dir=$(BUILD_DIR)/cppcheck

# `make docs` generates browsable HTML docs with call graphs into build/docs.
# Config lives in Doxyfile. The html folder is wiped first because doxygen never
# deletes pages for files that were removed or moved.
docs:
	@command -v doxygen >/dev/null || { echo "install doxygen first: sudo apt install doxygen"; exit 1; }
	@command -v dot >/dev/null || { echo "install graphviz first: sudo apt install graphviz"; exit 1; }
	rm -rf build/docs/html
	doxygen Doxyfile
	@echo "file://$(abspath build/docs/html/index.html)"

clean:
	$(RM) -r $(OUT_DIR)

distclean:
	$(RM) -r $(BUILD_DIR) compile_commands.json

-include $(DEPS) $(OLD_BIN).d $(TEST_OBJS:.o=.d)
