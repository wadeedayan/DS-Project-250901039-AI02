// test_integration.cpp
// The "whole program" test: all four structures work together on the real 100k dataset and on
// thousands of random operations, and must ALWAYS agree with each other.
// Run alone:  g++ -O2 -std=c++11 -Wall -Wextra -Isrc tests/test_integration.cpp -o test_integration.exe
//             .\test_integration.exe
#include <random>
#include "test_utils.h"
#include "../src/csv_loader.h"
#include "../src/doubly_linked_list.h"
#include "../src/dynamic_array.h"
#include "../src/hash_bst_playlist.h"
#include "../src/std_reference_playlist.h"
using namespace testutil;

namespace {

// true if all four give the same song (or all four give nullptr)
bool sameSong(const Song* a, const Song* b, const Song* c, const Song* d) {
    if (a == nullptr || b == nullptr || c == nullptr || d == nullptr) {
        return a == nullptr && b == nullptr && c == nullptr && d == nullptr;
    }
    return a->id == b->id && b->id == c->id && c->id == d->id;
}

}  // namespace

int runIntegrationTests() {
    Suite suite("Integration: all four structures together");

    suite.step("random operations: add, remove, next, prev, search, shuffle (30000 steps)");
    {
        DynamicArray arr;
        DoublyLinkedList list;
        HashBSTPlaylist hb;
        StdReferencePlaylist ref;
        std::mt19937 rng(2026);
        std::vector<int> live;
        int nextId = 1;
        bool allSame = true;
        int firstDifference = -1;

        for (int step = 0; step < 30000 && allSame; step++) {
            int op = (int)(rng() % 100);
            if (op < 35) {                                      // add
                Song s = makeSong(nextId, numberedTitle("Song", nextId));
                arr.add(s); list.add(s); hb.add(s); ref.add(s);
                live.push_back(nextId++);
            } else if (op < 55) {                               // remove (sometimes a missing id)
                int id;
                if (!live.empty() && rng() % 10 != 0) {
                    size_t pos = rng() % live.size();
                    id = live[pos];
                    live[pos] = live.back();
                    live.pop_back();
                } else {
                    id = 900000 + (int)(rng() % 100);
                }
                bool a = arr.removeById(id), b = list.removeById(id), c = hb.removeById(id), d = ref.removeById(id);
                if (!(a == b && b == c && c == d)) allSame = false;
            } else if (op < 70) {                               // next
                if (!sameSong(arr.next(), list.next(), hb.next(), ref.next())) allSame = false;
            } else if (op < 85) {                               // prev
                if (!sameSong(arr.prev(), list.prev(), hb.prev(), ref.prev())) allSame = false;
            } else if (op < 93) {                               // search
                int id = (int)(rng() % (nextId + 5));
                std::string t = numberedTitle("Song", id);
                if (!sameSong(arr.searchByTitle(t), list.searchByTitle(t), hb.searchByTitle(t), ref.searchByTitle(t)))
                    allSame = false;
                bool viaHash = hb.searchById(id) != nullptr;
                if (viaHash != (hb.searchByTitle(t) != nullptr)) allSame = false;
            } else if (op < 95) {                               // shuffle (same seed everywhere)
                unsigned seed = (unsigned)rng();
                arr.shuffle(seed); list.shuffle(seed); hb.shuffle(seed); ref.shuffle(seed);
            }
            if (!(arr.size() == list.size() && list.size() == hb.size() && hb.size() == ref.size() &&
                  ref.size() == (int)live.size())) allSame = false;
            if (!allSame) firstDifference = step;
        }
        if (firstDifference >= 0) std::cout << "    first difference at step " << firstDifference << "\n";
        check(allSame, "30000 random operations: all four structures always gave the same answers");
        std::cout << "    final size: " << hb.size() << ", BST height: " << hb.treeHeight() << "\n";
    }

    suite.step("shuffle gives the SAME order in all four structures");
    {
        DynamicArray arr; DoublyLinkedList list; HashBSTPlaylist hb; StdReferencePlaylist ref;
        for (int i = 1; i <= 5000; i++) { Song s = makeSong(i); arr.add(s); list.add(s); hb.add(s); ref.add(s); }
        arr.shuffle(2026); list.shuffle(2026); hb.shuffle(2026); ref.shuffle(2026);
        std::vector<int> oa = playlistOrder(arr), ol = playlistOrder(list), oh = playlistOrder(hb), orf = playlistOrder(ref);
        check(oa == ol && ol == oh && oh == orf, "after a shuffle with the same seed all four play the songs in the same order");
    }

    suite.step("the real 100k dataset");
    std::vector<Song> songs = loadSongs("data/songs_100k.csv");
    if (songs.empty()) {
        std::cout << "  (dataset not found: run generate_songs.exe first. This part is skipped)\n";
    } else {
        DynamicArray arr; DoublyLinkedList list; HashBSTPlaylist hb; StdReferencePlaylist ref;
        for (size_t i = 0; i < songs.size(); i++) { arr.add(songs[i]); list.add(songs[i]); hb.add(songs[i]); ref.add(songs[i]); }
        check(arr.size() == 100000 && list.size() == 100000 && hb.size() == 100000 && ref.size() == 100000,
              "all four hold 100000 songs");

        bool searchSame = true;
        for (int k = 0; k < 200; k++) {
            const std::string& t = songs[(size_t)k * 499].title;
            if (!sameSong(arr.searchByTitle(t), list.searchByTitle(t), hb.searchByTitle(t), ref.searchByTitle(t))) searchSame = false;
        }
        check(searchSame, "200 title searches give the same song in all four");

        bool removeSame = true;
        for (int k = 0; k < 500; k++) {
            int id = songs[(size_t)k * 199].id;
            bool a = arr.removeById(id), b = list.removeById(id), c = hb.removeById(id), d = ref.removeById(id);
            if (!(a && b && c && d)) removeSame = false;
        }
        check(removeSame, "500 removes work in all four");
        check(arr.size() == 99500 && list.size() == 99500 && hb.size() == 99500 && ref.size() == 99500, "size is 99500 everywhere");

        bool walkSame = true;
        for (int k = 0; k < 3000; k++) {
            if (!sameSong(arr.next(), list.next(), hb.next(), ref.next())) walkSame = false;
        }
        for (int k = 0; k < 3000; k++) {
            if (!sameSong(arr.prev(), list.prev(), hb.prev(), ref.prev())) walkSame = false;
        }
        check(walkSame, "3000 next() and 3000 prev() calls give the same songs in all four");

        arr.shuffle(5); list.shuffle(5); hb.shuffle(5); ref.shuffle(5);
        bool shuffleSame = true;
        for (int k = 0; k < 1000; k++) {
            if (!sameSong(arr.next(), list.next(), hb.next(), ref.next())) shuffleSame = false;
        }
        check(shuffleSame, "after shuffling 99500 songs the first 1000 songs are the same in all four");
    }

    suite.step("BST worst case inside the playlist: titles in sorted order");
    {
        HashBSTPlaylist hb;
        DynamicArray arr;
        for (int i = 1; i <= 3000; i++) { Song s = makeSong(i, numberedTitle("S", i)); hb.add(s); arr.add(s); }
        check(hb.treeHeight() == 3000, "the BST height is 3000 (a straight line)");
        check(hb.searchByTitle(numberedTitle("S", 2999)) != nullptr, "search still works");
        bool removed = true;
        for (int i = 1; i <= 3000; i += 2) if (!hb.removeById(i) || !arr.removeById(i)) removed = false;
        check(removed && hb.size() == arr.size(), "removing every second song works and gives the same size as the array");
    }

    return suite.finish();
}

#ifndef TEST_ALL
int main() { return runIntegrationTests() == 0 ? 0 : 1; }
#endif
