// test_basic.cpp
// Dynamic Array aur Doubly Linked List dono ko ek jaise tests se check karta hai.
// Chalane ka tareeqa:
//   g++ -std=c++11 -Wall -Wextra -Isrc tests/test_basic.cpp -o test_basic
//   ./test_basic
#include <iostream>
#include <sstream>
#include <vector>
#include "../src/csv_loader.h"
#include "../src/dynamic_array.h"
#include "../src/doubly_linked_list.h"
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

    // Khali playlist
    check(p.size() == 0, "size 0 khali par");
    check(p.next() == nullptr, "next khali par nullptr");
    check(p.prev() == nullptr, "prev khali par nullptr");
    check(p.searchByTitle("x") == nullptr, "search khali par nullptr");
    check(!p.removeById(1), "remove khali par false");

    // Add
    for (int i = 1; i <= 5; i++) p.add(makeSong(i));
    check(p.size() == 5, "size 5 add ke baad");

    // Next / Prev (circular)
    check(p.next()->id == 1, "pehla next = 1");
    check(p.next()->id == 2, "dusra next = 2");
    check(p.prev()->id == 1, "prev = 1");
    check(p.prev()->id == 5, "prev shuru se pehle -> aakhri (5)");
    check(p.next()->id == 1, "next aakhir ke baad -> pehla (1)");

    // Search
    check(p.searchByTitle("Song 3") != nullptr, "search mila");
    check(p.searchByTitle("Song 3")->id == 3, "search sahi id");
    check(p.searchByTitle("Song 99") == nullptr, "search na mile to nullptr");

    // Remove (beech, pehla, aakhri, na-maujood)
    check(p.removeById(3), "beech wala remove");
    check(p.searchByTitle("Song 3") == nullptr, "removed gaana nahi milna chahiye");
    check(p.removeById(1), "pehla remove");
    check(p.removeById(5), "aakhri remove");
    check(!p.removeById(42), "na-maujood remove false");
    check(p.size() == 2, "size 2 bachi");

    // Shuffle: size wohi, saare gaane maujood
    p.shuffle(7);
    check(p.size() == 2, "shuffle ke baad size same");
    check(p.searchByTitle("Song 2") != nullptr, "shuffle ke baad Song 2 maujood");
    check(p.searchByTitle("Song 4") != nullptr, "shuffle ke baad Song 4 maujood");

    // Sab remove karo phir dobara use karo
    check(p.removeById(2) && p.removeById(4), "sab remove");
    check(p.size() == 0 && p.next() == nullptr, "khali hone ke baad next nullptr");
    p.add(makeSong(10));
    check(p.next()->id == 10, "khali ke baad dobara add chalta hai");
}

// Bade dataset par bhi dono ek jaisa jawab dein
void testLargeDataset() {
    cout << "Testing bade dataset par (agar data/songs_100k.csv maujood ho) ...\n";
    vector<Song> songs = loadSongs("data/songs_100k.csv");
    if (songs.empty()) {
        cout << "  (dataset nahi mila, yeh test skip hua)\n";
        return;
    }
    check(songs.size() == 100000, "100000 songs load hue");

    DynamicArray arr;
    DoublyLinkedList list;
    for (const Song& s : songs) { arr.add(s); list.add(s); }
    check(arr.size() == list.size(), "dono ki size barabar");

    // Shuffle ke bagair dono ka search jawab same hona chahiye
    const Song* a = arr.searchByTitle(songs[77777].title);
    const Song* b = list.searchByTitle(songs[77777].title);
    check(a != nullptr && b != nullptr && a->id == b->id, "dono ko same gaana mila");

    // 1000 gaane remove karo
    for (int i = 0; i < 1000; i++) {
        check(arr.removeById(songs[i * 50].id) == list.removeById(songs[i * 50].id),
              "dono ka remove result same");
    }
    check(arr.size() == 99000 && list.size() == 99000, "remove ke baad size 99000");
}

int main() {
    DynamicArray arr;
    DoublyLinkedList list;
    testPlaylist(arr);
    testPlaylist(list);
    testLargeDataset();

    cout << "\nPassed: " << passed << "  Failed: " << failed << "\n";
    return failed == 0 ? 0 : 1;
}
