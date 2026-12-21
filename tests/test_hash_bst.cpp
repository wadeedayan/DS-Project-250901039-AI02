// test_hash_bst.cpp
// Special tests for the Hash Table and the BST, plus a "comparison test":
// thousands of random operations run on all four structures, and we check that
// all of them always give the same answer.
// How to run:
//   g++ -std=c++11 -Wall -Wextra -Isrc tests/test_hash_bst.cpp -o test_hash_bst.exe
//   .\test_hash_bst.exe
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <vector>
#include "../src/csv_loader.h"
#include "../src/dynamic_array.h"
#include "../src/doubly_linked_list.h"
#include "../src/grow_array.h"
#include "../src/hash_bst_playlist.h"
#include "../src/std_reference_playlist.h"
using namespace std;

int passed = 0, failed = 0;

void check(bool cond, const string& msg) {
    if (cond) { passed++; }
    else { failed++; cout << "  FAIL: " << msg << "\n"; }
}

Song makeSong(int id, const string& title) {
    Song s;
    s.id = id;
    s.title = title;
    s.artist = "A";
    s.album = "B";
    s.genre = "Pop";
    s.duration = 100;
    return s;
}

string numberedTitle(const string& base, int n) {
    ostringstream o;
    o << base << " " << setw(6) << setfill('0') << n;   // 000001, 000002 ... (keeps sorted order)
    return o.str();
}

// ---- GrowArray alone (our own stack / list) ----
void testGrowArray() {
    cout << "Testing GrowArray ...\n";
    GrowArray<int> g;
    check(g.empty() && g.size() == 0, "starts empty");
    for (int i = 0; i < 1000; i++) g.push_back(i);
    check(g.size() == 1000 && g[0] == 0 && g[999] == 999, "grows and keeps the values");
    check(g.back() == 999, "back() is the last value");
    g.pop_back();
    check(g.size() == 999 && g.back() == 998, "pop_back removes the last value");
    g.clear();
    check(g.empty(), "clear empties it");
    g.push_back(5);
    check(g.size() == 1 && g[0] == 5, "usable again after clear");
}

// ---- Hash Table alone ----
void testHashTable() {
    cout << "Testing HashTable ...\n";
    HashTable<int> h;
    check(h.find(5) == nullptr, "find returns nullptr in an empty table");
    check(!h.remove(5), "remove returns false in an empty table");
    for (int i = 0; i < 100000; i++) check(h.insert(i, i * 2), "insert");
    check(!h.insert(7, 0), "a duplicate key is rejected");
    check(h.size() == 100000, "size is 100000");
    bool allFound = true;
    for (int i = 0; i < 100000; i++) {
        int* v = h.find(i);
        if (v == nullptr || *v != i * 2) allFound = false;
    }
    check(allFound, "all keys are found after rehashing");
    check(h.find(-1) == nullptr && h.find(100000) == nullptr, "missing keys are not found");
    cout << "  buckets: " << h.bucketTotal() << ", longest chain: " << h.longestChain() << "\n";
    check(h.longestChain() < 20, "chains are short (the hash function is good)");
    for (int i = 0; i < 100000; i += 2) check(h.remove(i), "remove");
    check(h.size() == 50000, "size is 50000");
    check(h.find(2) == nullptr && h.find(3) != nullptr, "the correct keys were removed");
}

