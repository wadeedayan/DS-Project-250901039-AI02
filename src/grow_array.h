// grow_array.h
// A tiny growable array (used as a stack or a result list), written from scratch.
//
// Why does this file exist? The project rules say the core data structure logic must
// not use standard containers such as std::vector. The BST needs a stack for its
// loop-based traversals, so we use this small class instead.
//
// It works like the Dynamic Array: when it is full, it allocates a block twice as big.
#pragma once

template <typename T>
class GrowArray {
private:
    T* items;
    int count;
    int capacity;

    void grow() {
        int newCap = capacity * 2;
        T* bigger = new T[newCap];
        for (int i = 0; i < count; i++) bigger[i] = items[i];
        delete[] items;
        items = bigger;
        capacity = newCap;
    }

public:
    GrowArray() : items(new T[8]), count(0), capacity(8) {}

    // Copying is not allowed (it would make two objects share one block of memory)
    GrowArray(const GrowArray&) = delete;
    GrowArray& operator=(const GrowArray&) = delete;

    ~GrowArray() { delete[] items; }

    // Add an item at the end: O(1) amortized
    void push_back(const T& value) {
        if (count == capacity) grow();
        items[count++] = value;
    }

    // Remove the last item (the caller must make sure the array is not empty)
    void pop_back() { count--; }

    // Look at the last item (the caller must make sure the array is not empty)
    T& back() { return items[count - 1]; }

    T& operator[](int i) { return items[i]; }
    const T& operator[](int i) const { return items[i]; }

    int size() const { return count; }
    bool empty() const { return count == 0; }
    void clear() { count = 0; }
};
