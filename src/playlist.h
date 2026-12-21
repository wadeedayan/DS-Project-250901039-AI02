// playlist.h
// This is an "interface" (a list of rules). All three data structures
// (Dynamic Array, Doubly Linked List, Hash Table + BST) follow these rules,
// so the benchmark can run exactly the same operations on each of them.
// This keeps the comparison fair.
//
// Note: the Song pointers returned by next(), prev() and searchByTitle() are only
// valid until the playlist is changed again (add, remove or shuffle). Use them
// immediately and do not store them.
#pragma once
#include <string>
#include "song.h"

class Playlist {
public:
    virtual ~Playlist() {}

    // Add a new song at the end of the playlist
    virtual void add(const Song& s) = 0;

    // Delete a song by its ID. Returns true if the song was found and removed.
    virtual bool removeById(int id) = 0;

    // Move to the next song (in playlist order). Returns nullptr if the playlist is empty.
    virtual const Song* next() = 0;

    // Move to the previous song. Returns nullptr if the playlist is empty.
    virtual const Song* prev() = 0;

    // Find a song by its exact title. Returns nullptr if not found.
    virtual const Song* searchByTitle(const std::string& title) const = 0;

    // Put the playlist in random order (Fisher-Yates shuffle)
    virtual void shuffle(unsigned seed) = 0;

    // Number of songs in the playlist
    virtual int size() const = 0;

    // Name of the structure (used in CSV files and reports)
    virtual std::string name() const = 0;
};
