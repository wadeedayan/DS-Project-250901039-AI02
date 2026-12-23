# Music Playlist & Shuffle Engine

**Dynamic Array vs Doubly Linked List vs Hash Table + BST** (pure C++, the data structures are written from scratch)

| | |
|---|---|
| **Student** | Wadeed Ayan |
| **Reg. No.** | 250901039 |
| **Section** | AI02 |
| **Course** | 209111 Data Structures, Institute of Space Technology, Fall 2026 |
| **Instructor** | Hashim Ayub |
| **Repository** | https://github.com/wadeedayan/DS-Project-250901039-AI02 |

## 1. Problem statement

A music player keeps a playlist and must support these operations quickly:
add a song, remove a song, play next, play previous, search by title, and shuffle.
This project implements the same playlist with **three different data structures**
and benchmarks them on exactly the same songs and the same operations, for
N = 10k, 25k, 50k and 100k songs, to find out **which structure is best, which is worst, and why**.

## 2. Dataset

* 100,000 records with the columns `id, title, artist, album, genre, duration`.
* The dataset is **synthetic but built from real names**: `data_scripts/generate_songs.cpp`
  contains about 107 famous songs and ghazals of real artists (Ustad Ghulam Ali, Jagjit Singh,
  Kishore Kumar, Nusrat Fateh Ali Khan, Lata Mangeshkar, Mehdi Hassan, Mohammed Rafi,
  Asha Bhosle, Noor Jehan, Abida Parveen, Rahat Fateh Ali Khan, Atif Aslam and others).
  Every record picks one of them and adds an "edition" (Live, Remastered, Acoustic, ...), so
  every title is unique, for example `Mere Rashke Qamar (Live) #4`.
* Album and duration are random values, not real data.
* The generator uses a fixed seed, so the same dataset is created every time.
* The big CSV file is not stored in the repository (see `.gitignore`). Create it with the commands below.
  A 100-row example is in `data/sample_songs.csv`.

## 3. Data structures compared

All three implement the same interface (`src/playlist.h`), so the benchmark is fair.

| # | Structure | Idea |
|---|---|---|
| 1 | **Dynamic Array** (baseline) | Songs in one continuous block, doubled when full. Search and remove scan the array. |
| 2 | **Doubly Linked List** (intermediate) | Every song is a node with `prev` and `next` pointers. Removing needs only pointer changes once the node is found. |
| 3 | **Hash Table + BST** (optimized) | A hash table (song ID to record, separate chaining, rehash at load factor 0.75) gives fast lookup and delete by ID. A BST sorted by title gives title search and prefix search. A linked list of records keeps the playlist order, so next/previous stay O(1). |

A **fourth structure** (`src/std_reference_playlist.h`) is built from ready-made standard containers
(`std::list`, `std::unordered_map`, `std::map`). The project rules allow this only as an external
reference baseline, so it is shown in the benchmark for comparison but is **not** part of the best/worst verdict.

Time complexity (n = number of songs, h = BST height):

| Operation | Dynamic Array | Doubly Linked List | Hash Table + BST |
|---|---|---|---|
| Add song | O(1) amortized | O(1) | O(1) avg (hash) + O(h) (BST) |
| Remove by ID | O(n) (scan + shift) | O(n) to find, O(1) to unlink | O(1) avg (hash) + O(h) (BST) |
| Play next / previous | O(1) | O(1) | O(1) |
| Search by title | O(n) | O(n) | O(h): O(log n) average, O(n) worst case |
| Prefix search | O(n) | O(n) | O(h + k) |
| Shuffle (Fisher-Yates) | O(n) | O(n) | O(n) |
| Space | O(n) | O(n) + 2 pointers per node | O(n) (record + hash entry + tree node) |

Design notes:

* **From scratch:** the three structures use only raw pointers and arrays (`new`/`delete`). Even the stack that the BST
  needs for its loop-based traversals is our own class (`src/grow_array.h`). Standard containers appear only in the
  dataset loader and the benchmark/test programs (as the rules allow for I/O and helper code) and in the 4th STL
  reference baseline. `std::string` is used only for the text fields of a song.
