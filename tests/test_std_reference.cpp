// test_std_reference.cpp
// Tests the special features of src/std_reference_playlist.h (the 4th, STL based reference structure).
// Run alone:  g++ -std=c++11 -Wall -Wextra -Isrc tests/test_std_reference.cpp -o test_std_reference.exe
//             .\test_std_reference.exe
#include "test_utils.h"
#include "../src/std_reference_playlist.h"
using namespace testutil;

int runStdReferenceTests() {
    Suite suite("StdReferencePlaylist (src/std_reference_playlist.h)");

    suite.step("name");
    StdReferencePlaylist n;
    check(n.name() == "StdReference", "name() is StdReference");

    suite.step("a duplicate ID is ignored");
    StdReferencePlaylist d;
    d.add(makeSong(1, "First"));
    d.add(makeSong(1, "Second"));
    check(d.size() == 1 && d.searchByTitle("First") != nullptr && d.searchByTitle("Second") == nullptr,
          "the second song with the same id is not added");

    suite.step("songs with the same title: the one with the smallest id is returned");
    StdReferencePlaylist t;
    t.add(makeSong(30, "Same"));
    t.add(makeSong(10, "Same"));
    t.add(makeSong(20, "Same"));
    check(t.searchByTitle("Same") != nullptr && t.searchByTitle("Same")->id == 10, "the smallest id is returned");
    t.removeById(10);
    check(t.searchByTitle("Same") != nullptr && t.searchByTitle("Same")->id == 20, "after removing it the next smallest is returned");
    t.removeById(20);
    t.removeById(30);
    check(t.searchByTitle("Same") == nullptr && t.size() == 0, "after removing all of them the title is gone");

    suite.step("shuffle keeps the maps valid (the list nodes are moved, not copied)");
    StdReferencePlaylist s;
    for (int i = 1; i <= 1000; i++) s.add(makeSong(i));
    s.shuffle(7);
    bool found = true;
    for (int i = 1; i <= 1000; i++) {
        const Song* x = s.searchByTitle("Song " + toText(i));
        if (x == nullptr || x->id != i) found = false;
    }
    check(found, "after the shuffle every song is found by title");
    check(traversalConsistent(s), "after the shuffle next() and prev() agree");
    bool removed = true;
    for (int i = 1; i <= 1000; i += 2) if (!s.removeById(i)) removed = false;
    check(removed && s.size() == 500, "after the shuffle every odd id can be removed");
    check(s.searchByTitle("Song 1") == nullptr && s.searchByTitle("Song 2") != nullptr, "the right songs are left");

    suite.step("shuffle twice in a row");
    StdReferencePlaylist twice;
    for (int i = 1; i <= 50; i++) twice.add(makeSong(i));
    twice.shuffle(1);
    twice.shuffle(2);
    check(twice.size() == 50 && traversalConsistent(twice), "two shuffles in a row keep the list valid");

    return suite.finish();
}

#ifndef TEST_ALL
int main() { return runStdReferenceTests() == 0 ? 0 : 1; }
#endif
