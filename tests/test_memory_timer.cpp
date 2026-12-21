// test_memory_timer.cpp
// Tests src/memory_tracker.h and src/timer.h. It also does a MEMORY LEAK CHECK:
// every structure is created, used heavily and deleted, and the memory must return
// to exactly the same number as before.
// Run alone:  g++ -std=c++11 -Wall -Wextra -Isrc tests/test_memory_timer.cpp -o test_memory_timer.exe
//             .\test_memory_timer.exe
#include "../src/memory_tracker.h"   // must come first: it replaces new/delete for the whole program
#include "../src/timer.h"
#include "test_utils.h"
#include "../src/doubly_linked_list.h"
#include "../src/dynamic_array.h"
#include "../src/hash_bst_playlist.h"
#include "../src/std_reference_playlist.h"
using namespace testutil;

namespace {

// The compiler may delete a "new ... delete" pair when the memory is never used. Writing the
// memory through a volatile variable makes sure that the allocation really happens.
volatile int useIt = 0;

// IMPORTANT: a long message text is a std::string that allocates memory itself. So every measurement
// is first stored in a variable, and only then given to check(). Never write
// check(memtrack::current() == x, "long message"): the message could be built before the measurement.
void checkMemoryIs(std::size_t measured, std::size_t expected, const std::string& message) {
    check(measured == expected, message);
}

// Create a structure, use it in every way, delete it. Returns nothing: the caller measures memory.
template <typename P>
void useAndDelete() {
    P* p = new P();
    for (int i = 1; i <= 2000; i++) p->add(makeSong(i, "A long title that does not fit in the small string buffer " + toText(i)));
    for (int i = 0; i < 100; i++) { p->next(); p->prev(); }
    p->searchByTitle("A long title that does not fit in the small string buffer 77");
    p->shuffle(3);
    for (int i = 1; i <= 2000; i += 2) p->removeById(i);
    p->shuffle(4);
    for (int i = 2001; i <= 2200; i++) p->add(makeSong(i));
    delete p;
}

}  // namespace

