// run_benchmarks.cpp
// Runs the three data structures (Dynamic Array, Doubly Linked List,
// Hash Table + BST) and the STL reference baseline on the SAME songs and the
// SAME operations, and measures time and memory.
//
// How to run (from the project root folder):
//   g++ -O2 -std=c++11 -Isrc benchmarks/run_benchmarks.cpp -o run_benchmarks.exe
//   .\run_benchmarks.exe                       (default: data/songs_100k.csv, 3 repetitions)
//   .\run_benchmarks.exe data/songs_100k.csv benchmarks 3
//                        ^dataset             ^output folder ^repetitions
//
// Output CSV files (written to the output folder):
//   results_time.csv             time (ms) for every structure, every N, every operation
//   results_memory.csv           memory (MB) for every structure and every N
//   results_structure_stats.csv  hash chain length and BST height (for the report)
//   results_bst_worstcase.csv    BST sorted-insertion vs random-insertion comparison
#include "../src/memory_tracker.h"   // must be included first (it replaces new/delete)
#include "../src/timer.h"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "../src/csv_loader.h"
#include "../src/doubly_linked_list.h"
#include "../src/dynamic_array.h"
#include "../src/hash_bst_playlist.h"
#include "../src/std_reference_playlist.h"
using namespace std;

// ---------------- Settings ----------------
const int NUM_STRUCTURES = 4;   // 3 from scratch + 1 STL reference baseline
const int SIZES[4] = {10000, 25000, 50000, 100000};   // the values of N
const int SEARCH_QUERIES = 1000;       // number of title searches
const int REMOVE_COUNT = 500;          // number of removes
const int NEXT_PREV_CALLS = 100000;    // number of next and previous calls
const int SHUFFLE_COUNT = 3;           // number of shuffles
const int STRESS_OPS = 10000;          // number of mixed operations (minimum 10,000)

// List of operations (this is also the order of the results)
enum OpKind { OP_BUILD, OP_SEARCH, OP_NEXT, OP_PREV, OP_SHUFFLE, OP_REMOVE, OP_STRESS, NUM_OPS };
const char* OP_NAMES[NUM_OPS] = {"add_all", "search_title", "play_next", "play_previous",
                                 "shuffle", "remove", "stress_mixed"};

// Types of operations in the stress test
enum StressType { ST_ADD, ST_REMOVE, ST_NEXT, ST_PREV, ST_SEARCH, ST_SHUFFLE };

const double MB = 1024.0 * 1024.0;

// Makes sure the results are used, so the compiler cannot delete the work
long long globalSink = 0;

// ---------------- Helper structures ----------------
struct StressOp {
    int type;
    int id;          // used by remove
    Song song;       // used by add
    string title;    // used by search
    unsigned seed;   // used by shuffle
};

struct Workload {
    vector<string> searchTitles;
    vector<int> removeIds;
    vector<StressOp> stress;
};

struct Measurement {
    double ms[NUM_OPS];
    double memAfterBuild;
    double memBuildPeak;
    double memStressPeak;
    long long checksum;
    int bstHeight;
    int hashChain;
    int hashBuckets;
};

Playlist* makePlaylist(int kind) {
    if (kind == 0) return new DynamicArray();
    if (kind == 1) return new DoublyLinkedList();
    if (kind == 2) return new HashBSTPlaylist();
    return new StdReferencePlaylist();
}

string structureName(int kind) {
    if (kind == 0) return "DynamicArray";
    if (kind == 1) return "DoublyLinkedList";
    if (kind == 2) return "HashTable+BST";
    return "StdReference";
}

int opCount(int op, int n) {
    switch (op) {
        case OP_BUILD: return n;
        case OP_SEARCH: return SEARCH_QUERIES;
        case OP_NEXT: return NEXT_PREV_CALLS;
        case OP_PREV: return NEXT_PREV_CALLS;
        case OP_SHUFFLE: return SHUFFLE_COUNT;
        case OP_REMOVE: return REMOVE_COUNT;
        default: return STRESS_OPS;
    }
}

