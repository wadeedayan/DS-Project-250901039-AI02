// playlist.h
// Yeh ek "interface" hai. Teeno data structures (Array, Linked List,
// Hash+BST) isi ke rules follow karte hain, taake benchmark mein
// SAME operations teeno par chal sakein (fair comparison).
#pragma once
#include <string>
#include "song.h"

class Playlist {
public:
    virtual ~Playlist() {}

    // Playlist ke end mein naya gaana add karo
    virtual void add(const Song& s) = 0;

    // ID se gaana delete karo. Mil gaya to true, warna false
    virtual bool removeById(int id) = 0;

    // Agla gaana (playlist order mein). Khali playlist ho to nullptr
    virtual const Song* next() = 0;

    // Pichla gaana. Khali playlist ho to nullptr
    virtual const Song* prev() = 0;

    // Title se dhoondo. Na mile to nullptr
    virtual const Song* searchByTitle(const std::string& title) const = 0;

    // Playlist ko random order mein karo (Fisher-Yates)
    virtual void shuffle(unsigned seed) = 0;

    // Kitne gaane hain
    virtual int size() const = 0;

    // Structure ka naam (CSV/report ke liye)
    virtual std::string name() const = 0;
};
