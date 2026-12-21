# Makefile (optional helper)
# Works with GNU make on Linux, macOS and MSYS2/Git Bash on Windows.
# On Windows PowerShell you can simply use the commands written in README.md.
#
# Usage:
#   make all         build every program
#   make test        build and run the tests (creates the dataset first)
#   make benchmark   run the benchmark (3 repetitions) and write the CSV files
#   make plots       draw the graphs from the CSV files
#   make run         start the interactive CLI
#   make clean       delete the compiled programs

CXX      ?= g++
CXXFLAGS ?= -O2 -std=c++11 -Wall -Wextra -pedantic -Isrc

ifeq ($(OS),Windows_NT)
  EXE = .exe
else
  EXE =
endif

HEADERS = $(wildcard src/*.h)

.PHONY: all dataset test benchmark plots run clean

all: generate_songs$(EXE) test_basic$(EXE) test_hash_bst$(EXE) run_benchmarks$(EXE) make_plots$(EXE) playlist_cli$(EXE)

generate_songs$(EXE): data_scripts/generate_songs.cpp
	$(CXX) $(CXXFLAGS) $< -o $@

test_basic$(EXE): tests/test_basic.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) $< -o $@

test_hash_bst$(EXE): tests/test_hash_bst.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) $< -o $@

run_benchmarks$(EXE): benchmarks/run_benchmarks.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) $< -o $@

make_plots$(EXE): benchmarks/make_plots.cpp
	$(CXX) $(CXXFLAGS) $< -o $@

playlist_cli$(EXE): src/main.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) $< -o $@

dataset: generate_songs$(EXE)
	./generate_songs$(EXE) 100000 data/songs_100k.csv

test: dataset test_basic$(EXE) test_hash_bst$(EXE)
	./test_basic$(EXE)
	./test_hash_bst$(EXE)

benchmark: dataset run_benchmarks$(EXE)
	./run_benchmarks$(EXE) data/songs_100k.csv benchmarks 3

plots: make_plots$(EXE)
	./make_plots$(EXE)

run: dataset playlist_cli$(EXE)
	./playlist_cli$(EXE)

clean:
	rm -f generate_songs test_basic test_hash_bst run_benchmarks make_plots playlist_cli *.exe
