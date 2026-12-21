// test_random_util.cpp
// Tests src/random_util.h and checks that the shuffle is FAIR.
// Run alone:  g++ -std=c++11 -Wall -Wextra -Isrc tests/test_random_util.cpp -o test_random_util.exe
//             .\test_random_util.exe
#include <map>
#include <random>
#include "test_utils.h"
#include "../src/dynamic_array.h"
#include "../src/random_util.h"
using namespace testutil;

int runRandomUtilTests() {
    Suite suite("Random helper and fair shuffle (src/random_util.h)");

    suite.step("randomBelow stays inside the range");
    std::mt19937 rng(1);
    bool inRange = true;
    for (int i = 0; i < 20000; i++) {
        int v = randomBelow(rng, 7);
        if (v < 0 || v >= 7) inRange = false;
    }
    check(inRange, "randomBelow(7) always gives 0..6");
    check(randomBelow(rng, 1) == 0, "randomBelow(1) is always 0");

    suite.step("every number gets about the same chance");
    int counts[10] = {0};
    for (int i = 0; i < 100000; i++) counts[randomBelow(rng, 10)]++;
    bool balanced = true;
    for (int k = 0; k < 10; k++) if (counts[k] < 9000 || counts[k] > 11000) balanced = false;
    check(balanced, "each of the 10 numbers appears about 10000 times out of 100000");

    suite.step("same seed gives the same numbers");
    std::mt19937 a(42), b(42);
    bool same = true;
    for (int i = 0; i < 100; i++) if (randomBelow(a, 1000) != randomBelow(b, 1000)) same = false;
    check(same, "two generators with the same seed give the same numbers");

    suite.step("shuffle fairness: 3 songs have 6 possible orders");
    // We shuffle 6000 times with different seeds. Every order should appear about 1000 times.
    std::map<int, int> orderCounts;
    for (unsigned seed = 0; seed < 6000; seed++) {
        DynamicArray arr;
        for (int id = 1; id <= 3; id++) arr.add(makeSong(id));
        arr.shuffle(seed);
        int first = arr.next()->id;
        int second = arr.next()->id;
        int third = arr.next()->id;
        orderCounts[first * 100 + second * 10 + third]++;
    }
    check(orderCounts.size() == 6, "all 6 different orders appear");
    bool fair = true;
    for (std::map<int, int>::iterator it = orderCounts.begin(); it != orderCounts.end(); ++it) {
        if (it->second < 800 || it->second > 1200) fair = false;
    }
    check(fair, "every order appears about 1000 times out of 6000 (the shuffle is fair)");

    suite.step("shuffle fairness: where does song 1 end up in a list of 5?");
    int positionCounts[5] = {0};
    for (unsigned seed = 0; seed < 10000; seed++) {
        DynamicArray arr;
        for (int id = 1; id <= 5; id++) arr.add(makeSong(id));
        arr.shuffle(seed);
        for (int pos = 0; pos < 5; pos++) {
            if (arr.next()->id == 1) positionCounts[pos]++;
        }
    }
    bool positionsFair = true;
    for (int pos = 0; pos < 5; pos++) if (positionCounts[pos] < 1700 || positionCounts[pos] > 2300) positionsFair = false;
    check(positionsFair, "song 1 lands in each of the 5 positions about 2000 times out of 10000");

    return suite.finish();
}

#ifndef TEST_ALL
int main() { return runRandomUtilTests() == 0 ? 0 : 1; }
#endif
