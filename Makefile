# Makefile (optional helper)
# Works with GNU make on Linux, macOS and MSYS2/Git Bash on Windows.
# On Windows PowerShell you can simply use the commands written in README.md.
#
# Usage:
#   make all         build every program
#   make test        build and run ALL tests in one program (creates the dataset first)
#   make test-each   build and run every test file one by one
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

TESTS = test_song_loader test_grow_array test_random_util test_dynamic_array test_doubly_linked_list \
        test_hash_table test_bst test_hash_bst_playlist test_std_reference test_playlist_contract \
        test_memory_timer test_dataset test_integration

.PHONY: all dataset test test-each benchmark plots run clean

all: generate_songs$(EXE) test_all$(EXE) run_benchmarks$(EXE) make_plots$(EXE) playlist_cli$(EXE)

generate_songs$(EXE): data_scripts/generate_songs.cpp
	$(CXX) $(CXXFLAGS) $< -o $@

test_all$(EXE): tests/test_all.cpp $(wildcard tests/*.cpp) tests/test_utils.h $(HEADERS)
	$(CXX) $(CXXFLAGS) tests/test_all.cpp -o $@

run_benchmarks$(EXE): benchmarks/run_benchmarks.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) $< -o $@

make_plots$(EXE): benchmarks/make_plots.cpp
	$(CXX) $(CXXFLAGS) $< -o $@

playlist_cli$(EXE): src/main.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) $< -o $@

dataset: generate_songs$(EXE)
	./generate_songs$(EXE) 100000 data/songs_100k.csv

test: dataset test_all$(EXE)
	./test_all$(EXE)

test-each: dataset
	@for t in $(TESTS); do \
	  $(CXX) $(CXXFLAGS) tests/$$t.cpp -o $$t$(EXE) || exit 1; \
	  ./$$t$(EXE) > /dev/null || { echo "$$t FAILED (run ./$$t$(EXE) to see why)"; exit 1; }; \
	  echo "$$t OK"; \
	done

benchmark: dataset run_benchmarks$(EXE)
	./run_benchmarks$(EXE) data/songs_100k.csv benchmarks 3

plots: make_plots$(EXE)
	./make_plots$(EXE)

run: dataset playlist_cli$(EXE)
	./playlist_cli$(EXE)

clean:
	rm -f generate_songs test_all run_benchmarks make_plots playlist_cli $(TESTS) *.exe
