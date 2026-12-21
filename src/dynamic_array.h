// dynamic_array.h
// DATA STRUCTURE 1 (Baseline): Dynamic Array
// Songs are stored in one continuous block of memory.
// When the block is full, we allocate a new block twice as big and move the songs.
#pragma once
#include <random>
#include <utility>
#include "playlist.h"
#include "random_util.h"

class DynamicArray : public Playlist {
private:
    Song* data;      // the array of songs
    int count;       // how many songs are stored now
    int capacity;    // how many songs the array can hold
    int cursor;      // index of the song that is playing now (-1 = none yet)

    // Make the array twice as big. This costs O(n), but it happens rarely,
    // so add() is still O(1) "amortized" (on average).
    void grow() {
        int newCap = capacity * 2;
        Song* bigger = new Song[newCap];
        for (int i = 0; i < count; i++) {
            bigger[i] = std::move(data[i]);   // move instead of copy (faster)
        }
        delete[] data;   // free the old memory (avoids a memory leak)
        data = bigger;
        capacity = newCap;
    }

public:
    DynamicArray() : data(new Song[16]), count(0), capacity(16), cursor(-1) {}

    // Copying is not allowed. Otherwise two objects would delete the same memory.
    DynamicArray(const DynamicArray&) = delete;
    DynamicArray& operator=(const DynamicArray&) = delete;

    ~DynamicArray() { delete[] data; }

    // O(1) amortized: just write the song at the end
    void add(const Song& s) override {
        if (count == capacity) grow();
        data[count++] = s;
    }

    // O(n): find the song with a linear scan, then shift the later songs left
    bool removeById(int id) override {
        int pos = -1;
        for (int i = 0; i < count; i++) {
            if (data[i].id == id) { pos = i; break; }
        }
        if (pos == -1) return false;

        for (int i = pos; i < count - 1; i++) {
            data[i] = std::move(data[i + 1]);   // shift left (move is faster than copy)
        }
        count--;

        // Keep the cursor correct. If the removed song was the current one (or was
        // before it), the cursor steps back by one. This matches the linked list,
        // so next() returns the correct song afterwards.
        if (pos <= cursor) cursor--;
        if (cursor >= count) cursor = count - 1;
        return true;
    }

    // O(1): index + 1. After the last song, go back to the first one (circular).
    const Song* next() override {
        if (count == 0) return nullptr;
        cursor = (cursor + 1) % count;
        return &data[cursor];
    }

    // O(1): index - 1. Before the first song, go to the last one (circular).
    const Song* prev() override {
        if (count == 0) return nullptr;
        if (cursor <= 0) cursor = count - 1;
        else cursor--;
        return &data[cursor];
    }

    // O(n): check the title of every song (linear scan)
    const Song* searchByTitle(const std::string& title) const override {
        for (int i = 0; i < count; i++) {
            if (data[i].title == title) return &data[i];
        }
        return nullptr;
    }

    // O(n): Fisher-Yates shuffle. Go from the end to the start and swap each
    // song with a randomly chosen song at or before it.
    void shuffle(unsigned seed) override {
        std::mt19937 rng(seed);
        for (int i = count - 1; i > 0; i--) {
            int j = randomBelow(rng, i + 1);
            std::swap(data[i], data[j]);
        }
        cursor = -1;   // after a shuffle, start again from the beginning
    }

    int size() const override { return count; }
    std::string name() const override { return "DynamicArray"; }
};