// ---- BST alone ----
void testBst() {
    cout << "Testing BST ...\n";
    vector<Song> songs;
    songs.push_back(makeSong(1, "Alpha 1"));
    songs.push_back(makeSong(2, "Alpha 2"));
    songs.push_back(makeSong(3, "Beta 1"));
    songs.push_back(makeSong(4, "Alphabet 3"));
    songs.push_back(makeSong(5, "Gamma"));
    TitleBST t;
    for (size_t i = 0; i < songs.size(); i++) t.insert(&songs[i]);
    check(t.size() == 5, "size is 5");

    // Prefix search
    GrowArray<const Song*> r;
    check(t.findPrefix("Alpha", 100, r) == 3, "prefix 'Alpha' gives 3 songs");
    check(r.size() == 3 && r[0]->title == "Alpha 1" && r[1]->title == "Alpha 2" &&
          r[2]->title == "Alphabet 3", "prefix results are in sorted order");
    check(t.findPrefix("Alpha", 2, r) == 2, "the limit works");
    check(t.findPrefix("Zed", 10, r) == 0 && r.empty(), "a prefix that does not exist");
    check(t.findPrefix("", 100, r) == 5, "an empty prefix returns everything");

    // Delete a node that can have two children
    check(t.remove(&songs[1]), "remove Alpha 2");
    check(t.findTitle("Alpha 2") == nullptr, "Alpha 2 is not found anymore");
    check(t.findTitle("Alpha 1") != nullptr && t.findTitle("Gamma") != nullptr,
          "the other songs are still there");
    check(t.findPrefix("", 100, r) == 4, "4 songs are left");
    check(!t.remove(&songs[1]), "removing it again returns false");
    for (size_t i = 0; i < songs.size(); i++) t.remove(&songs[i]);
    check(t.size() == 0 && t.height() == 0, "the tree is empty after removing everything");

    // Songs with the same title (duplicate titles)
    Song d1 = makeSong(10, "Same");
    Song d2 = makeSong(11, "Same");
    TitleBST t2;
    t2.insert(&d1);
    t2.insert(&d2);
    check(t2.findTitle("Same") != nullptr, "a duplicate title is found");
    t2.remove(&d1);
    check(t2.findTitle("Same") != nullptr && t2.findTitle("Same")->id == 11,
          "the other song is still found after removing one");
    t2.remove(&d2);
    check(t2.findTitle("Same") == nullptr, "not found after removing both");
}

// ---- BST worst case: sorted insertion ----
void testWorstCase() {
    cout << "Testing BST worst case (sorted insertion) ...\n";
    const int N = 5000;
    vector<Song> songs;
    for (int i = 1; i <= N; i++) songs.push_back(makeSong(i, numberedTitle("T", i)));

    TitleBST sortedTree;
    for (int i = 0; i < N; i++) sortedTree.insert(&songs[i]);
    check(sortedTree.height() == N, "sorted insertion makes the height N (a straight line)");

    // Insert the same songs in shuffled order
    vector<int> order;
    for (int i = 0; i < N; i++) order.push_back(i);
    mt19937 rng(1);
    for (int i = N - 1; i > 0; i--) swap(order[i], order[rng() % (i + 1)]);
    TitleBST randomTree;
    for (int i = 0; i < N; i++) randomTree.insert(&songs[order[i]]);
    cout << "  sorted insert height: " << sortedTree.height()
         << ", shuffled insert height: " << randomTree.height() << "\n";
    check(randomTree.height() < 60, "shuffled insertion keeps the tree short (almost balanced)");

    // Search and remove must still work on the straight-line tree
    check(sortedTree.findTitle(numberedTitle("T", 4321)) != nullptr, "search in the worst-case tree");
    check(sortedTree.remove(&songs[0]) && sortedTree.size() == N - 1, "remove in the worst-case tree");
}

