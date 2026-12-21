// dynamic_array.h
// DATA STRUCTURE 1 (Baseline): Dynamic Array
// Gaane ek continuous memory block mein rakhe jate hain.
// Jab jagah khatam ho jaye to size double kar ke naya block banate hain.
#pragma once
#include <random>
#include <utility>
#include "playlist.h"

class DynamicArray : public Playlist {
private:
    Song* data;      // gaano ka array
    int count;       // abhi kitne gaane hain
    int capacity;    // array ki total jagah
    int cursor;      // abhi kaunsa gaana play ho raha hai (index)

    // Array ko double size ka karo. Cost O(n) hai, lekin kabhi kabhi hoti hai,
    // isliye add() ki "amortized" cost O(1) rehti hai.
    void grow() {
        int newCap = capacity * 2;
        Song* bigger = new Song[newCap];
        for (int i = 0; i < count; i++) {
            bigger[i] = data[i];
        }
        delete[] data;   // purani memory wapas karo (leak na ho)
        data = bigger;
        capacity = newCap;
    }

public:
    DynamicArray() : data(new Song[16]), count(0), capacity(16), cursor(-1) {}

    // Copy mana hai, warna do objects ek hi memory delete kar denge
    DynamicArray(const DynamicArray&) = delete;
    DynamicArray& operator=(const DynamicArray&) = delete;

    ~DynamicArray() { delete[] data; }

    // O(1) amortized: bas end mein likh do
    void add(const Song& s) override {
        if (count == capacity) grow();
        data[count++] = s;
    }

    // O(n): pehle dhoondo (linear scan), phir baaki gaano ko left shift karo
    bool removeById(int id) override {
        int pos = -1;
        for (int i = 0; i < count; i++) {
            if (data[i].id == id) { pos = i; break; }
        }
        if (pos == -1) return false;

        for (int i = pos; i < count - 1; i++) {
            data[i] = data[i + 1];   // shift left
        }
        count--;

        // Cursor ko sahi rakho
        if (pos < cursor) cursor--;
        if (cursor >= count) cursor = count - 1;
        return true;
    }

    // O(1): index +1, end par pohanchne par wapas shuru (circular)
    const Song* next() override {
        if (count == 0) return nullptr;
        cursor = (cursor + 1) % count;
        return &data[cursor];
    }

    // O(1): index -1, shuru se pehle ho to end par chale jao
    const Song* prev() override {
        if (count == 0) return nullptr;
        if (cursor <= 0) cursor = count - 1;
        else cursor--;
        return &data[cursor];
    }

    // O(n): har gaane ka title check karo (linear scan)
    const Song* searchByTitle(const std::string& title) const override {
        for (int i = 0; i < count; i++) {
            if (data[i].title == title) return &data[i];
        }
        return nullptr;
    }

    // O(n): Fisher-Yates shuffle. Peeche se shuru karo, har jagah par
    // random position se swap karo.
    void shuffle(unsigned seed) override {
        std::mt19937 rng(seed);
        for (int i = count - 1; i > 0; i--) {
            int j = (int)(rng() % (i + 1));
            std::swap(data[i], data[j]);
        }
        cursor = -1;   // shuffle ke baad dobara shuru se
    }

    int size() const override { return count; }
    std::string name() const override { return "DynamicArray"; }
};
