// test_playlist_contract.cpp
// The "contract" test: the SAME checks are run on all four playlist structures
// (DynamicArray, DoublyLinkedList, HashBSTPlaylist and StdReferencePlaylist).
// Every structure must follow the rules of src/playlist.h in exactly the same way.
// Run alone:  g++ -std=c++11 -Wall -Wextra -Isrc tests/test_playlist_contract.cpp -o test_playlist_contract.exe
//             .\test_playlist_contract.exe
#include "test_utils.h"
#include "../src/doubly_linked_list.h"
#include "../src/dynamic_array.h"
#include "../src/hash_bst_playlist.h"
#include "../src/std_reference_playlist.h"
using namespace testutil;

namespace {

template <typename P>
void contractChecks(const std::string& label) {
    std::cout << "  " << label << " ...\n";
    const std::string who = label + ": ";

    {   // empty playlist
        P p;
        check(p.size() == 0, who + "size is 0 when empty");
        check(p.next() == nullptr && p.prev() == nullptr, who + "next/prev give nullptr when empty");
        check(p.searchByTitle("x") == nullptr, who + "search gives nullptr when empty");
        check(!p.removeById(1), who + "remove gives false when empty");
        check(!p.name().empty(), who + "name() is not empty");
    }
    {   // add, then next and previous (circular)
        P p;
        for (int i = 1; i <= 5; i++) p.add(makeSong(i));
        check(p.size() == 5, who + "size is 5 after adding 5 songs");
        check(p.next()->id == 1, who + "first next = 1");
        check(p.next()->id == 2, who + "second next = 2");
        check(p.prev()->id == 1, who + "prev goes back to 1");
        check(p.prev()->id == 5, who + "prev before the first song wraps to the last (5)");
        check(p.next()->id == 1, who + "next after the last song wraps to the first (1)");
    }
    {   // prev first, on a fresh playlist
        P p;
        for (int i = 1; i <= 3; i++) p.add(makeSong(i));
        check(p.prev()->id == 3, who + "prev on a fresh playlist gives the last song");
    }
    {   // next and prev walk the same songs
        P p;
        for (int i = 1; i <= 50; i++) p.add(makeSong(i));
        check(traversalConsistent(p), who + "next() and prev() walk the same songs");
    }
    {   // search
        P p;
        for (int i = 1; i <= 5; i++) p.add(makeSong(i));
        check(p.searchByTitle("Song 3") != nullptr && p.searchByTitle("Song 3")->id == 3, who + "search finds Song 3");
        check(p.searchByTitle("Song 99") == nullptr, who + "search gives nullptr for a missing title");
        check(p.searchByTitle("song 3") == nullptr, who + "search is case sensitive");
        check(p.searchByTitle("") == nullptr, who + "search for an empty title gives nullptr");
        p.add(makeSong(6, "Chupke Chupke Raat Din (Live) #6"));
        check(p.searchByTitle("Chupke Chupke Raat Din (Live) #6") != nullptr, who + "titles with spaces, brackets and # are found");
    }
    {   // remove: middle, first, last, missing
        P p;
        for (int i = 1; i <= 5; i++) p.add(makeSong(i));
        check(p.removeById(3), who + "remove a middle song");
        check(p.searchByTitle("Song 3") == nullptr, who + "a removed song is not found");
        check(p.removeById(1) && p.removeById(5), who + "remove the first and the last song");
        check(!p.removeById(42), who + "removing a missing id gives false");
        check(!p.removeById(3), who + "removing the same id twice gives false the second time");
        check(p.size() == 2, who + "2 songs are left");
        check(playlistOrder(p) == std::vector<int>{2, 4}, who + "the remaining order is 2 4");
    }
    {   // remove everything and use the playlist again
        P p;
        for (int i = 1; i <= 3; i++) p.add(makeSong(i));
        p.next();
        check(p.removeById(1) && p.removeById(2) && p.removeById(3), who + "remove everything");
        check(p.size() == 0 && p.next() == nullptr && p.prev() == nullptr, who + "empty again: next/prev give nullptr");
        p.add(makeSong(10));
        check(p.next()->id == 10 && p.prev()->id == 10, who + "adding works again after being empty");
    }
    {   // cursor rule 1: the current song is removed -> next() gives the song after it
        P p;
        for (int i = 1; i <= 5; i++) p.add(makeSong(i));
        p.next(); p.next(); p.next();                       // song 3 is playing
        p.removeById(3);
        check(p.next()->id == 4, who + "after removing the current song, next() gives the following song (4)");
    }
    {   // cursor rule 2: a song before the current one is removed
        P p;
        for (int i = 1; i <= 5; i++) p.add(makeSong(i));
        for (int i = 0; i < 4; i++) p.next();               // song 4 is playing
        p.removeById(1);
        check(p.next()->id == 5, who + "removing an earlier song does not disturb the current position");
    }
    {   // cursor rule 3: a song after the current one is removed
        P p;
        for (int i = 1; i <= 5; i++) p.add(makeSong(i));
        p.next(); p.next();                                 // song 2 is playing
        p.removeById(5);
        check(p.next()->id == 3, who + "removing a later song does not disturb the current position");
    }
    {   // cursor rule 4: the first song is playing and is removed
        P p;
        for (int i = 1; i <= 3; i++) p.add(makeSong(i));
        p.next();                                           // song 1 is playing
        p.removeById(1);
        check(p.next()->id == 2, who + "after removing the first (current) song, next() gives 2");
    }
    {   // cursor rule 5: the last song is playing and is removed
        P p;
        for (int i = 1; i <= 3; i++) p.add(makeSong(i));
        p.next(); p.next(); p.next();                       // song 3 (the last) is playing
        p.removeById(3);
        check(p.next()->id == 1, who + "after removing the last (current) song, next() wraps to 1");
    }
    {   // shuffle
        P p;
        for (int i = 1; i <= 200; i++) p.add(makeSong(i));
        p.shuffle(5);
        check(p.size() == 200, who + "shuffle keeps the size");
        bool allThere = true;
        for (int i = 1; i <= 200; i++) if (p.searchByTitle("Song " + toText(i)) == nullptr) allThere = false;
        check(allThere, who + "all songs are still found after the shuffle");
        check(traversalConsistent(p), who + "next() and prev() agree after the shuffle");
    }
    {   // shuffle really changes the order, and is repeatable
        P a, b, c;
        for (int i = 1; i <= 100; i++) { a.add(makeSong(i)); b.add(makeSong(i)); c.add(makeSong(i)); }
        a.shuffle(31); b.shuffle(31); c.shuffle(32);
        std::vector<int> oa = playlistOrder(a), ob = playlistOrder(b), oc = playlistOrder(c);
        check(oa == ob, who + "the same seed gives the same order");
        check(oa != oc, who + "a different seed gives a different order");
        bool changed = false;
        for (int i = 0; i < 100; i++) if (oa[i] != i + 1) changed = true;
        check(changed, who + "the order is different from the original");
    }
    {   // shuffle on tiny playlists, then remove and add after a shuffle
        P p;
        p.shuffle(1);
        check(p.size() == 0 && p.next() == nullptr, who + "shuffle of an empty playlist does nothing");
        p.add(makeSong(1));
        p.shuffle(1);
        check(p.size() == 1 && p.next()->id == 1, who + "shuffle of 1 song keeps it");
        for (int i = 2; i <= 10; i++) p.add(makeSong(i));
        p.shuffle(2);
        check(p.removeById(5) && p.size() == 9, who + "remove works after a shuffle");
        p.add(makeSong(11));
        check(p.size() == 10 && p.searchByTitle("Song 11") != nullptr, who + "add works after a shuffle");
        check(traversalConsistent(p), who + "next() and prev() agree after shuffle, remove and add");
    }
    {   // bigger test
        P p;
        for (int i = 1; i <= 3000; i++) p.add(makeSong(i));
        bool searchOk = true;
        for (int i = 1; i <= 3000; i += 7) {
            const Song* s = p.searchByTitle("Song " + toText(i));
            if (s == nullptr || s->id != i) searchOk = false;
        }
        check(searchOk, who + "3000 songs: searching gives the right songs");
        bool removeOk = true;
        for (int i = 2; i <= 3000; i += 2) if (!p.removeById(i)) removeOk = false;
        check(removeOk && p.size() == 1500, who + "removing every second song leaves 1500");
        check(p.searchByTitle("Song 2") == nullptr && p.searchByTitle("Song 3") != nullptr, who + "the right songs were removed");
    }
}

}  // namespace

int runPlaylistContractTests() {
    Suite suite("Playlist contract: the same checks on all four structures (src/playlist.h)");
    contractChecks<DynamicArray>("DynamicArray");
    contractChecks<DoublyLinkedList>("DoublyLinkedList");
    contractChecks<HashBSTPlaylist>("HashBSTPlaylist");
    contractChecks<StdReferencePlaylist>("StdReferencePlaylist");
    return suite.finish();
}

#ifndef TEST_ALL
int main() { return runPlaylistContractTests() == 0 ? 0 : 1; }
#endif
