# =============================================================
# FILE: Makefile
#
# DESCRIPTION:
# Build the Chapter 25 example: play DSPISTOL with sound.c.
#
# BRIEF:
# Compiles main.c with kDOOM's wad.c and sound.c into one
# console program that loads doom1.wad and plays the pistol
# sound from the center, the left and the far right.
#
# AUTHOR: Kevin Thomas
# CREATION DATE: December 16, 2026
# UPDATE DATE: December 16, 2026
# =============================================================

# Compiler and flags
CC := gcc
CFLAGS := -std=c11 -O2 -Wall -Wextra -Wpedantic -D_USE_MATH_DEFINES

# kDOOM source and raylib locations
KDOOM ?= ../../..
RAYLIB ?= $(KDOOM)/vendor/raylib-5.5_win64_mingw-w64

# Sources and header dependencies
SRC := main.c $(KDOOM)/src/wad.c $(KDOOM)/src/sound.c
HEADERS := $(KDOOM)/src/wad.h $(KDOOM)/src/sound.h

# Default WAD for the run target
IWAD ?= $(KDOOM)/wad/doom1.wad

# Executable, link flags and shell commands per platform
ifeq ($(OS),Windows_NT)
  SHELL := cmd.exe
  BIN := ch25.exe
  INCLUDES := -I$(KDOOM)/src -I$(RAYLIB)/include
  LDFLAGS := -L$(RAYLIB)/lib -lraylib -lopengl32 -lgdi32 -lwinmm
  RUN := $(BIN)
  CLEAN := if exist $(BIN) del /Q $(BIN)
else
  BIN := ch25
  INCLUDES := -I$(KDOOM)/src
  LDFLAGS := -lraylib -lm
  RUN := ./$(BIN)
  CLEAN := rm -f $(BIN)
endif

# Phony targets
.PHONY: all clean run

# Default target
all: $(BIN)

# Executable rule
$(BIN): $(SRC) $(HEADERS)
	$(CC) $(CFLAGS) $(INCLUDES) $(SRC) -o $(BIN) $(LDFLAGS)

# Run target
run: $(BIN)
	$(RUN) $(IWAD)

# Clean target
clean:
	$(CLEAN)
