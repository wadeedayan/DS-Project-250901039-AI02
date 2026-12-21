// hash_bst_playlist.h
// DATA STRUCTURE 3 (Optimized): Hash Table + BST
//
// THREE things work together in this structure:
//   1) A doubly linked list of records -> keeps the playlist order (next/prev in O(1))
//   2) A hash table (song ID -> record) -> finds or deletes a song by ID in O(1) on average
//   3) A BST sorted by title           -> title search and prefix search
//
// Every song is stored only ONCE in memory (inside its Record). The hash table
// and the BST keep pointers to that record, not copies.
#pragma once
#include <random>
#include <utility>
#include "bst.h"
#include "grow_array.h"
#include "hash_table.h"
#include "playlist.h"
#include "random_util.h"

class HashBSTPlaylist : public Playlist {
private:
    // One song plus its playlist-order pointers
    struct Record {
        Song song;
        Record* prev;
        Record* next;
        Record(const Song& s) : song(s), prev(nullptr), next(nullptr) {}
    };

    Record* head;
    Record* tail;
    Record* cursor;
    int count;
    HashTable<Record*> index;   // song ID -> Record
    TitleBST titleTree;         // BST sorted by title

public:
    HashBSTPlaylist() : head(nullptr), tail(nullptr), cursor(nullptr), count(0) {}

    HashBSTPlaylist(const HashBSTPlaylist&) = delete;
    HashBSTPlaylist& operator=(const HashBSTPlaylist&) = delete;

    ~HashBSTPlaylist() {
        Record* cur = head;
        while (cur != nullptr) {
            Record* nxt = cur->next;
            delete cur;
            cur = nxt;
        }
    }

    // O(1) average (hash) + O(h) (BST). If the ID already exists, the song is not
    // added (song IDs must be unique).
    void add(const Song& s) override {
        if (index.find(s.id) != nullptr) return;

        Record* r = new Record(s);
        // Attach at the end of the playlist
        if (tail == nullptr) {
            head = tail = r;
        } else {
            tail->next = r;
            r->prev = tail;
            tail = r;
        }
        index.insert(r->song.id, r);   // add to the hash table
        titleTree.insert(&r->song);    // add to the BST (pointer to the song inside the record)
        count++;
    }

    // O(1) to find the record (hash) + O(1) to unlink it from the list + O(h) to remove it from the BST
    bool removeById(int id) override {
        Record** found = index.find(id);
        if (found == nullptr) return false;
        Record* r = *found;

        titleTree.remove(&r->song);   // FIRST remove from the BST (the record is still alive)
        index.remove(id);

        // If this song is playing, move the cursor to the previous record
        if (cursor == r) cursor = r->prev;

        // Unlink from the playlist order
        if (r->prev != nullptr) r->prev->next = r->next;
        else head = r->next;
        if (r->next != nullptr) r->next->prev = r->prev;
        else tail = r->prev;

        delete r;   // delete only AFTER it was removed from both the BST and the hash table
        count--;
        return true;
    }

    // O(1): works like the linked list (playlist order)
    const Song* next() override {
        if (head == nullptr) return nullptr;
        if (cursor == nullptr || cursor->next == nullptr) cursor = head;
        else cursor = cursor->next;
        return &cursor->song;
    }

    const Song* prev() override {
        if (head == nullptr) return nullptr;
        if (cursor == nullptr || cursor->prev == nullptr) cursor = tail;
        else cursor = cursor->prev;
        return &cursor->song;
    }

    // Title search uses the BST: O(h)
    const Song* searchByTitle(const std::string& title) const override {
        return titleTree.findTitle(title);
    }

    // Extra: search by ID using the hash table, O(1) on average
    const Song* searchById(int id) const {
        Record** found = index.find(id);
        if (found == nullptr) return nullptr;
        return &(*found)->song;
    }

    // Extra: prefix search (like autocomplete). The results come in sorted order and
    // are put into "out". Returns how many were found. Time: O(h + k)
    int searchPrefix(const std::string& prefix, int limit, GrowArray<const Song*>& out) const {
        return titleTree.findPrefix(prefix, limit, out);
    }

    // Shuffle only changes the playlist ORDER. The hash table and the BST do not
    // need to change, because they work by ID and title, not by playlist order.
    void shuffle(unsigned seed) override {
        if (count < 2) return;

        Record** nodes = new Record*[count];   // plain array of record pointers
        int k = 0;
        for (Record* cur = head; cur != nullptr; cur = cur->next) nodes[k++] = cur;

        std::mt19937 rng(seed);
        for (int i = count - 1; i > 0; i--) {
            int j = randomBelow(rng, i + 1);
            std::swap(nodes[i], nodes[j]);
        }
        for (int i = 0; i < count; i++) {
            nodes[i]->prev = (i == 0) ? nullptr : nodes[i - 1];
            nodes[i]->next = (i == count - 1) ? nullptr : nodes[i + 1];
        }
        head = nodes[0];
        tail = nodes[count - 1];
        delete[] nodes;
        cursor = nullptr;
    }

    int size() const override { return count; }
    std::string name() const override { return "HashTable+BST"; }

    // Statistics for the report
    int treeHeight() const { return titleTree.height(); }
    int longestHashChain() const { return index.longestChain(); }
    int hashBucketCount() const { return index.bucketTotal(); }
};
