// test_grow_array.cpp
// Tests src/grow_array.h (our own growable array / stack).
// Run alone:  g++ -std=c++11 -Wall -Wextra -Isrc tests/test_grow_array.cpp -o test_grow_array.exe
//             .\test_grow_array.exe
#include "test_utils.h"
#include "../src/grow_array.h"
using namespace testutil;

int runGrowArrayTests() {
    Suite suite("GrowArray (src/grow_array.h)");

    suite.step("starts empty");
    GrowArray<int> g;
    check(g.empty() && g.size() == 0, "a new array is empty");

    suite.step("push_back and reading");
    g.push_back(10);
    g.push_back(20);
    g.push_back(30);
    check(g.size() == 3 && !g.empty(), "size is 3 after 3 pushes");
    check(g[0] == 10 && g[1] == 20 && g[2] == 30, "values are in the order they were pushed");
    check(g.back() == 30, "back() is the last value");

    suite.step("pop_back (stack behaviour)");
    g.pop_back();
    check(g.size() == 2 && g.back() == 20, "pop_back removes the last value");
    g.pop_back();
    g.pop_back();
    check(g.empty(), "empty after removing everything");

    suite.step("writing through operator[]");
    g.push_back(1);
    g[0] = 99;
    check(g[0] == 99, "operator[] can change a value");

    suite.step("growing many times");
    g.clear();
    for (int i = 0; i < 100000; i++) g.push_back(i);
    check(g.size() == 100000, "100000 values are stored");
    bool allCorrect = true;
    for (int i = 0; i < 100000; i++) if (g[i] != i) allCorrect = false;
    check(allCorrect, "no value was lost or changed while growing");
    check(g.back() == 99999, "back() is correct after growing");

    suite.step("clear and reuse");
    g.clear();
    check(g.empty() && g.size() == 0, "clear() empties the array");
    g.push_back(5);
    check(g.size() == 1 && g[0] == 5, "it can be used again after clear()");

    suite.step("used as a stack of pointers");
    GrowArray<const int*> pointers;
    int a = 1, b = 2, c = 3;
    pointers.push_back(&a);
    pointers.push_back(&b);
    pointers.push_back(&c);
    check(*pointers.back() == 3, "the last pointer points to 3");
    pointers.pop_back();
    check(*pointers.back() == 2, "after pop_back the top pointer points to 2");

    suite.step("const access");
    const GrowArray<int>& constRef = g;
    check(constRef[0] == 5 && constRef.size() == 1, "a const array can be read");

    return suite.finish();
}

#ifndef TEST_ALL
int main() { return runGrowArrayTests() == 0 ? 0 : 1; }
#endif
