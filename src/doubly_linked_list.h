// doubly_linked_list.h
// DATA STRUCTURE 2 (Intermediate): Doubly Linked List
// Every song is a "node". Each node keeps a pointer to the previous node (prev)
// and the next node (next). To insert or delete in the middle we do not need
// to shift anything, we only change pointers.
#pragma once
#include <random>
#include <utility>
#include "playlist.h"
#include "random_util.h"

class DoublyLinkedList : public Playlist {
private:
    struct Node {
        Song song;
        Node* prev;
        Node* next;
        Node(const Song& s) : song(s), prev(nullptr), next(nullptr) {}
    };

    Node* head;     // first node
    Node* tail;     // last node
    Node* cursor;   // node that is playing now (nullptr = none yet)
    int count;

public:
    DoublyLinkedList() : head(nullptr), tail(nullptr), cursor(nullptr), count(0) {}

    DoublyLinkedList(const DoublyLinkedList&) = delete;
    DoublyLinkedList& operator=(const DoublyLinkedList&) = delete;

    // Delete every node (avoids a memory leak)
    ~DoublyLinkedList() {
        Node* cur = head;
        while (cur != nullptr) {
            Node* nxt = cur->next;
            delete cur;
            cur = nxt;
        }
    }

    // O(1): the tail pointer lets us attach the new node directly at the end
    void add(const Song& s) override {
        Node* n = new Node(s);
        if (tail == nullptr) {       // the list was empty
            head = tail = n;
        } else {
            tail->next = n;
            n->prev = tail;
            tail = n;
        }
        count++;
    }

    // O(n) to find the node, then O(1) to unlink it by changing pointers
    bool removeById(int id) override {
        Node* cur = head;
        while (cur != nullptr && cur->song.id != id) {
            cur = cur->next;
        }
        if (cur == nullptr) return false;

        // If this song is playing, move the cursor back to the previous node
        if (cursor == cur) cursor = cur->prev;

        // Connect the neighbours to each other
        if (cur->prev != nullptr) cur->prev->next = cur->next;
        else head = cur->next;                 // the first node was removed

        if (cur->next != nullptr) cur->next->prev = cur->prev;
        else tail = cur->prev;                 // the last node was removed

        delete cur;
        count--;
        return true;
    }

    // O(1): follow the next pointer. After the last node, go back to the head.
    const Song* next() override {
        if (head == nullptr) return nullptr;
        if (cursor == nullptr || cursor->next == nullptr) cursor = head;
        else cursor = cursor->next;
        return &cursor->song;
    }

    // O(1): follow the prev pointer. Before the first node, go to the tail.
    const Song* prev() override {
        if (head == nullptr) return nullptr;
        if (cursor == nullptr || cursor->prev == nullptr) cursor = tail;
        else cursor = cursor->prev;
        return &cursor->song;
    }

    // O(n): walk from the head to the tail and compare titles
    const Song* searchByTitle(const std::string& title) const override {
        Node* cur = head;
        while (cur != nullptr) {
            if (cur->song.title == title) return &cur->song;
            cur = cur->next;
        }
        return nullptr;
    }

    // O(n): copy the node pointers into an array, shuffle the array,
    // then link the nodes again in the new order
    void shuffle(unsigned seed) override {
        if (count < 2) return;

        Node** nodes = new Node*[count];   // plain array of node pointers
        int k = 0;
        for (Node* cur = head; cur != nullptr; cur = cur->next) {
            nodes[k++] = cur;
        }

        std::mt19937 rng(seed);
        for (int i = count - 1; i > 0; i--) {
            int j = randomBelow(rng, i + 1);
            std::swap(nodes[i], nodes[j]);
        }

        // Set the prev/next pointers again according to the new order
        for (int i = 0; i < count; i++) {
            nodes[i]->prev = (i == 0) ? nullptr : nodes[i - 1];
            nodes[i]->next = (i == count - 1) ? nullptr : nodes[i + 1];
        }
        head = nodes[0];
        tail = nodes[count - 1];
        cursor = nullptr;   // after a shuffle, start again from the beginning
        delete[] nodes;
    }

    int size() const override { return count; }
    std::string name() const override { return "DoublyLinkedList"; }
};
