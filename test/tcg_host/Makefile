ROOT := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))/../..)
HOST_DIR := $(ROOT)/test/tcg_host
STUB_DIR := $(HOST_DIR)/stub
BUILD_DIR := $(ROOT)/build/tcg_host_test

ifeq ($(OS),Windows_NT)
EXE := $(BUILD_DIR)/tcg_host_test.exe
else
EXE := $(BUILD_DIR)/tcg_host_test
endif

CC ?= gcc
CFLAGS ?= -std=gnu17 -O0 -g -ffunction-sections -fdata-sections -Wl,--gc-sections

HOST_SOURCES := \
	$(ROOT)/src/tcg_hand.c \
	$(ROOT)/src/tcg_turn.c \
	$(ROOT)/src/tcg_field.c \
	$(ROOT)/src/tcg_trainer_rules.c \
	$(ROOT)/src/tcg_trainer_cards.c \
	$(ROOT)/src/tcg_flow.c \
	$(ROOT)/src/tcg_attack_rules.c \
	$(ROOT)/src/tcg_save.c \
	$(ROOT)/src/tcg_world.c \
	$(ROOT)/src/tcg_challenges.c \
	$(ROOT)/src/tcg_wins.c \
	$(ROOT)/src/tcg_shiny.c \
	$(ROOT)/src/tcg_evolution_rewards.c
HOST_HEADERS := $(wildcard $(STUB_DIR)/*.h $(STUB_DIR)/constants/*.h) \
	$(wildcard $(ROOT)/include/tcg*.h $(ROOT)/include/constants/tcg_cards.h)

.PHONY: all test run clean

all: $(EXE)

$(EXE): $(HOST_DIR)/main.c $(HOST_SOURCES) $(HOST_HEADERS)
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) \
		-include $(STUB_DIR)/global.h \
		-include $(STUB_DIR)/battle.h \
		-I$(STUB_DIR) -I$(ROOT)/include \
		$(HOST_DIR)/main.c $(HOST_SOURCES) -o $@

run: $(EXE)
	cd $(ROOT) && $(EXE)

test: run

clean:
	rm -f $(EXE)
