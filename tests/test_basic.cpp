// test_basic.cpp
// Tests all four structures (three from scratch + the STL reference) with the same checks.
// How to run:
//   g++ -std=c++11 -Wall -Wextra -Isrc tests/test_basic.cpp -o test_basic.exe
//   .\test_basic.exe
#include <iostream>
#include <sstream>
#include <vector>
#include "../src/csv_loader.h"
#include "../src/dynamic_array.h"
#include "../src/doubly_linked_list.h"
#include "../src/hash_bst_playlist.h"
#include "../src/std_reference_playlist.h"
using namespace std;

int passed = 0, failed = 0;

void check(bool cond, const string& msg) {
    if (cond) { passed++; }
    else { failed++; cout << "  FAIL: " << msg << "\n"; }
}

Song makeSong(int id) {
    Song s;
    s.id = id;
    ostringstream name;
    name << "Song " << id;
    s.title = name.str();
    s.artist = "A";
    s.album = "B";
    s.genre = "Pop";
    s.duration = 100;
    return s;
}

void testPlaylist(Playlist& p) {
    cout << "Testing " << p.name() << " ...\n";

    // Empty playlist
    check(p.size() == 0, "size is 0 when empty");
    check(p.next() == nullptr, "next returns nullptr when empty");
    check(p.prev() == nullptr, "prev returns nullptr when empty");
    check(p.searchByTitle("x") == nullptr, "search returns nullptr when empty");
    check(!p.removeById(1), "remove returns false when empty");

    // Add
    for (int i = 1; i <= 5; i++) p.add(makeSong(i));
    check(p.size() == 5, "size is 5 after adding");

    // Next / Prev (circular)
    check(p.next()->id == 1, "first next = 1");
    check(p.next()->id == 2, "second next = 2");
    check(p.prev()->id == 1, "prev = 1");
    check(p.prev()->id == 5, "prev before the first song goes to the last (5)");
    check(p.next()->id == 1, "next after the last song goes to the first (1)");

    // Search
    check(p.searchByTitle("Song 3") != nullptr, "search finds an existing song");
    check(p.searchByTitle("Song 3")->id == 3, "search returns the correct id");
    check(p.searchByTitle("Song 99") == nullptr, "search returns nullptr when not found");

    // Remove (middle, first, last, missing)
    check(p.removeById(3), "remove a middle song");
    check(p.searchByTitle("Song 3") == nullptr, "a removed song must not be found");
    check(p.removeById(1), "remove the first song");
    check(p.removeById(5), "remove the last song");
    check(!p.removeById(42), "removing a missing id returns false");
    check(p.size() == 2, "2 songs are left");

    // Shuffle: same size, all songs still present
    p.shuffle(7);
    check(p.size() == 2, "size is the same after shuffle");
    check(p.searchByTitle("Song 2") != nullptr, "Song 2 exists after shuffle");
    check(p.searchByTitle("Song 4") != nullptr, "Song 4 exists after shuffle");

    // Remove everything, then use it again
    check(p.removeById(2) && p.removeById(4), "remove everything");
    check(p.size() == 0 && p.next() == nullptr, "next returns nullptr after becoming empty");
    p.add(makeSong(10));
    check(p.next()->id == 10, "adding works again after becoming empty");
}

// All of them must give the same answers on the big dataset too
void testLargeDataset() {
    cout << "Testing on the big dataset (if data/songs_100k.csv exists) ...\n";
    vector<Song> songs = loadSongs("data/songs_100k.csv");
    if (songs.empty()) {
        cout << "  (dataset not found, this test is skipped)\n";
        return;
    }
    check(songs.size() == 100000, "100000 songs loaded");

    DynamicArray arr;
    DoublyLinkedList list;
    HashBSTPlaylist hb;
    StdReferencePlaylist ref;
    for (const Song& s : songs) { arr.add(s); list.add(s); hb.add(s); ref.add(s); }
    check(arr.size() == list.size() && list.size() == hb.size() && hb.size() == ref.size(),
          "all four have the same size");

    // Without shuffling, all three must find the same song
    const Song* a = arr.searchByTitle(songs[77777].title);
    const Song* b = list.searchByTitle(songs[77777].title);
    const Song* c = hb.searchByTitle(songs[77777].title);
    const Song* d = ref.searchByTitle(songs[77777].title);
    check(a != nullptr && b != nullptr && c != nullptr && d != nullptr, "all four found the song");
    check(a->id == b->id && b->id == c->id && c->id == d->id, "all four found the same song");

    // Remove 1000 songs
    for (int i = 0; i < 1000; i++) {
        int id = songs[i * 50].id;
        bool r1 = arr.removeById(id);
        bool r2 = list.removeById(id);
        bool r3 = hb.removeById(id);
        bool r4 = ref.removeById(id);
        check(r1 && r2 && r3 && r4, "all four removed the song");
    }
    check(arr.size() == 99000 && list.size() == 99000 && hb.size() == 99000 && ref.size() == 99000,
          "size is 99000 after removing");
}

int main() {
    DynamicArray arr;
    DoublyLinkedList list;
    testPlaylist(arr);
    testPlaylist(list);
    HashBSTPlaylist hb;
    testPlaylist(hb);
    StdReferencePlaylist ref;
    testPlaylist(ref);
    testLargeDataset();

    cout << "\nPassed: " << passed << "  Failed: " << failed << "\n";
    return failed == 0 ? 0 : 1;
}