// ---------------- Building the workload ----------------
// ONE workload is created for each N, so all three structures run exactly the
// same operations (a fair comparison).
Workload makeWorkload(const vector<Song>& songs, int n) {
    Workload w;
    mt19937 rng(12345);

    // Titles of existing songs for the search test
    for (int i = 0; i < SEARCH_QUERIES; i++) {
        w.searchTitles.push_back(songs[rng() % n].title);
    }

    // Distinct random IDs for the remove test
    vector<int> ids;
    for (int i = 0; i < n; i++) ids.push_back(songs[i].id);
    for (int i = 0; i < REMOVE_COUNT; i++) {
        int j = i + (int)(rng() % (n - i));
        swap(ids[i], ids[j]);
        w.removeIds.push_back(ids[i]);
    }

    // Stress test: mixed operations. "live" lists hold the songs that exist at each moment.
    vector<int> liveIds;
    vector<string> liveTitles;
    for (int i = 0; i < n; i++) {
        liveIds.push_back(songs[i].id);
        liveTitles.push_back(songs[i].title);
    }
    int newId = 1000000;
    for (int k = 0; k < STRESS_OPS; k++) {
        StressOp op;
        op.id = 0;
        op.seed = 0;
        int r = (int)(rng() % 1000);

        if (r < 250) {                                   // 25% add
            op.type = ST_ADD;
            op.song = songs[rng() % n];
            op.song.id = newId;
            ostringstream t;
            t << op.song.title << " Bonus " << newId;
            op.song.title = t.str();
            liveIds.push_back(op.song.id);
            liveTitles.push_back(op.song.title);
            newId++;
        } else if (r < 400) {                            // 15% remove
            op.type = ST_REMOVE;
            if (!liveIds.empty() && rng() % 20 != 0) {
                int pos = (int)(rng() % liveIds.size());
                op.id = liveIds[pos];
                liveIds[pos] = liveIds.back(); liveIds.pop_back();
                liveTitles[pos] = liveTitles.back(); liveTitles.pop_back();
            } else {
                op.id = 9000000 + (int)(rng() % 1000);   // an ID that does not exist
            }
        } else if (r < 600) {                            // 20% next
            op.type = ST_NEXT;
        } else if (r < 700) {                            // 10% previous
            op.type = ST_PREV;
        } else if (r < 990) {                            // 29% search
            op.type = ST_SEARCH;
            if (!liveTitles.empty() && rng() % 10 != 0) op.title = liveTitles[rng() % liveTitles.size()];
            else op.title = "Not A Real Song Title";     // a miss (not in the playlist)
        } else {                                         // 1% shuffle
            op.type = ST_SHUFFLE;
            op.seed = (unsigned)rng();
        }
        w.stress.push_back(op);
    }
    return w;
}

