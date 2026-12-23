// main.cpp
// Interactive command-line menu, made for the live demo in the viva.
//
// From one menu you can run the SAME operation on all the data structures
// (Dynamic Array, Doubly Linked List, Hash Table + BST, and the STL reference
// baseline) and see the time each one needs (in microseconds) side by side.
//
// Compile (from the project root folder):
//   g++ -O2 -std=c++11 -Isrc src/main.cpp -o playlist_cli.exe
// Run:
//   .\playlist_cli.exe
#include "memory_tracker.h"   // must be included first (it counts memory)
#include "timer.h"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "csv_loader.h"
#include "doubly_linked_list.h"
#include "dynamic_array.h"
#include "hash_bst_playlist.h"
#include "std_reference_playlist.h"
using namespace std;

const double MB = 1024.0 * 1024.0;
const int NUM = 4;     // 3 structures written from scratch + 1 STL reference baseline
const char* NAMES[NUM] = {"Dynamic Array", "Doubly Linked List", "Hash Table + BST", "STL Reference"};

// ---------------- Program state ----------------
Playlist* lists[NUM] = {nullptr, nullptr, nullptr, nullptr};   // the data structures
HashBSTPlaylist* hb = nullptr;                      // the third one with its real type (for extra functions)
vector<int> liveIds;          // IDs of the songs that exist right now
vector<string> liveTitles;    // titles of the songs that exist right now
long long sink = 0;           // keeps the compiler from removing code during optimization

// Convert a number to text (std::to_string is missing on old MinGW compilers)
string to_string_safe(int x) {
    ostringstream o;
    o << x;
    return o.str();
}

// ---------------- Input helpers ----------------
string ask(const string& prompt) {
    cout << prompt;
    string line;
    if (!getline(cin, line)) {          // end of input (Ctrl+Z / Ctrl+D)
        cout << "\nEnd of input, closing the program.\n";
        exit(0);
    }
    return line;
}

int askInt(const string& prompt, int defaultValue) {
    string s = ask(prompt);
    if (s.empty()) return defaultValue;
    return atoi(s.c_str());
}

void printSong(const Song* s) {
    if (s == nullptr) { cout << "(not found)"; return; }
    cout << "[" << s->id << "] " << s->title << " | " << s->artist << " | "
         << s->genre << " | " << s->duration << "s";
}

bool isLoaded() {
    if (lists[0] == nullptr) {
        cout << "Please load the dataset first (option 1).\n";
        return false;
    }
    return true;
}

void freeAll() {
    for (int i = 0; i < NUM; i++) { delete lists[i]; lists[i] = nullptr; }
    hb = nullptr;
}

// ---------------- 1) Load ----------------
void doLoad() {
    string path = ask("Dataset path [Enter = data/songs_100k.csv]: ");
    if (path.empty()) path = "data/songs_100k.csv";
    int n = askInt("How many songs to load? [Enter = 100000]: ", 100000);

    vector<Song> songs = loadSongs(path, n);
    if (songs.empty()) {
        cout << "Dataset not found. Please run generate_songs.exe first.\n";
        return;
    }

    freeAll();
    liveIds.clear();
    liveTitles.clear();
    Timer timer;

    cout << "\nLoading " << songs.size() << " songs into all the structures...\n";
    cout << left << setw(22) << "Structure" << right << setw(14) << "Time (ms)"
         << setw(14) << "Memory (MB)" << "\n";
    for (int k = 0; k < NUM; k++) {
        size_t before = memtrack::current();
        lists[k] = (k == 0) ? (Playlist*)new DynamicArray()
                 : (k == 1) ? (Playlist*)new DoublyLinkedList()
                 : (k == 2) ? (Playlist*)new HashBSTPlaylist()
                            : (Playlist*)new StdReferencePlaylist();
        timer.begin();
        for (size_t i = 0; i < songs.size(); i++) lists[k]->add(songs[i]);
        double ms = timer.ms();
        double mem = (double)(memtrack::current() - before) / MB;
        cout << left << setw(22) << NAMES[k] << right << fixed << setprecision(2)
             << setw(14) << ms << setw(14) << mem << "\n";
    }
    hb = static_cast<HashBSTPlaylist*>(lists[2]);
    for (size_t i = 0; i < songs.size(); i++) {
        liveIds.push_back(songs[i].id);
        liveTitles.push_back(songs[i].title);
    }
    cout << "Load complete.\n";
}

