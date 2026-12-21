// std_reference_playlist.h
// 4th structure: REFERENCE BASELINE built with the C++ standard library.
//
// The project rules allow standard containers only "as a fourth external reference
// baseline". This class is exactly that. It has the same idea as the Hash Table + BST
// structure, but every part is a ready-made standard container:
//   std::list           -> playlist order        (our version: doubly linked list of records)
//   std::unordered_map  -> song ID to song       (our version: HashTable)
//   std::map            -> sorted by title       (our version: TitleBST)
//
// It is NOT part of the "best / worst" verdict of the three from-scratch structures.
// It only shows how our own code compares with the professional library.
#pragma once
#include <iterator>
#include <limits>
#include <list>
#include <map>
#include <random>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include "playlist.h"
#include "random_util.h"

class StdReferencePlaylist : public Playlist {
private:
    typedef std::list<Song>::iterator Iter;

    std::list<Song> songs;                              // playlist order
    std::unordered_map<int, Iter> byId;                 // ID -> position in the list
    std::map<std::pair<std::string, int>, Iter> byTitle; // (title, ID) -> position in the list
    Iter cursor;                                        // the song that is playing now
    bool hasCursor;                                     // false = nothing is playing yet

public:
    StdReferencePlaylist() : hasCursor(false) {}

    // Add at the end. If the ID already exists, nothing is added (same rule as Hash Table + BST).
    void add(const Song& s) override {
        if (byId.find(s.id) != byId.end()) return;
        songs.push_back(s);
        Iter it = std::prev(songs.end());
        byId[s.id] = it;
        byTitle[std::make_pair(s.title, s.id)] = it;
    }

    bool removeById(int id) override {
        std::unordered_map<int, Iter>::iterator found = byId.find(id);
        if (found == byId.end()) return false;
        Iter it = found->second;

        // If this song is playing, move the cursor back one song (same rule as the other structures)
        if (hasCursor && cursor == it) {
            if (it == songs.begin()) hasCursor = false;
            else cursor = std::prev(it);
        }
        byTitle.erase(std::make_pair(it->title, it->id));
        byId.erase(found);
        songs.erase(it);
        return true;
    }

    const Song* next() override {
        if (songs.empty()) return nullptr;
        if (!hasCursor || std::next(cursor) == songs.end()) cursor = songs.begin();
        else ++cursor;
        hasCursor = true;
        return &*cursor;
    }

    const Song* prev() override {
        if (songs.empty()) return nullptr;
        if (!hasCursor || cursor == songs.begin()) cursor = std::prev(songs.end());
        else --cursor;
        hasCursor = true;
        return &*cursor;
    }

    const Song* searchByTitle(const std::string& title) const override {
        // Find the first key whose title is equal or bigger, then check that the title matches
        std::map<std::pair<std::string, int>, Iter>::const_iterator it =
            byTitle.lower_bound(std::make_pair(title, std::numeric_limits<int>::min()));
        if (it != byTitle.end() && it->first.first == title) return &*it->second;
        return nullptr;
    }

    // Fisher-Yates on the list positions. splice() moves the nodes without copying the
    // songs, so the iterators stored in the two maps stay valid.
    void shuffle(unsigned seed) override {
        int count = size();
        if (count < 2) return;

        std::vector<Iter> order;
        order.reserve(count);
        for (Iter it = songs.begin(); it != songs.end(); ++it) order.push_back(it);

        std::mt19937 rng(seed);
        for (int i = count - 1; i > 0; i--) {
            int j = randomBelow(rng, i + 1);
            std::swap(order[i], order[j]);
        }

        std::list<Song> reordered;
        for (size_t i = 0; i < order.size(); i++) {
            reordered.splice(reordered.end(), songs, order[i]);
        }
        songs.swap(reordered);
        hasCursor = false;
    }

    int size() const override { return (int)songs.size(); }
    std::string name() const override { return "StdReference"; }
};