// ---------------- One structure, one N, one run ----------------
Measurement runOnce(int kind, const vector<Song>& songs, int n, const Workload& w) {
    Measurement m;
    for (int i = 0; i < NUM_OPS; i++) m.ms[i] = 0;
    m.checksum = 0;
    m.bstHeight = 0; m.hashChain = 0; m.hashBuckets = 0;
    Timer timer;
    long long sum = 0;

    // ---- Part 1: the separate operations ----
    size_t base = memtrack::current();
    memtrack::resetPeak();
    Playlist* p = makePlaylist(kind);

    // 1) Build: add n songs
    timer.begin();
    for (int i = 0; i < n; i++) p->add(songs[i]);
    m.ms[OP_BUILD] = timer.ms();
    m.memAfterBuild = (double)(memtrack::current() - base) / MB;
    m.memBuildPeak = (double)(memtrack::peak() - base) / MB;

    HashBSTPlaylist* hb = dynamic_cast<HashBSTPlaylist*>(p);
    if (hb != nullptr) {
        m.bstHeight = hb->treeHeight();
        m.hashChain = hb->longestHashChain();
        m.hashBuckets = hb->hashBucketCount();
    }

    // 2) Title search
    timer.begin();
    for (size_t i = 0; i < w.searchTitles.size(); i++) {
        const Song* s = p->searchByTitle(w.searchTitles[i]);
        sum += (s != nullptr) ? s->id : -1;
    }
    m.ms[OP_SEARCH] = timer.ms();

    // 3) Play next
    timer.begin();
    for (int i = 0; i < NEXT_PREV_CALLS; i++) sum += p->next()->id;
    m.ms[OP_NEXT] = timer.ms();

    // 4) Play previous
    timer.begin();
    for (int i = 0; i < NEXT_PREV_CALLS; i++) sum += p->prev()->id;
    m.ms[OP_PREV] = timer.ms();

    // 5) Shuffle
    timer.begin();
    for (int i = 0; i < SHUFFLE_COUNT; i++) p->shuffle(100 + i);
    m.ms[OP_SHUFFLE] = timer.ms();
    sum += p->next()->id;   // first song after the shuffle (must be the same for all structures)

    // 6) Remove
    timer.begin();
    for (size_t i = 0; i < w.removeIds.size(); i++) {
        sum += p->removeById(w.removeIds[i]) ? 1 : 0;
    }
    m.ms[OP_REMOVE] = timer.ms();
    sum += p->size();

    delete p;

    // ---- Part 2: stress test (on a freshly built structure) ----
    base = memtrack::current();
    Playlist* q = makePlaylist(kind);
    for (int i = 0; i < n; i++) q->add(songs[i]);   // build (this time is not counted)
    memtrack::resetPeak();

    timer.begin();
    for (size_t k = 0; k < w.stress.size(); k++) {
        const StressOp& op = w.stress[k];
        switch (op.type) {
            case ST_ADD: q->add(op.song); break;
            case ST_REMOVE: sum += q->removeById(op.id) ? 1 : 0; break;
            case ST_NEXT: { const Song* s = q->next(); sum += s ? s->id : -1; break; }
            case ST_PREV: { const Song* s = q->prev(); sum += s ? s->id : -1; break; }
            case ST_SEARCH: { const Song* s = q->searchByTitle(op.title); sum += s ? s->id : -1; break; }
            default: q->shuffle(op.seed); break;
        }
    }
    m.ms[OP_STRESS] = timer.ms();
    m.memStressPeak = (double)(memtrack::peak() - base) / MB;
    sum += q->size();
    delete q;

    m.checksum = sum;
    globalSink += sum;
    return m;
}

// ---------------- Median (the middle value) ----------------
double median(vector<double> v) {
    sort(v.begin(), v.end());
    return v[v.size() / 2];
}

// ---------------- BST worst-case experiment ----------------
bool titleLess(const Song& a, const Song& b) { return a.title < b.title; }

void runWorstCase(const vector<Song>& songs, const string& outDir) {
    cout << "\n=== BST worst case: random vs sorted insertion ===\n";
    ofstream f((outDir + "/results_bst_worstcase.csv").c_str());
    f << "n,insertion_order,build_ms,bst_height,search_ms_for_500_queries\n";

    int sizes[4] = {2000, 5000, 10000, 20000};
    for (int s = 0; s < 4; s++) {
        int n = sizes[s];
        if (n > (int)songs.size()) break;
        vector<Song> randomOrder(songs.begin(), songs.begin() + n);
        vector<Song> sortedOrder = randomOrder;
        sort(sortedOrder.begin(), sortedOrder.end(), titleLess);

        for (int pass = 0; pass < 2; pass++) {
            const vector<Song>& data = (pass == 0) ? randomOrder : sortedOrder;
            const char* label = (pass == 0) ? "random" : "sorted";
            Timer timer;
            HashBSTPlaylist* p = new HashBSTPlaylist();
            timer.begin();
            for (int i = 0; i < n; i++) p->add(data[i]);
            double buildMs = timer.ms();
            int height = p->treeHeight();

            mt19937 rng(7);
            timer.begin();
            for (int i = 0; i < 500; i++) {
                const Song* r = p->searchByTitle(randomOrder[rng() % n].title);
                globalSink += (r != nullptr) ? r->id : -1;
            }
            double searchMs = timer.ms();
            delete p;

            f << n << ',' << label << ',' << buildMs << ',' << height << ',' << searchMs << '\n';
            cout << "  N=" << setw(6) << n << "  " << setw(6) << label << " insert:  build "
                 << fixed << setprecision(2) << setw(9) << buildMs << " ms, height "
                 << setw(6) << height << ", 500 searches " << setw(8) << searchMs << " ms\n";
        }
    }
}

