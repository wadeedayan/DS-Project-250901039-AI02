// test_bst.cpp
// Tests src/bst.h (binary search tree sorted by title), including all delete cases,
// prefix search, the worst case and a random comparison with a simple brute-force search.
// Run alone:  g++ -std=c++11 -Wall -Wextra -Isrc tests/test_bst.cpp -o test_bst.exe
//             .\test_bst.exe
#include <algorithm>
#include <random>
#include "test_utils.h"
#include "../src/bst.h"
using namespace testutil;

namespace {
// Brute force: how many songs have a title that starts with the prefix?
int bruteCount(const std::vector<Song>& songs, const std::vector<bool>& alive, const std::string& prefix) {
    int count = 0;
    for (size_t i = 0; i < songs.size(); i++) {
        if (alive[i] && songs[i].title.compare(0, prefix.size(), prefix) == 0) count++;
    }
    return count;
}
}  // namespace

int runBstTests() {
    Suite suite("TitleBST (src/bst.h)");

    suite.step("empty tree");
    TitleBST empty;
    check(empty.size() == 0 && empty.height() == 0, "size and height are 0");
    check(empty.findTitle("x") == nullptr, "nothing can be found");
    GrowArray<const Song*> out;
    check(empty.findPrefix("a", 10, out) == 0, "a prefix search gives nothing");
    Song ghost = makeSong(1, "ghost");
    check(!empty.remove(&ghost), "remove returns false");

    suite.step("insert, find and height");
    std::vector<Song> songs;
    songs.push_back(makeSong(1, "M"));
    songs.push_back(makeSong(2, "F"));
    songs.push_back(makeSong(3, "T"));
    songs.push_back(makeSong(4, "B"));
    songs.push_back(makeSong(5, "H"));
    songs.push_back(makeSong(6, "P"));
    songs.push_back(makeSong(7, "W"));
    TitleBST t;
    for (size_t i = 0; i < songs.size(); i++) t.insert(&songs[i]);
    check(t.size() == 7, "7 songs are stored");
    check(t.height() == 3, "this order makes a perfectly balanced tree of height 3");
    check(t.findTitle("H") != nullptr && t.findTitle("H")->id == 5, "H is found");
    check(t.findTitle("Z") == nullptr && t.findTitle("A") == nullptr, "titles that are not in the tree are not found");

    suite.step("prefix search");
    std::vector<Song> words;
    words.push_back(makeSong(1, "Alpha 1"));
    words.push_back(makeSong(2, "Alpha 2"));
    words.push_back(makeSong(3, "Beta 1"));
    words.push_back(makeSong(4, "Alphabet 3"));
    words.push_back(makeSong(5, "Gamma"));
    TitleBST p;
    for (size_t i = 0; i < words.size(); i++) p.insert(&words[i]);
    check(p.findPrefix("Alpha", 100, out) == 3, "prefix 'Alpha' gives 3 songs");
    check(out.size() == 3 && out[0]->title == "Alpha 1" && out[1]->title == "Alpha 2" && out[2]->title == "Alphabet 3",
          "the results are in sorted order");
    check(p.findPrefix("Alpha", 2, out) == 2 && out[1]->title == "Alpha 2", "the limit works and keeps the sorted order");
    check(p.findPrefix("Alpha", 0, out) == 0, "a limit of 0 gives nothing");
    check(p.findPrefix("Zed", 10, out) == 0 && out.empty(), "a prefix that does not exist gives nothing");
    check(p.findPrefix("", 100, out) == 5, "an empty prefix gives all songs");
    check(p.findPrefix("Beta 1", 10, out) == 1, "a full title works as a prefix");
    check(p.findPrefix("alpha", 10, out) == 0, "the prefix search is case sensitive");

    suite.step("remove: a leaf (no children)");
    TitleBST d1;
    for (size_t i = 0; i < songs.size(); i++) d1.insert(&songs[i]);
    check(d1.remove(&songs[3]), "remove B (a leaf)");
    check(d1.findTitle("B") == nullptr && d1.size() == 6, "B is gone, 6 songs are left");

    suite.step("remove: a node with one child");
    std::vector<Song> chain;
    chain.push_back(makeSong(1, "M"));
    chain.push_back(makeSong(2, "F"));
    chain.push_back(makeSong(3, "B"));       // M -> left F -> left B
    TitleBST d2;
    for (size_t i = 0; i < chain.size(); i++) d2.insert(&chain[i]);
    check(d2.remove(&chain[1]), "remove F (it has one child)");
    check(d2.findTitle("B") != nullptr && d2.findTitle("M") != nullptr && d2.findTitle("F") == nullptr,
          "B and M are still there");
    check(d2.height() == 2, "B moved up, the height is 2");

    suite.step("remove: a node with two children");
    TitleBST d3;
    for (size_t i = 0; i < songs.size(); i++) d3.insert(&songs[i]);
    check(d3.remove(&songs[1]), "remove F (it has two children: B and H)");
    check(d3.findTitle("F") == nullptr, "F is gone");
    check(d3.findTitle("B") != nullptr && d3.findTitle("H") != nullptr, "B and H are still found");
    check(d3.findPrefix("", 100, out) == 6, "6 songs are left");
    bool sorted = true;
    for (int i = 1; i < out.size(); i++) if (out[i - 1]->title >= out[i]->title) sorted = false;
    check(sorted, "the remaining songs are still in sorted order");

    suite.step("remove: the root");
    TitleBST d4;
    for (size_t i = 0; i < songs.size(); i++) d4.insert(&songs[i]);
    check(d4.remove(&songs[0]), "remove M (the root)");
    check(d4.findTitle("M") == nullptr && d4.size() == 6, "M is gone");
    check(d4.findPrefix("", 100, out) == 6, "all 6 other songs are reachable");
    check(!d4.remove(&songs[0]), "removing M again returns false");

    suite.step("remove everything, then insert again");
    for (size_t i = 0; i < songs.size(); i++) d4.remove(&songs[i]);
    check(d4.size() == 0 && d4.height() == 0, "the tree is empty again");
    d4.insert(&songs[2]);
    check(d4.size() == 1 && d4.height() == 1 && d4.findTitle("T") != nullptr, "the tree works again");

    suite.step("songs with the same title");
    Song s1 = makeSong(10, "Same");
    Song s2 = makeSong(11, "Same");
    Song s3 = makeSong(12, "Same");
    TitleBST dup;
    dup.insert(&s1); dup.insert(&s2); dup.insert(&s3);
    check(dup.size() == 3 && dup.findTitle("Same") != nullptr, "three songs with the same title are stored");
    check(dup.remove(&s2), "remove the middle one (by title and id)");
    check(dup.findTitle("Same") != nullptr && dup.size() == 2, "the title can still be found");
    check(dup.findPrefix("Same", 10, out) == 2, "two songs are left with that title");
    dup.remove(&s1);
    dup.remove(&s3);
    check(dup.findTitle("Same") == nullptr && dup.size() == 0, "after removing all of them the title is gone");

    suite.step("worst case: titles inserted in sorted order (10000 songs)");
    const int N = 10000;
    std::vector<Song> sortedSongs;
    for (int i = 1; i <= N; i++) sortedSongs.push_back(makeSong(i, numberedTitle("T", i)));
    TitleBST line;
    for (int i = 0; i < N; i++) line.insert(&sortedSongs[i]);
    check(line.height() == N, "the height is N (the tree is a straight line)");
    check(line.findTitle(numberedTitle("T", 9876)) != nullptr, "search still works in the straight-line tree");
    check(line.findPrefix("T 0099", 100, out) == 100 || out.size() > 0, "prefix search works in the straight-line tree");
    check(line.remove(&sortedSongs[0]) && line.remove(&sortedSongs[N - 1]), "remove works at both ends");
    // the destructor runs at the end of this block and must not crash on a 10000 level tree

    suite.step("random insert order keeps the tree short (10000 songs)");
    std::vector<int> order;
    for (int i = 0; i < N; i++) order.push_back(i);
    std::mt19937 rng(3);
    std::shuffle(order.begin(), order.end(), rng);
    TitleBST rnd;
    for (int i = 0; i < N; i++) rnd.insert(&sortedSongs[order[i]]);
    std::cout << "    height of the random tree: " << rnd.height() << "\n";
    check(rnd.height() < 60, "the height is small (about 2 * log2(N))");

    suite.step("random test against brute force (5000 songs, many removes)");
    std::mt19937 rng2(11);
    const int M = 5000;
    std::vector<Song> pool;
    for (int i = 0; i < M; i++) {
        // titles from a small alphabet so that many share the same beginning
        std::string title;
        int len = 3 + (int)(rng2() % 4);
        for (int k = 0; k < len; k++) title += (char)('a' + (int)(rng2() % 4));
        pool.push_back(makeSong(i + 1, title));
    }
    std::vector<bool> alive(M, true);
    TitleBST tree;
    for (int i = 0; i < M; i++) tree.insert(&pool[i]);
    int removed = 0;
    for (int i = 0; i < 3000; i++) {
        int idx = (int)(rng2() % M);
        if (alive[idx]) {
            alive[idx] = false;
            check(tree.remove(&pool[idx]), "a live song can be removed");
            removed++;
        } else if (tree.remove(&pool[idx])) {
            check(false, "a song that was already removed must not be removable again");
        }
    }
    check(tree.size() == M - removed, "the size matches the number of live songs");
    const char* prefixes[8] = {"a", "ab", "abc", "b", "ca", "dd", "cab", "dcba"};
    bool prefixOk = true;
    for (int k = 0; k < 8; k++) {
        int found = tree.findPrefix(prefixes[k], 100000, out);
        if (found != bruteCount(pool, alive, prefixes[k])) prefixOk = false;
    }
    check(prefixOk, "prefix counts agree with the brute-force counts for 8 different prefixes");
    int total = tree.findPrefix("", 100000, out);
    check(total == M - removed, "an empty prefix returns exactly the live songs");
    bool orderOk = true;
    for (int i = 1; i < out.size(); i++) {
        const Song* x = out[i - 1];
        const Song* y = out[i];
        if (x->title > y->title || (x->title == y->title && x->id >= y->id)) orderOk = false;
    }
    check(orderOk, "the results are sorted by (title, id)");
    bool noDead = true;
    for (int i = 0; i < out.size(); i++) if (!alive[out[i]->id - 1]) noDead = false;
    check(noDead, "no removed song appears in the results");

    return suite.finish();
}

#ifndef TEST_ALL
int main() { return runBstTests() == 0 ? 0 : 1; }
#endif