// ---- Comparison of all three structures (differential test) ----
void testDifferential() {
    cout << "Testing all four structures against each other (30000 random operations) ...\n";
    DynamicArray arr;
    DoublyLinkedList list;
    HashBSTPlaylist hb;
    StdReferencePlaylist ref;
    mt19937 rng(2026);
    vector<int> live;   // IDs that exist right now
    int nextId = 1;
    bool allSame = true;

    for (int step = 0; step < 30000; step++) {
        int op = (int)(rng() % 100);
        if (op < 35) {                                   // add
            Song s = makeSong(nextId, numberedTitle("Song", nextId));
            arr.add(s); list.add(s); hb.add(s); ref.add(s);
            live.push_back(nextId);
            nextId++;
        } else if (op < 55) {                            // remove (sometimes a missing ID)
            int id;
            if (!live.empty() && rng() % 10 != 0) {
                int pos = (int)(rng() % live.size());
                id = live[pos];
                live[pos] = live.back();
                live.pop_back();
            } else {
                id = 900000 + (int)(rng() % 100);
            }
            bool a = arr.removeById(id), b = list.removeById(id), c = hb.removeById(id);
            bool e = ref.removeById(id);
            if (!(a == b && b == c && c == e)) allSame = false;
        } else if (op < 70) {                            // next
            const Song* a = arr.next(); const Song* b = list.next(); const Song* c = hb.next();
            const Song* e = ref.next();
            if ((a == nullptr) != (b == nullptr) || (b == nullptr) != (c == nullptr) ||
                (c == nullptr) != (e == nullptr)) allSame = false;
            else if (a != nullptr && !(a->id == b->id && b->id == c->id && c->id == e->id)) allSame = false;
        } else if (op < 85) {                            // prev
            const Song* a = arr.prev(); const Song* b = list.prev(); const Song* c = hb.prev();
            const Song* e = ref.prev();
            if ((a == nullptr) != (b == nullptr) || (b == nullptr) != (c == nullptr) ||
                (c == nullptr) != (e == nullptr)) allSame = false;
            else if (a != nullptr && !(a->id == b->id && b->id == c->id && c->id == e->id)) allSame = false;
        } else if (op < 93) {                            // search
            int id = (int)(rng() % (nextId + 5));
            string t = numberedTitle("Song", id);
            bool a = arr.searchByTitle(t) != nullptr;
            bool b = list.searchByTitle(t) != nullptr;
            bool c = hb.searchByTitle(t) != nullptr;
            bool d = hb.searchById(id) != nullptr;
            bool e = ref.searchByTitle(t) != nullptr;
            if (!(a == b && b == c && c == d && d == e)) allSame = false;
        } else if (op < 95) {                            // shuffle (the same seed for all three)
            unsigned seed = (unsigned)rng();
            arr.shuffle(seed); list.shuffle(seed); hb.shuffle(seed); ref.shuffle(seed);
        }
        if (!(arr.size() == list.size() && list.size() == hb.size() &&
              hb.size() == ref.size() && ref.size() == (int)live.size())) allSame = false;
        if (!allSame) { cout << "  first difference at step " << step << "\n"; break; }
    }
    check(allSame, "all four give the same answer in 30000 operations");
    cout << "  final size: " << hb.size() << ", BST height: " << hb.treeHeight()
         << ", longest hash chain: " << hb.longestHashChain() << "\n";
}

// ---- On the real dataset (if it exists) ----
void testRealData() {
    vector<Song> songs = loadSongs("data/songs_100k.csv");
    if (songs.empty()) { cout << "(data/songs_100k.csv not found, this test is skipped)\n"; return; }
    cout << "Testing HashBSTPlaylist on the 100k dataset ...\n";

    HashBSTPlaylist hb;
    for (size_t i = 0; i < songs.size(); i++) hb.add(songs[i]);
    check(hb.size() == 100000, "100000 songs added");
    cout << "  BST height (in dataset order): " << hb.treeHeight()
         << ", longest hash chain: " << hb.longestHashChain() << "\n";

    check(hb.searchById(54321) != nullptr && hb.searchById(54321)->id == 54321, "search by ID");
    check(hb.searchByTitle(songs[999].title) != nullptr, "search by title");
    GrowArray<const Song*> pre;
    check(hb.searchPrefix("Chupke Chupke", 10, pre) == 10, "prefix 'Chupke Chupke' gives 10 results");

    // Remove all 100k songs. The structure must become empty and still be usable.
    for (size_t i = 0; i < songs.size(); i++) check(hb.removeById(songs[i].id), "remove");
    check(hb.size() == 0 && hb.next() == nullptr, "empty after removing everything");
}

int main() {
    testGrowArray();
    testHashTable();
    testBst();
    testWorstCase();
    testDifferential();
    testRealData();
    cout << "\nPassed: " << passed << "  Failed: " << failed << "\n";
    return failed == 0 ? 0 : 1;
}