int runMemoryTimerTests() {
    Suite suite("Memory tracker and timer (src/memory_tracker.h, src/timer.h)");

#ifdef NO_MEMTRACK
    suite.step("memory tracker tests are skipped (compiled with -DNO_MEMTRACK)");
#else
    suite.step("counting new and delete exactly");
    std::size_t c0 = memtrack::current();
    int* numbers = new int[1000];
    numbers[0] = 1;
    numbers[999] = 2;
    useIt = numbers[0] + numbers[999];
    std::size_t c1 = memtrack::current();
    delete[] numbers;
    std::size_t c1after = memtrack::current();
    check(c1 - c0 == 1000 * sizeof(int), "new int[1000] adds exactly 4000 bytes");
    checkMemoryIs(c1after, c0, "delete[] gives the bytes back");

    std::size_t c2 = memtrack::current();
    Song* one = new Song();
    one->id = 5;
    useIt = one->id;
    std::size_t c3 = memtrack::current();
    delete one;
    std::size_t c3after = memtrack::current();
    check(c3 - c2 == sizeof(Song), "new Song adds sizeof(Song) bytes");
    checkMemoryIs(c3after, c2, "delete gives the bytes back");

    suite.step("deleting a null pointer is safe");
    int* nothing = nullptr;
    delete nothing;
    delete[] nothing;
    check(true, "delete of nullptr does nothing");

    suite.step("the peak value");
    std::size_t base = memtrack::current();
    memtrack::resetPeak();
    std::size_t peakAfterReset = memtrack::peak();
    char* block = new char[1 << 20];
    block[0] = 1;
    block[(1 << 20) - 1] = 2;
    useIt = block[0] + block[(1 << 20) - 1];
    std::size_t withBlock = memtrack::current();
    delete[] block;
    std::size_t afterBlock = memtrack::current();
    std::size_t peakAfterBlock = memtrack::peak();
    checkMemoryIs(peakAfterReset, base, "after resetPeak the peak equals the current memory");
    check(withBlock - base == (std::size_t)(1 << 20), "a 1 MB block is counted");
    checkMemoryIs(afterBlock, base, "the current memory is back to the start");
    check(peakAfterBlock - base >= (std::size_t)(1 << 20), "the peak remembers the 1 MB block");

    suite.step("memory grows when songs are added");
    std::size_t beforeAdd = memtrack::current();
    DynamicArray* arr = new DynamicArray();
    for (int i = 1; i <= 1000; i++) arr->add(makeSong(i));
    std::size_t afterAdd = memtrack::current();
    delete arr;
    std::size_t afterDelete = memtrack::current();
    check(afterAdd - beforeAdd >= 1000 * sizeof(Song), "1000 songs need at least 1000 * sizeof(Song) bytes");
    checkMemoryIs(afterDelete, beforeAdd, "deleting the array frees everything");

    suite.step("MEMORY LEAK CHECK: nothing is left behind after using and deleting a structure");
    // One warm-up round first, so that one-time allocations of the library are not counted
    useAndDelete<DynamicArray>();
    useAndDelete<DoublyLinkedList>();
    useAndDelete<HashBSTPlaylist>();
    useAndDelete<StdReferencePlaylist>();

    std::size_t start = memtrack::current();
    useAndDelete<DynamicArray>();
    std::size_t endArray = memtrack::current();
    useAndDelete<DoublyLinkedList>();
    std::size_t endList = memtrack::current();
    useAndDelete<HashBSTPlaylist>();
    std::size_t endHashBst = memtrack::current();
    useAndDelete<StdReferencePlaylist>();
    std::size_t endStd = memtrack::current();
    checkMemoryIs(endArray, start, "DynamicArray: no memory leak");
    checkMemoryIs(endList, endArray, "DoublyLinkedList: no memory leak");
    checkMemoryIs(endHashBst, endList, "HashBSTPlaylist: no memory leak");
    checkMemoryIs(endStd, endHashBst, "StdReferencePlaylist: no memory leak");
    checkMemoryIs(endStd, start, "all four together: the memory is exactly the same as at the start");

    {   // the BST alone in the worst case (a straight line of 5000 nodes)
        std::vector<Song> songs;
        for (int i = 1; i <= 5000; i++) songs.push_back(makeSong(i, numberedTitle("T", i)));
        std::size_t before = memtrack::current();
        {
            TitleBST line;
            for (int i = 0; i < 5000; i++) line.insert(&songs[i]);
        }
        std::size_t afterTree = memtrack::current();
        {
            HashTable<int> table;
            for (int i = 0; i < 50000; i++) table.insert(i, i);
            for (int i = 0; i < 50000; i += 2) table.remove(i);
        }
        std::size_t afterTable = memtrack::current();
        {   // a tree where many nodes (also nodes with two children) are removed
            TitleBST tree;
            std::vector<Song> pool;
            for (int i = 1; i <= 3000; i++) pool.push_back(makeSong(i, "T" + toText((i * 7919) % 3001)));
            std::size_t beforeBuild = memtrack::current();
            for (int i = 0; i < 3000; i++) tree.insert(&pool[i]);
            for (int i = 0; i < 3000; i += 2) tree.remove(&pool[i]);
            for (int i = 1; i < 3000; i += 2) tree.remove(&pool[i]);
            std::size_t afterRemoveAll = memtrack::current();
            checkMemoryIs(afterRemoveAll, beforeBuild, "TitleBST: after removing every node, all node memory is returned");
        }
        std::size_t afterTree2 = memtrack::current();
        checkMemoryIs(afterTree, before, "TitleBST: a straight line of 5000 nodes is fully freed");
        checkMemoryIs(afterTree2, before, "TitleBST: the memory is clean after the remove test");
        checkMemoryIs(afterTable, before, "HashTable: everything is freed (also after rehashing and removing)");
    }
#endif

    suite.step("timer");
    Timer timer;
    timer.begin();
    volatile unsigned long spin = 0;
    while (timer.ms() < 20.0) spin = spin + 1;      // wait about 20 milliseconds
    double first = timer.ms();
    double second = timer.ms();
    check(first >= 20.0, "after waiting 20 ms the timer shows at least 20 ms");
    check(first < 2000.0, "the timer value is sensible (less than 2 seconds)");
    check(second >= first, "the timer never goes backwards");
    timer.begin();
    check(timer.ms() < 20.0, "begin() restarts the timer");

    return suite.finish();
}

#ifndef TEST_ALL
int main() { return runMemoryTimerTests() == 0 ? 0 : 1; }
#endif