// ---------------- 2) Info ----------------
void doInfo() {
    if (!isLoaded()) return;
    cout << "\nNumber of songs:\n";
    for (int k = 0; k < NUM; k++) cout << "  " << left << setw(22) << NAMES[k] << lists[k]->size() << "\n";
    cout << "BST height: " << hb->treeHeight()
         << "   (a well balanced tree has a height of about 2*log2(n))\n";
    cout << "Hash table: " << hb->hashBucketCount() << " buckets, longest chain = "
         << hb->longestHashChain() << "\n";
}

// ---------------- 3/4) Next, Previous ----------------
void doStep(bool forward) {
    if (!isLoaded()) return;
    Timer timer;
    cout << "\n" << (forward ? "Play NEXT" : "Play PREVIOUS") << " (all must give the same song):\n";
    for (int k = 0; k < NUM; k++) {
        timer.begin();
        const Song* s = forward ? lists[k]->next() : lists[k]->prev();
        double us = timer.ms() * 1000.0;
        cout << "  " << left << setw(20) << NAMES[k] << ": ";
        printSong(s);
        cout << "   (" << fixed << setprecision(2) << us << " us)\n";
        sink += s ? s->id : 0;
    }
}

// ---------------- 5) Title search ----------------
void doSearch() {
    if (!isLoaded()) return;
    string title = ask("Enter the full title (example: Chala Jata Hoon (Radio Edit) #5): ");
    Timer timer;
    cout << "\nTitle search:\n";
    for (int k = 0; k < NUM; k++) {
        timer.begin();
        const Song* s = lists[k]->searchByTitle(title);
        double us = timer.ms() * 1000.0;
        cout << "  " << left << setw(20) << NAMES[k] << ": ";
        printSong(s);
        cout << "   (" << fixed << setprecision(2) << us << " us)\n";
        sink += s ? s->id : 0;
    }
}

// ---------------- 6) Prefix search ----------------
void doPrefix() {
    if (!isLoaded()) return;
    string prefix = ask("Enter a prefix (example: Chupke): ");
    int limit = askInt("Maximum number of results? [Enter = 10]: ", 10);
    Timer timer;
    timer.begin();
    GrowArray<const Song*> r;
    int found = hb->searchPrefix(prefix, limit, r);
    double us = timer.ms() * 1000.0;
    cout << "\nHash Table + BST prefix search: " << found << " results ("
         << fixed << setprecision(2) << us << " us)\n";
    for (int i = 0; i < r.size(); i++) { cout << "  "; printSong(r[i]); cout << "\n"; }
    cout << "(The array and the linked list would need a full scan for a prefix search. "
         << "This is a special strength of the BST.)\n";
}

// ---------------- 7) Add ----------------
void doAdd() {
    if (!isLoaded()) return;
    Song s;
    s.id = askInt("ID of the new song (a unique number): ", 0);
    if (s.id <= 0) { cout << "The ID must be a positive number.\n"; return; }
    if (hb->searchById(s.id) != nullptr) { cout << "This ID already exists.\n"; return; }
    s.title = ask("Title (do not use a comma ','): ");
    s.artist = ask("Artist: ");
    s.album = "Custom Album";
    s.genre = ask("Genre: ");
    s.duration = askInt("Duration (seconds): ", 200);
    if (s.title.find(',') != string::npos) { cout << "The title must not contain a comma.\n"; return; }

    Timer timer;
    cout << "\nAdd song:\n";
    for (int k = 0; k < NUM; k++) {
        timer.begin();
        lists[k]->add(s);
        double us = timer.ms() * 1000.0;
        cout << "  " << left << setw(20) << NAMES[k] << ": " << fixed << setprecision(2) << us << " us\n";
    }
    liveIds.push_back(s.id);
    liveTitles.push_back(s.title);
    cout << "The song was added at the end of all the structures.\n";
}

