# =============================================================
# FILE: Makefile
#
# DESCRIPTION:
# Build the Chapter 3 example of the kDOOM book with GCC.
#
# BRIEF:
# Compiles kDOOM's src/wad.c together with main.c into one console
# program that prints the header and the first lumps of a WAD file
# and looks up PLAYPAL. No raylib is needed.
#
# AUTHOR: Kevin Thomas
# CREATION DATE: December 16, 2026
# UPDATE DATE: December 16, 2026
# =============================================================

# Compiler and flags
CC := gcc
CFLAGS := -std=c11 -O2 -Wall -Wextra -Wpedantic

# kDOOM source folder
SRCDIR := ../../../src

# Sources and header dependencies
SRC := main.c $(SRCDIR)/wad.c
HEADERS := $(SRCDIR)/wad.h

# Default WAD for the run target
IWAD ?= ../../../wad/doom1.wad

# Executable and shell commands per platform
# (Windows recipes run in cmd.exe so make works from PowerShell, cmd and Git Bash)
ifeq ($(OS),Windows_NT)
  SHELL := cmd.exe
  BIN := ch03.exe
  RUN := $(BIN)
  CLEAN := if exist $(BIN) del /Q $(BIN)
else
  BIN := ch03
  RUN := ./$(BIN)
  CLEAN := rm -f $(BIN)
endif

# Phony targets
.PHONY: all clean run

# Default target
all: $(BIN)

# Executable rule
$(BIN): $(SRC) $(HEADERS)
	$(CC) $(CFLAGS) -I$(SRCDIR) $(SRC) -o $(BIN)

# Run target
run: $(BIN)
	$(RUN) $(IWAD)

# Clean target
clean:
	$(CLEAN)
