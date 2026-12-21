// test_hash_bst_playlist.cpp
// Tests the special features of src/hash_bst_playlist.h (Data structure 3):
// the hash table, the BST and the playlist order must always agree with each other.
// Run alone:  g++ -std=c++11 -Wall -Wextra -Isrc tests/test_hash_bst_playlist.cpp -o test_hash_bst_playlist.exe
//             .\test_hash_bst_playlist.exe
#include "test_utils.h"
#include "../src/csv_loader.h"
#include "../src/hash_bst_playlist.h"
using namespace testutil;

int runHashBstPlaylistTests() {
    Suite suite("HashBSTPlaylist (src/hash_bst_playlist.h)");

    suite.step("name and statistics of an empty playlist");
    HashBSTPlaylist empty;
    check(empty.name() == "HashTable+BST", "name() is HashTable+BST");
    check(empty.treeHeight() == 0 && empty.longestHashChain() == 0 && empty.hashBucketCount() == 16,
          "an empty playlist has height 0, no chains and 16 buckets");

    suite.step("a duplicate ID is ignored");
    HashBSTPlaylist d;
    d.add(makeSong(1, "First"));
    d.add(makeSong(1, "Second"));
    check(d.size() == 1, "the second song with the same id is not added");
    check(d.searchByTitle("First") != nullptr && d.searchByTitle("Second") == nullptr, "the first song is kept");
    check(d.searchById(1) != nullptr && d.searchById(1)->title == "First", "searchById gives the first song");

    suite.step("search by ID");
    HashBSTPlaylist s;
    for (int i = 1; i <= 100; i++) s.add(makeSong(i));
    check(s.searchById(50) != nullptr && s.searchById(50)->title == "Song 50", "searchById finds song 50");
    check(s.searchById(0) == nullptr && s.searchById(101) == nullptr && s.searchById(-5) == nullptr,
          "missing ids are not found");

    suite.step("prefix search through the playlist");
    HashBSTPlaylist p;
    p.add(makeSong(1, "Afreen Afreen (Live) #1"));
    p.add(makeSong(2, "Afreen Afreen (Original) #2"));
    p.add(makeSong(3, "Lag Ja Gale (Live) #3"));
    p.add(makeSong(4, "Allah Hu Allah Hu (Live) #4"));
    GrowArray<const Song*> out;
    check(p.searchPrefix("Afreen", 10, out) == 2, "prefix 'Afreen' finds 2 songs");
    check(out.size() == 2 && out[0]->id == 1 && out[1]->id == 2, "the results are sorted by title");
    check(p.searchPrefix("A", 10, out) == 3, "prefix 'A' finds 3 songs");
    check(p.searchPrefix("A", 1, out) == 1, "the limit works");
    check(p.searchPrefix("Zzz", 10, out) == 0, "a missing prefix finds nothing");

    suite.step("remove updates the hash table, the BST and the playlist order");
    HashBSTPlaylist r;
    r.add(makeSong(1, "Afreen Afreen (Live) #1"));
    r.add(makeSong(2, "Afreen Afreen (Original) #2"));
    r.add(makeSong(3, "Lag Ja Gale (Live) #3"));
    check(r.removeById(2), "remove song 2");
    check(r.searchById(2) == nullptr, "the hash table no longer has id 2");
    check(r.searchByTitle("Afreen Afreen (Original) #2") == nullptr, "the BST no longer has the title");
    check(r.searchPrefix("Afreen", 10, out) == 1 && out[0]->id == 1, "the prefix search no longer returns it");
    check(playlistOrder(r) == std::vector<int>{1, 3}, "the playlist order is 1 3");
    check(r.size() == 2, "size is 2");
    r.add(makeSong(2, "Afreen Afreen (Original) #2"));
    check(r.searchById(2) != nullptr && r.searchByTitle("Afreen Afreen (Original) #2") != nullptr,
          "the same id and title can be added again");
    check(r.size() == 3, "size is 3 again");

    suite.step("shuffle keeps the hash table and the BST valid");
    HashBSTPlaylist sh;
    for (int i = 1; i <= 1000; i++) sh.add(makeSong(i));
    int heightBefore = sh.treeHeight();
    sh.shuffle(99);
    check(sh.treeHeight() == heightBefore, "the shuffle does not change the BST (same height)");
    bool allOk = true;
    for (int i = 1; i <= 1000; i++) {
        const Song* byId = sh.searchById(i);
        const Song* byTitle = sh.searchByTitle("Song " + toText(i));
        if (byId == nullptr || byTitle == nullptr || byId != byTitle) allOk = false;
    }
    check(allOk, "after the shuffle every song is found by id and by title, and both give the same song");
    check(traversalConsistent(sh), "the playlist order is a consistent chain after the shuffle");
    check(sh.removeById(500) && sh.searchById(500) == nullptr && sh.searchByTitle("Song 500") == nullptr,
          "removing a song after a shuffle updates all three parts");
    check(sh.size() == 999, "size is 999");

    suite.step("remove in a mixed order keeps everything consistent");
    HashBSTPlaylist mix;
    for (int i = 1; i <= 2000; i++) mix.add(makeSong(i));
    for (int i = 2000; i >= 1; i -= 3) mix.removeById(i);
    for (int i = 1; i <= 2000; i += 5) mix.removeById(i);
    bool consistent = true;
    int alive = 0;
    for (int i = 1; i <= 2000; i++) {
        bool removed = ((2000 - i) % 3 == 0) || ((i - 1) % 5 == 0);
        const Song* byId = mix.searchById(i);
        const Song* byTitle = mix.searchByTitle("Song " + toText(i));
        if (removed) { if (byId != nullptr || byTitle != nullptr) consistent = false; }
        else { alive++; if (byId == nullptr || byTitle != byId) consistent = false; }
    }
    check(consistent, "removed songs are gone from every index, the other songs are in every index");
    check(mix.size() == alive, "the size matches the number of remaining songs");
    check(mix.searchPrefix("", 100000, out) == alive, "the BST contains exactly the remaining songs");

    suite.step("statistics");
    HashBSTPlaylist stats;
    for (int i = 1; i <= 5000; i++) stats.add(makeSong(i, numberedTitle("S", i)));
    check(stats.treeHeight() == 5000, "sorted titles make the BST a straight line (height 5000)");
    check(stats.hashBucketCount() >= 5000 * 4 / 3, "the hash table has enough buckets (load factor <= 0.75)");
    check(stats.longestHashChain() >= 1 && stats.longestHashChain() < 20, "hash chains are short");

    suite.step("the 100k dataset (data/songs_100k.csv)");
    std::vector<Song> songs = loadSongs("data/songs_100k.csv");
    if (songs.empty()) {
        std::cout << "  (dataset not found: run generate_songs.exe first. This part is skipped)\n";
    } else {
        HashBSTPlaylist big;
        for (size_t i = 0; i < songs.size(); i++) big.add(songs[i]);
        check(big.size() == 100000, "100000 songs are added");
        std::cout << "    BST height: " << big.treeHeight() << ", longest hash chain: " << big.longestHashChain() << "\n";
        check(big.treeHeight() < 120, "the BST stays short for the dataset order");
        check(big.longestHashChain() < 20, "hash chains stay short");
        check(big.searchById(54321) != nullptr && big.searchById(54321)->id == 54321, "search by id");
        check(big.searchByTitle(songs[999].title) != nullptr && big.searchByTitle(songs[999].title)->id == songs[999].id,
              "search by title");
        check(big.searchPrefix("Chupke Chupke", 10, out) == 10, "prefix search 'Chupke Chupke' gives 10 results");
        bool allRemoved = true;
        for (size_t i = 0; i < songs.size(); i++) if (!big.removeById(songs[i].id)) allRemoved = false;
        check(allRemoved && big.size() == 0, "all 100000 songs are removed");
        check(big.next() == nullptr && big.treeHeight() == 0, "the playlist is empty and the BST is empty");
    }

    return suite.finish();
}

#ifndef TEST_ALL
int main() { return runHashBstPlaylistTests() == 0 ? 0 : 1; }
#endif