// ---------------- 8) Remove ----------------
void doRemove() {
    if (!isLoaded()) return;
    int id = askInt("ID of the song to delete: ", 0);
    Timer timer;
    cout << "\nRemove ID " << id << ":\n";
    bool removed = false;
    for (int k = 0; k < NUM; k++) {
        timer.begin();
        bool ok = lists[k]->removeById(id);
        double us = timer.ms() * 1000.0;
        cout << "  " << left << setw(20) << NAMES[k] << ": " << (ok ? "deleted" : "ID not found")
             << "   (" << fixed << setprecision(2) << us << " us)\n";
        removed = removed || ok;
    }
    if (removed) {
        for (size_t i = 0; i < liveIds.size(); i++) {
            if (liveIds[i] == id) {
                liveIds[i] = liveIds.back(); liveIds.pop_back();
                liveTitles[i] = liveTitles.back(); liveTitles.pop_back();
                break;
            }
        }
    }
}

// ---------------- 9) Shuffle ----------------
void doShuffle() {
    if (!isLoaded()) return;
    unsigned seed = (unsigned)askInt("Shuffle seed (any number) [Enter = 42]: ", 42);
    Timer timer;
    cout << "\nShuffle (same seed on all of them, so the order is the same):\n";
    for (int k = 0; k < NUM; k++) {
        timer.begin();
        lists[k]->shuffle(seed);
        double ms = timer.ms();
        cout << "  " << left << setw(20) << NAMES[k] << ": " << fixed << setprecision(3) << ms << " ms\n";
    }
    cout << "Now press option 3 (next): all of them will play the same first song.\n";
}

// ---------------- 10) Stress test ----------------
enum { ST_ADD, ST_REMOVE, ST_NEXT, ST_PREV, ST_SEARCH, ST_SHUFFLE };

struct Op {
    int type;
    int id;
    Song song;
    string title;
    unsigned seed;
};