// ---------------- main ----------------
int main(int argc, char* argv[]) {
    string dataset = "data/songs_100k.csv";
    string outDir = "benchmarks";
    int reps = 3;
    if (argc > 1) dataset = argv[1];
    if (argc > 2) outDir = argv[2];
    if (argc > 3) reps = atoi(argv[3]);
    if (reps < 1) reps = 1;

#ifdef NO_MEMTRACK
    cout << "NOTE: memory is measured by the operating system (less exact than the default tracker).\n";
#endif
    cout << "Loading dataset: " << dataset << endl;
    vector<Song> songs = loadSongs(dataset);
    if (songs.empty()) {
        cerr << "Dataset not found or empty. Please run generate_songs.exe first.\n";
        return 1;
    }
    cout << songs.size() << " songs loaded. Repetitions: " << reps << " (the median is used)\n";

    ofstream timeCsv((outDir + "/results_time.csv").c_str());
    ofstream memCsv((outDir + "/results_memory.csv").c_str());
    ofstream statCsv((outDir + "/results_structure_stats.csv").c_str());
    if (!timeCsv.is_open() || !memCsv.is_open() || !statCsv.is_open()) {
        cerr << "Output folder not found: " << outDir << "\n";
        return 1;
    }
    timeCsv << "structure,n,operation,ops,total_ms,avg_us_per_op\n";
    memCsv << "structure,n,after_build_mb,build_peak_mb,stress_peak_mb\n";
    statCsv << "n,bst_height,hash_longest_chain,hash_buckets\n";

    bool allConsistent = true;

    for (int si = 0; si < 4; si++) {
        int n = SIZES[si];
        if (n > (int)songs.size()) { cout << "N=" << n << " skipped (the dataset is smaller)\n"; continue; }

        Workload w = makeWorkload(songs, n);
        cout << "\n=== N = " << n << " ===\n";
        long long firstChecksum = 0;

        for (int kind = 0; kind < NUM_STRUCTURES; kind++) {
            vector<Measurement> runs;
            for (int r = 0; r < reps; r++) {
                cout << "  " << setw(17) << left << structureName(kind) << right
                     << " rep " << (r + 1) << "/" << reps << " ..." << flush;
                runs.push_back(runOnce(kind, songs, n, w));
                cout << " done\n";
            }

            // Median time of every operation
            double med[NUM_OPS];
            for (int op = 0; op < NUM_OPS; op++) {
                vector<double> v;
                for (size_t r = 0; r < runs.size(); r++) v.push_back(runs[r].ms[op]);
                med[op] = median(v);
                int ops = opCount(op, n);
                timeCsv << structureName(kind) << ',' << n << ',' << OP_NAMES[op] << ',' << ops << ','
                        << med[op] << ',' << (med[op] * 1000.0 / ops) << '\n';
            }
            const Measurement& last = runs.back();   // memory is the same in every run
            memCsv << structureName(kind) << ',' << n << ',' << last.memAfterBuild << ','
                   << last.memBuildPeak << ',' << last.memStressPeak << '\n';
            if (kind == 2) {
                statCsv << n << ',' << last.bstHeight << ',' << last.hashChain << ',' << last.hashBuckets << '\n';
            }

            // The checksum must be the same for all of them (it means they gave the same answers)
            if (kind == 0) firstChecksum = last.checksum;
            else if (last.checksum != firstChecksum) allConsistent = false;

            cout << "    add " << fixed << setprecision(2) << med[OP_BUILD] << " ms | search " << med[OP_SEARCH]
                 << " | next " << med[OP_NEXT] << " | prev " << med[OP_PREV] << " | shuffle " << med[OP_SHUFFLE]
                 << " | remove " << med[OP_REMOVE] << " | stress " << med[OP_STRESS]
                 << " | mem " << last.memAfterBuild << " MB\n";
        }
    }

    cout << "\nCorrectness check (did all structures give the same answers?): "
         << (allConsistent ? "PASS" : "FAIL") << "\n";

    runWorstCase(songs, outDir);

    cout << "\nCSV files were saved in the '" << outDir << "' folder.\n";
    if (globalSink == 42) cout << " ";   // "uses" the sink so it is not optimized away (never printed)
    return allConsistent ? 0 : 2;
}
