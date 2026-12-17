# Tests of the firmware logic on a PC (no board needed).
#   make                -> build and run
#   make FILTER=evolve  -> only the tests whose name contains "evolve"
#   make asan           -> the same suite under AddressSanitizer + UBSan
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O1 -g -Wall -Wextra -Wno-unused-parameter \
            -fno-omit-frame-pointer
LDFLAGS  ?=
FW_DIR   := ../TamaPoke
SRC_DIR  := $(FW_DIR)/src
DESKTOP  := ../desktop
BUILD    := build
BIN      := $(BUILD)/tamapoke_tests

SOURCES := main.cpp shim/shim.cpp $(wildcard test_*.cpp) \
           $(addprefix $(SRC_DIR)/game/,pet.cpp i18n.cpp trainingtouch.cpp clockzone.cpp pmdmon.cpp) \
           $(SRC_DIR)/board/screenlock.cpp $(DESKTOP)/walker.cpp
HEADERS := framework.h $(wildcard shim/*.h $(SRC_DIR)/game/*.h $(SRC_DIR)/board/*.h $(DESKTOP)/*.h)

.PHONY: all run clean asan
all: run

$(BIN): $(SOURCES) $(HEADERS)
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) -I shim -I $(FW_DIR) -o $@ $(SOURCES) $(LDFLAGS)

run: $(BIN)
	@./$(BIN) $(FILTER)

asan: CXXFLAGS += -fsanitize=address,undefined -fno-sanitize-recover=all
asan:
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) -I shim -I $(FW_DIR) -o $(BUILD)/tamapoke_tests_asan $(SOURCES) $(LDFLAGS)
	@./$(BUILD)/tamapoke_tests_asan $(FILTER)

clean:
	rm -rf $(BUILD)
