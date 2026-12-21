// test_doubly_linked_list.cpp
// Tests src/doubly_linked_list.h (Data structure 2), especially that the pointers stay correct.
// Run alone:  g++ -std=c++11 -Wall -Wextra -Isrc tests/test_doubly_linked_list.cpp -o test_doubly_linked_list.exe
//             .\test_doubly_linked_list.exe
#include "test_utils.h"
#include "../src/doubly_linked_list.h"
using namespace testutil;


int runDoublyLinkedListTests() {
    Suite suite("DoublyLinkedList (src/doubly_linked_list.h)");

    suite.step("name and empty list");
    DoublyLinkedList empty;
    check(empty.name() == "DoublyLinkedList", "name() is DoublyLinkedList");
    check(empty.size() == 0 && empty.next() == nullptr && empty.prev() == nullptr, "an empty list gives no songs");

    suite.step("add keeps the order and both directions work");
    DoublyLinkedList a;
    for (int i = 1; i <= 10; i++) a.add(makeSong(i));
    check(a.size() == 10, "10 songs");
    check(traversalConsistent(a), "next() and prev() walk the same songs (all pointers are correct)");

    suite.step("remove the head (first node)");
    DoublyLinkedList h;
    for (int i = 1; i <= 5; i++) h.add(makeSong(i));
    check(h.removeById(1), "remove the first song");
    check(playlistOrder(h) == std::vector<int>{2, 3, 4, 5}, "the order is 2 3 4 5");
    DoublyLinkedList h2;
    for (int i = 2; i <= 5; i++) h2.add(makeSong(i));
    check(traversalConsistent(h2), "a list built without the first song is consistent");

    suite.step("remove the tail (last node)");
    DoublyLinkedList t;
    for (int i = 1; i <= 5; i++) t.add(makeSong(i));
    check(t.removeById(5), "remove the last song");
    t.add(makeSong(6));
    check(traversalConsistent(t), "after removing the tail and adding a new song the pointers are correct");

    suite.step("remove a middle node");
    DoublyLinkedList m;
    for (int i = 1; i <= 5; i++) m.add(makeSong(i));
    check(m.removeById(3), "remove song 3");
    check(traversalConsistent(m), "the pointers are correct after removing a middle node");
    DoublyLinkedList m2;
    for (int i = 1; i <= 5; i++) m2.add(makeSong(i));
    m2.removeById(3);
    check(playlistOrder(m2) == std::vector<int>{1, 2, 4, 5}, "the order is 1 2 4 5");

    suite.step("remove the only song, then use the list again");
    DoublyLinkedList o;
    o.add(makeSong(1));
    check(o.removeById(1) && o.size() == 0, "remove the only song");
    check(o.next() == nullptr && o.prev() == nullptr, "an emptied list gives no songs");
    o.add(makeSong(2));
    check(o.size() == 1 && o.next()->id == 2 && o.prev()->id == 2, "the list works again after being emptied");

    suite.step("remove everything one by one, from the front");
    DoublyLinkedList all;
    for (int i = 1; i <= 2000; i++) all.add(makeSong(i));
    bool removedAll = true;
    for (int i = 1; i <= 2000; i++) if (!all.removeById(i)) removedAll = false;
    check(removedAll && all.size() == 0, "all 2000 songs removed");

    suite.step("remove with a missing id");
    DoublyLinkedList miss;
    miss.add(makeSong(1));
    check(!miss.removeById(99) && miss.size() == 1, "removing a missing id returns false and changes nothing");

    suite.step("shuffle keeps all pointers correct");
    DoublyLinkedList s;
    for (int i = 1; i <= 500; i++) s.add(makeSong(i));
    s.shuffle(77);
    check(s.size() == 500, "size is the same after the shuffle");
    check(traversalConsistent(s), "after the shuffle next() and prev() agree with each other");
    bool allThere = true;
    for (int i = 1; i <= 500; i++) if (s.searchByTitle("Song " + toText(i)) == nullptr) allThere = false;
    check(allThere, "all 500 songs are still in the list");

    suite.step("shuffle is repeatable");
    DoublyLinkedList r1, r2, r3;
    for (int i = 1; i <= 100; i++) { r1.add(makeSong(i)); r2.add(makeSong(i)); r3.add(makeSong(i)); }
    r1.shuffle(9); r2.shuffle(9); r3.shuffle(10);
    check(playlistOrder(r1) == playlistOrder(r2), "the same seed gives the same order");
    check(playlistOrder(r1) != playlistOrder(r3), "a different seed gives a different order");

    suite.step("shuffle on tiny lists");
    DoublyLinkedList t0, t1;
    t0.shuffle(1);
    check(t0.size() == 0, "shuffle of an empty list does nothing");
    t1.add(makeSong(4));
    t1.shuffle(1);
    check(t1.size() == 1 && t1.next()->id == 4, "shuffle of 1 song keeps it");

    suite.step("search");
    check(a.searchByTitle("Song 7") != nullptr && a.searchByTitle("Song 7")->id == 7, "an existing title is found");
    check(a.searchByTitle("Song 70") == nullptr && a.searchByTitle("") == nullptr, "a missing title is not found");

    return suite.finish();
}

#ifndef TEST_ALL
int main() { return runDoublyLinkedListTests() == 0 ? 0 : 1; }
#endif