* **BST worst case:** if songs arrive already sorted by title, the BST becomes a straight line (height = N).
  The benchmark measures this (`results_bst_worstcase.csv`). The playlist data is not sorted, so in
  normal use the tree stays short.
* All BST functions use loops instead of recursion, so a very deep tree cannot cause a stack overflow.
* "Next/previous" always means **playlist order** in all three structures. Shuffle only changes the
  playlist order; the hash table and the BST do not need to change.
* Memory is measured by replacing `new`/`delete` with counting versions (`src/memory_tracker.h`).
  It reports the heap bytes requested by each structure (current and peak).

## 4. Project structure

```
DS-Project-250901039-AI02/
├── src/
│   ├── song.h                  Song record
│   ├── playlist.h              Common interface of the three structures
│   ├── dynamic_array.h         Structure 1
│   ├── doubly_linked_list.h    Structure 2
│   ├── hash_table.h            Hash table (separate chaining)
│   ├── bst.h                   Binary search tree sorted by title
│   ├── hash_bst_playlist.h     Structure 3 (hash table + BST + record list)
│   ├── grow_array.h            Small growable array / stack written from scratch
│   ├── std_reference_playlist.h  4th structure: STL reference baseline (comparison only)
│   ├── random_util.h           Fair random index for the shuffle
│   ├── csv_loader.h            Reads the dataset
│   ├── memory_tracker.h        Counts heap memory (current and peak)
│   ├── timer.h                 Stopwatch in milliseconds
│   └── main.cpp                Interactive CLI
├── data_scripts/
│   └── generate_songs.cpp      Dataset generator
├── benchmarks/
│   ├── run_benchmarks.cpp      Benchmark harness (writes the CSV files)
│   ├── make_plots.cpp          Draws the graphs from the CSV files
│   └── results_*.csv           Benchmark results
├── tests/                      One test file per source file, plus test_all.cpp (see Step 2)
│   ├── test_utils.h            Tiny shared test helper
│   ├── test_all.cpp            Runs every test file in one program
│   ├── cli_demo_input.txt      Prepared input for a scripted CLI session
│   └── test_*.cpp              13 test files
├── data/
│   └── sample_songs.csv        Small sample of the dataset
├── Makefile                    Optional helper (make test, make benchmark, ...)
└── report/                     Technical report, plots and summary table
```

## 5. Build and run

Requirements: a C++ compiler such as `g++` with C++11 support (tested with MinGW on Windows and with g++ on Linux).
Run all commands from the project root folder. On Windows PowerShell use `.\name.exe`;
on Linux/macOS use `./name` and remove `.exe` from the output names.

Optional: if you have GNU make (Linux, macOS, MSYS2), `make test`, `make test-each`, `make benchmark`,
`make plots` and `make run` do the steps below for you. The manual commands work everywhere.

**Step 1: generate the dataset**

```
g++ -O2 -std=c++11 data_scripts/generate_songs.cpp -o generate_songs.exe
.\generate_songs.exe 100000 data/songs_100k.csv
```

**Step 2: run the tests**

Every source file has its own test file in `tests/`. Test one file at a time first, then all together.

| Test file | Tests |
|---|---|
| `test_song_loader.cpp` | `song.h`, `csv_loader.h` (broken rows, blank lines, Windows line endings) |
| `test_grow_array.cpp` | `grow_array.h` |
| `test_random_util.cpp` | `random_util.h` and the fairness of the shuffle |
| `test_dynamic_array.cpp` | `dynamic_array.h` |
| `test_doubly_linked_list.cpp` | `doubly_linked_list.h` (all pointers stay correct) |
| `test_hash_table.cpp` | `hash_table.h` (collisions, rehash, 200000 keys) |
| `test_bst.cpp` | `bst.h` (all delete cases, prefix search, worst case, random test against brute force) |
| `test_hash_bst_playlist.cpp` | `hash_bst_playlist.h` (hash table, BST and playlist order always agree) |
| `test_std_reference.cpp` | `std_reference_playlist.h` |
| `test_playlist_contract.cpp` | the same rules checked on all four structures |
| `test_memory_timer.cpp` | `memory_tracker.h`, `timer.h` and a **memory leak check** of every structure |
| `test_dataset.cpp` | the generated dataset (100000 rows, unique titles, the required artists) |
| `test_integration.cpp` | all four structures together on the dataset and on 30000 random operations |

