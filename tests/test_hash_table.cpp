// test_hash_table.cpp
// Tests src/hash_table.h (separate chaining hash table).
// Run alone:  g++ -std=c++11 -Wall -Wextra -Isrc tests/test_hash_table.cpp -o test_hash_table.exe
//             .\test_hash_table.exe
#include <string>
#include "test_utils.h"
#include "../src/hash_table.h"
using namespace testutil;

int runHashTableTests() {
    Suite suite("HashTable (src/hash_table.h)");

    suite.step("empty table");
    HashTable<int> h;
    check(h.size() == 0, "size is 0");
    check(h.find(5) == nullptr, "find returns nullptr");
    check(!h.remove(5), "remove returns false");
    check(h.bucketTotal() == 16 && h.longestChain() == 0, "starts with 16 empty buckets");

    suite.step("insert, find and update through the pointer");
    check(h.insert(1, 100) && h.insert(2, 200) && h.insert(3, 300), "insert 3 keys");
    check(h.size() == 3, "size is 3");
    check(h.find(2) != nullptr && *h.find(2) == 200, "find gives the stored value");
    *h.find(2) = 222;
    check(*h.find(2) == 222, "the value can be changed through the returned pointer");

    suite.step("duplicate keys are rejected");
    check(!h.insert(1, 999), "inserting an existing key returns false");
    check(*h.find(1) == 100 && h.size() == 3, "the old value and the size are unchanged");

    suite.step("special keys: 0 and negative numbers");
    check(h.insert(0, 7) && h.insert(-1, 8) && h.insert(-2147483647, 9), "insert 0, -1 and a very small number");
    check(*h.find(0) == 7 && *h.find(-1) == 8 && *h.find(-2147483647) == 9, "they are found again");
    check(h.insert(2147483647, 10) && *h.find(2147483647) == 10, "the biggest int works too");

    suite.step("remove and insert again");
    check(h.remove(1) && h.find(1) == nullptr, "remove key 1");
    check(!h.remove(1), "removing it again returns false");
    check(h.insert(1, 111) && *h.find(1) == 111, "the key can be inserted again with a new value");

    suite.step("rehash happens when the load factor passes 0.75");
    HashTable<int> r;
    for (int i = 0; i < 12; i++) r.insert(i, i);          // 12 keys = exactly 0.75 of 16 buckets
    check(r.bucketTotal() == 16, "12 keys still fit in 16 buckets");
    r.insert(12, 12);                                      // the 13th key needs more buckets
    check(r.bucketTotal() == 32, "the 13th key doubles the buckets to 32");
    bool allFound = true;
    for (int i = 0; i <= 12; i++) if (r.find(i) == nullptr || *r.find(i) != i) allFound = false;
    check(allFound, "all keys are still found after the rehash");

    suite.step("200000 keys");
    HashTable<int> big;
    for (int i = 0; i < 200000; i++) big.insert(i * 3, i);
    check(big.size() == 200000, "200000 keys are stored");
    bool bigOk = true;
    for (int i = 0; i < 200000; i++) {
        int* v = big.find(i * 3);
        if (v == nullptr || *v != i) bigOk = false;
    }
    check(bigOk, "every key gives the right value");
    check(big.find(1) == nullptr && big.find(200000 * 3) == nullptr, "keys that were never inserted are not found");
    std::cout << "    buckets: " << big.bucketTotal() << ", longest chain: " << big.longestChain() << "\n";
    check(big.longestChain() < 20, "the longest chain is short (the hash function spreads the keys well)");
    check((double)big.size() / big.bucketTotal() <= 0.75, "the load factor is at most 0.75");

    suite.step("remove half of the keys");
    bool removedOk = true;
    for (int i = 0; i < 200000; i += 2) if (!big.remove(i * 3)) removedOk = false;
    check(removedOk && big.size() == 100000, "100000 keys were removed");
    check(big.find(0) == nullptr && big.find(3) != nullptr, "the right keys were removed");

    suite.step("keys that fall into the same bucket (collisions)");
    HashTable<int> c;
    for (int i = 0; i < 1000; i++) c.insert(i, i);       // 1000 keys in 2048 buckets: some collisions happen
    int longest = c.longestChain();
    check(longest >= 1, "at least one key is stored");
    bool chainOk = true;
    for (int i = 0; i < 1000; i++) if (c.find(i) == nullptr || *c.find(i) != i) chainOk = false;
    check(chainOk, "keys in a shared bucket are all found correctly");
    for (int i = 0; i < 1000; i += 3) c.remove(i);
    bool afterRemove = true;
    for (int i = 0; i < 1000; i++) {
        bool shouldExist = (i % 3 != 0);
        if ((c.find(i) != nullptr) != shouldExist) afterRemove = false;
    }
    check(afterRemove, "removing keys from shared buckets does not break the other keys");

    suite.step("other value types (text and pointers)");
    HashTable<std::string> names;
    names.insert(1, "Ghulam Ali");
    names.insert(2, "Jagjit Singh");
    check(names.find(2) != nullptr && *names.find(2) == "Jagjit Singh", "std::string values work");
    int number = 5;
    HashTable<int*> ptrs;
    ptrs.insert(10, &number);
    check(ptrs.find(10) != nullptr && **ptrs.find(10) == 5, "pointer values work");

    return suite.finish();
}

#ifndef TEST_ALL
int main() { return runHashTableTests() == 0 ? 0 : 1; }
#endif
