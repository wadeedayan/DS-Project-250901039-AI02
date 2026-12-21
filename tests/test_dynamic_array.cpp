// test_dynamic_array.cpp
// Tests src/dynamic_array.h (Data structure 1).
// Run alone:  g++ -std=c++11 -Wall -Wextra -Isrc tests/test_dynamic_array.cpp -o test_dynamic_array.exe
//             .\test_dynamic_array.exe
#include "test_utils.h"
#include "../src/dynamic_array.h"
using namespace testutil;


int runDynamicArrayTests() {
    Suite suite("DynamicArray (src/dynamic_array.h)");

    suite.step("name and empty array");
    DynamicArray empty;
    check(empty.name() == "DynamicArray", "name() is DynamicArray");
    check(empty.size() == 0, "a new array has size 0");

    suite.step("growing beyond the first capacity (16 -> 32 -> ... -> 1024)");
    DynamicArray big;
    for (int i = 1; i <= 1000; i++) big.add(makeSong(i));
    check(big.size() == 1000, "1000 songs are stored");
    std::vector<int> order = playlistOrder(big);
    bool inOrder = true;
    for (int i = 0; i < 1000; i++) if (order[i] != i + 1) inOrder = false;
    check(inOrder, "the songs are still in the order they were added after growing");
    check(big.searchByTitle("Song 1000") != nullptr && big.searchByTitle("Song 1") != nullptr,
          "first and last songs can be found");

    suite.step("remove keeps the order of the other songs");
    DynamicArray a;
    for (int i = 1; i <= 10; i++) a.add(makeSong(i));
    check(a.removeById(5), "remove song 5");
    order = playlistOrder(a);
    int expected[9] = {1, 2, 3, 4, 6, 7, 8, 9, 10};
    bool same = order.size() == 9;
    for (size_t i = 0; i < order.size() && i < 9; i++) if (order[i] != expected[i]) same = false;
    check(same, "the order is 1 2 3 4 6 7 8 9 10 after removing 5");

    suite.step("remove the first and the last song");
    check(a.removeById(1) && a.removeById(10), "remove the first and the last song");
    check(a.size() == 7, "7 songs are left");
    check(a.searchByTitle("Song 1") == nullptr && a.searchByTitle("Song 10") == nullptr, "they cannot be found anymore");

    suite.step("duplicate IDs are allowed in the array and only the first one is removed");
    DynamicArray d;
    d.add(makeSong(7, "First seven"));
    d.add(makeSong(7, "Second seven"));
    check(d.size() == 2, "two songs with the same id are stored");
    check(d.removeById(7) && d.size() == 1, "remove deletes only one of them");
    check(d.searchByTitle("Second seven") != nullptr && d.searchByTitle("First seven") == nullptr,
          "the first one was removed, the second one is still there");

    suite.step("single song: next and previous wrap around");
    DynamicArray one;
    one.add(makeSong(1));
    check(one.next()->id == 1 && one.next()->id == 1 && one.prev()->id == 1, "with 1 song every step gives that song");

    suite.step("shuffle is repeatable and keeps all songs");
    DynamicArray s1, s2, s3;
    for (int i = 1; i <= 100; i++) { s1.add(makeSong(i)); s2.add(makeSong(i)); s3.add(makeSong(i)); }
    s1.shuffle(123);
    s2.shuffle(123);
    s3.shuffle(124);
    std::vector<int> o1 = playlistOrder(s1), o2 = playlistOrder(s2), o3 = playlistOrder(s3);
    check(o1 == o2, "the same seed gives the same order");
    check(o1 != o3, "a different seed gives a different order");
    bool changed = false;
    for (int i = 0; i < 100; i++) if (o1[i] != i + 1) changed = true;
    check(changed, "the order is really different from the original order");
    bool allThere = true;
    for (int i = 1; i <= 100; i++) if (s1.searchByTitle("Song " + toText(i)) == nullptr) allThere = false;
    check(allThere && s1.size() == 100, "all 100 songs are still there after the shuffle");

    suite.step("shuffle starts playing again from the first song");
    DynamicArray c;
    for (int i = 1; i <= 20; i++) c.add(makeSong(i));
    c.next(); c.next(); c.next();
    c.shuffle(5);
    DynamicArray c2;
    for (int i = 1; i <= 20; i++) c2.add(makeSong(i));
    c2.shuffle(5);
    check(c.next()->id == c2.next()->id, "after a shuffle next() gives the first song of the new order");

    suite.step("shuffle on tiny arrays");
    DynamicArray t0, t1;
    t0.shuffle(1);
    check(t0.size() == 0 && t0.next() == nullptr, "shuffle of an empty array does nothing");
    t1.add(makeSong(9));
    t1.shuffle(1);
    check(t1.size() == 1 && t1.next()->id == 9, "shuffle of 1 song keeps that song");

    suite.step("add 20000 songs and remove them one by one from the end");
    DynamicArray many;
    for (int i = 1; i <= 20000; i++) many.add(makeSong(i));
    bool allRemoved = true;
    for (int i = 20000; i >= 1; i--) if (!many.removeById(i)) allRemoved = false;
    check(allRemoved && many.size() == 0, "all 20000 songs were removed, size is 0");
    many.add(makeSong(1));
    check(many.size() == 1 && many.next()->id == 1, "the array can be used again");

    suite.step("search with a missing title");
    check(big.searchByTitle("No such song") == nullptr, "a missing title is not found");
    check(big.searchByTitle("") == nullptr, "an empty title is not found");

    return suite.finish();
}

#ifndef TEST_ALL
int main() { return runDynamicArrayTests() == 0 ? 0 : 1; }
#endif