void doStress() {
    if (!isLoaded()) return;
    int total = askInt("How many mixed operations? [Enter = 10000]: ", 10000);
    if (total < 1) total = 10000;

    // Create the operations first, so all structures run exactly the same ones
    mt19937 rng(2026);
    vector<int> ids = liveIds;
    vector<string> titles = liveTitles;
    vector<Op> ops;
    int newId = 5000000;   // must stay above every ID that already exists
    for (size_t i = 0; i < ids.size(); i++) if (ids[i] >= newId) newId = ids[i] + 1;
    for (int k = 0; k < total; k++) {
        Op op;
        op.id = 0; op.seed = 0;
        int r = (int)(rng() % 1000);
        if (r < 250) {                                    // 25% add
            op.type = ST_ADD;
            op.song.id = newId++;
            op.song.title = "Stress Song " + string(1, (char)('A' + (int)(rng() % 26))) + " " + to_string_safe(op.song.id);
            op.song.artist = "Stress Artist";
            op.song.album = "Stress Album";
            op.song.genre = "Test";
            op.song.duration = 200;
            ids.push_back(op.song.id);
            titles.push_back(op.song.title);
        } else if (r < 400) {                             // 15% remove
            op.type = ST_REMOVE;
            if (!ids.empty() && rng() % 20 != 0) {
                size_t pos = rng() % ids.size();
                op.id = ids[pos];
                ids[pos] = ids.back(); ids.pop_back();
                titles[pos] = titles.back(); titles.pop_back();
            } else {
                op.id = -1 - (int)(rng() % 1000);         // negative IDs never exist
            }
        } else if (r < 600) { op.type = ST_NEXT; }        // 20% next
        else if (r < 700) { op.type = ST_PREV; }          // 10% previous
        else if (r < 990) {                               // 29% search
            op.type = ST_SEARCH;
            if (!titles.empty() && rng() % 10 != 0) op.title = titles[rng() % titles.size()];
            else op.title = "Not A Real Song Title";      // a search that finds nothing
        } else {                                          // 1% shuffle
            op.type = ST_SHUFFLE;
            op.seed = (unsigned)rng();
        }
        ops.push_back(op);
    }

    cout << "\nRunning " << total << " mixed operations (add 25%, remove 15%, next 20%, "
         << "previous 10%, search 29%, shuffle 1%)...\n";
    double msResult[NUM];
    double memPeak[NUM];     // highest extra memory used during the stress test (MB)
    double memGrowth[NUM];   // memory difference between the end and the start (MB)
    long long checks[NUM];
    Timer timer;
    for (int k = 0; k < NUM; k++) {
        long long sum = 0;
        size_t memBase = memtrack::current();
        memtrack::resetPeak();
        timer.begin();
        for (size_t i = 0; i < ops.size(); i++) {
            const Op& op = ops[i];
            switch (op.type) {
                case ST_ADD: lists[k]->add(op.song); break;
                case ST_REMOVE: sum += lists[k]->removeById(op.id) ? 1 : 0; break;
                case ST_NEXT: { const Song* s = lists[k]->next(); sum += s ? s->id : -1; break; }
                case ST_PREV: { const Song* s = lists[k]->prev(); sum += s ? s->id : -1; break; }
                case ST_SEARCH: { const Song* s = lists[k]->searchByTitle(op.title); sum += s ? s->id : -1; break; }
                default: lists[k]->shuffle(op.seed); break;
            }
        }
        msResult[k] = timer.ms();
        memPeak[k] = (double)(memtrack::peak() - memBase) / MB;
        memGrowth[k] = ((double)memtrack::current() - (double)memBase) / MB;
        checks[k] = sum;
        sink += sum;
        cout << "  " << left << setw(22) << NAMES[k] << right << fixed << setprecision(2)
             << setw(12) << msResult[k] << " ms" << setw(12) << memPeak[k] << " MB peak\n";
    }
    liveIds = ids;
    liveTitles = titles;
    bool same = (checks[0] == checks[1] && checks[1] == checks[2] && checks[2] == checks[3]);
    cout << "Correctness check (all gave the same answers): " << (same ? "PASS" : "FAIL") << "\n";

    int best = 0, worst = 0;
    for (int k = 1; k < 3; k++) {
        if (msResult[k] < msResult[best]) best = k;
        if (msResult[k] > msResult[worst]) worst = k;
    }
    cout << "Fastest of the three from-scratch structures: " << NAMES[best]
         << ",  slowest: " << NAMES[worst] << "\n";
    cout << "(The STL reference is only for comparison and is not part of this verdict.)\n";

    // CSV export
    string file = "benchmarks/cli_stress_results.csv";
    ofstream out(file.c_str());
    if (out.is_open()) {
        out << "structure,operations,dataset_size_after,total_ms,peak_extra_memory_mb,"
            << "memory_change_mb,answers_match\n";
        for (int k = 0; k < NUM; k++) {
            out << NAMES[k] << ',' << total << ',' << lists[k]->size() << ',' << msResult[k] << ','
                << memPeak[k] << ',' << memGrowth[k] << ',' << (same ? "yes" : "no") << '\n';
        }
        cout << "Results saved to CSV: " << file << "\n";
    } else {
        cout << "Could not save the CSV (does the benchmarks folder exist?)\n";
    }
}

// ---------------- Menu ----------------
void printMenu() {
    cout << "\n==============================================\n"
         << " Music Playlist & Shuffle Engine (CLI)\n"
         << "==============================================\n"
         << " 1  Load dataset\n"
         << " 2  Info (size, BST height, hash statistics)\n"
         << " 3  Play NEXT\n"
         << " 4  Play PREVIOUS\n"
         << " 5  Search by title (compare all structures)\n"
         << " 6  Prefix search (Hash Table + BST)\n"
         << " 7  Add song\n"
         << " 8  Remove song by ID\n"
         << " 9  Shuffle\n"
         << " 10 Stress test (mixed operations) + CSV export\n"
         << " 0  Exit\n";
}

int main() {
    cout << "Welcome! Please load the dataset first (option 1).\n";
    while (true) {
        printMenu();
        int choice = askInt("Your choice: ", -1);
        switch (choice) {
            case 1: doLoad(); break;
            case 2: doInfo(); break;
            case 3: doStep(true); break;
            case 4: doStep(false); break;
            case 5: doSearch(); break;
            case 6: doPrefix(); break;
            case 7: doAdd(); break;
            case 8: doRemove(); break;
            case 9: doShuffle(); break;
            case 10: doStress(); break;
            case 0: freeAll(); cout << "Goodbye!\n"; return (sink == 42) ? 1 : 0;
            default: cout << "Invalid choice. Please enter a number from 0 to 10.\n";
        }
    }
}
