# =============================================================
# FILE: Makefile
#
# DESCRIPTION:
# Build the chapter 9 example of the kDOOM book with GCC and raylib.
#
# BRIEF:
# Compiles wad.c, gfx.c and map.c from the kDOOM source together
# with main.c into one program that loads E1M1 and draws its
# linedefs as a 2D map.
#
# AUTHOR: Kevin Thomas
# CREATION DATE: December 16, 2026
# UPDATE DATE: December 16, 2026
# =============================================================

# Compiler and flags
CC := gcc
CFLAGS := -std=c11 -O2 -Wall -Wextra -Wpedantic -D_USE_MATH_DEFINES

# raylib location (Windows uses the MinGW release in vendor/)
RAYLIB ?= ../../../vendor/raylib-5.5_win64_mingw-w64

# kDOOM source folder and the files this example needs
KSRC := ../../../src
SRC := main.c $(KSRC)/wad.c $(KSRC)/gfx.c $(KSRC)/map.c
HEADERS := $(KSRC)/wad.h $(KSRC)/gfx.h $(KSRC)/map.h

# Default WAD for the run target
IWAD ?= ../../../wad/doom1.wad

# Executable, link flags and shell commands per platform
# (Windows recipes run in cmd.exe so make works from PowerShell, cmd and Git Bash)
ifeq ($(OS),Windows_NT)
  SHELL := cmd.exe
  BIN := ch09.exe
  INCLUDES := -I$(KSRC) -I$(RAYLIB)/include
  LDFLAGS := -L$(RAYLIB)/lib -lraylib -lopengl32 -lgdi32 -lwinmm
  RUN := $(BIN)
  CLEAN := if exist $(BIN) del /Q $(BIN)
else
  BIN := ch09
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
