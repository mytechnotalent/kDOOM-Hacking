# =============================================================
# FILE: Makefile
#
# DESCRIPTION:
# Build the chapter 6 example of the kDOOM book with GCC and raylib.
#
# BRIEF:
# Compiles src/wad.c and src/gfx.c from the kDOOM source together
# with main.c into one program that shows the wall textures of a
# WAD, converted through PLAYPAL, in a raylib window.
#
# AUTHOR: Kevin Thomas
# CREATION DATE: December 16, 2026
# UPDATE DATE: December 16, 2026
# =============================================================

# Compiler and flags
CC := gcc
CFLAGS := -std=c11 -O2 -Wall -Wextra -Wpedantic -D_USE_MATH_DEFINES

# kDOOM source folder and raylib location (Windows uses the MinGW release)
KSRC := ../../../src
RAYLIB ?= ../../../vendor/raylib-5.5_win64_mingw-w64

# Sources and header dependencies
SRC := main.c $(KSRC)/wad.c $(KSRC)/gfx.c
HEADERS := $(KSRC)/wad.h $(KSRC)/gfx.h

# Default WAD for the run target
IWAD ?= ../../../wad/doom1.wad

# Executable, link flags and shell commands per platform
# (Windows recipes run in cmd.exe so make works from PowerShell, cmd and Git Bash)
ifeq ($(OS),Windows_NT)
  SHELL := cmd.exe
  BIN := ch06.exe
  INCLUDES := -I$(KSRC) -I$(RAYLIB)/include
  LDFLAGS := -L$(RAYLIB)/lib -lraylib -lopengl32 -lgdi32 -lwinmm
  RUN := $(BIN)
  CLEAN := if exist $(BIN) del /Q $(BIN)
else
  BIN := ch06
  INCLUDES := -I$(KSRC) $(shell pkg-config --cflags raylib 2>/dev/null) -pthread
  LDFLAGS := $(shell pkg-config --libs raylib 2>/dev/null || echo -lraylib) -pthread -lm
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