Run one test file (example):

```
g++ -O2 -std=c++11 -Wall -Wextra -Isrc tests/test_bst.cpp -o test_bst.exe
.\test_bst.exe
```

Run every test file one by one (PowerShell):

```
$tests = "test_song_loader","test_grow_array","test_random_util","test_dynamic_array","test_doubly_linked_list","test_hash_table","test_bst","test_hash_bst_playlist","test_std_reference","test_playlist_contract","test_memory_timer","test_dataset","test_integration"
foreach ($t in $tests) { g++ -O2 -std=c++11 -Wall -Wextra -Isrc "tests/$t.cpp" -o "$t.exe"; if ($LASTEXITCODE -eq 0) { & ".\$t.exe" } }
```

Run all tests in one program (prints a summary table at the end):

```
g++ -O2 -std=c++11 -Wall -Wextra -Isrc tests/test_all.cpp -o test_all.exe
.\test_all.exe
```

Whole-program check of the CLI with a prepared input file (PowerShell):

```
g++ -O2 -std=c++11 -Isrc src/main.cpp -o playlist_cli.exe
Get-Content tests/cli_demo_input.txt | .\playlist_cli.exe
```

**Step 3: run the benchmarks** (the last number is the number of repetitions; the median is used)

```
g++ -O2 -std=c++11 -Isrc benchmarks/run_benchmarks.cpp -o run_benchmarks.exe
.\run_benchmarks.exe data/songs_100k.csv benchmarks 3
```

This writes `results_time.csv`, `results_memory.csv`, `results_structure_stats.csv`
and `results_bst_worstcase.csv` into the `benchmarks` folder.

**Step 4: draw the graphs**

```
g++ -O2 -std=c++11 benchmarks/make_plots.cpp -o make_plots.exe
.\make_plots.exe
```

Open `report/plots/index.html` in a web browser to see all graphs. The summary table
is saved in `report/summary_table.md`.

**Step 5: interactive CLI**

```
g++ -O2 -std=c++11 -Isrc src/main.cpp -o playlist_cli.exe
.\playlist_cli.exe
```

The menu loads the dataset, shows info (BST height, hash statistics), plays next/previous,
searches by title and by prefix, adds and removes songs, shuffles, and runs a stress test of
10,000 mixed operations. Every operation runs on all the structures and shows the time of
each one. The stress test also exports time and memory to `benchmarks/cli_stress_results.csv`.

## 6. Benchmark summary

Results at N = 100,000 (time in ms, memory in MB). Paste the table from `report/summary_table.md` here
after running the benchmark on your own computer.

<!-- PASTE report/summary_table.md HERE -->

Graphs: `report/plots/` (open `index.html`).

## 7. AI and reference declaration

* The project was developed with the help of an AI assistant (Claude, by Anthropic), which was used for
  guidance, code drafting and testing. I reviewed the code, ran all the tests and benchmarks myself on my own computer,
  and can explain every part of it.
* The dataset is synthetic. Only the artist names and song titles come from real, publicly known music;
  album names, durations and editions are generated by the program.
* No external libraries are used. Only the C++ standard library (input/output, random numbers, strings,
  timing) and, for the 4th reference baseline only, the standard containers.

## 8. Troubleshooting

* **`No such file or directory` when compiling:** the terminal is not in the project folder. Run `dir src` to check,
  and open the project folder in VS Code (File -> Open Folder).
* **`run_benchmarks.exe` prints "Loading dataset" and then stops without any message:** the memory tracker
  (`src/memory_tracker.h`) does not work with that compiler. Compile with the fallback instead, which asks the
  operating system for the memory numbers:
  `g++ -O2 -std=c++11 -DNO_MEMTRACK -Isrc benchmarks/run_benchmarks.cpp -o run_benchmarks.exe -lpsapi`
* **`make_plots.exe` says it cannot read the CSV files:** run `run_benchmarks.exe` first (it creates them).

## Desktop GUI (Windows)

Run `run_gui.bat`, or:

```
g++ -O2 -std=c++11 -static -Isrc gui/desktop.cpp -o playlist_app.exe -lgdi32
```
