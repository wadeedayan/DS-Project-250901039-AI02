// play_queue.h - "Up Next" FIFO queue as a linked list, written from scratch. push/pop are O(1).
#pragma once
#include "../src/song.h"

class PlayQueue {
    struct Node { Song song; Node* next; };
    Node* head; Node* tail; int count;
public:
    PlayQueue() : head(0), tail(0), count(0) {}
    PlayQueue(const PlayQueue&) = delete;
    PlayQueue& operator=(const PlayQueue&) = delete;
    ~PlayQueue() { clear(); }
    void push(const Song& s) {
        Node* n = new Node(); n->song = s; n->next = 0;
        if (tail) tail->next = n; else head = n;
        tail = n; count++;
    }
    // Caller must check empty() before front() or pop()
    const Song& front() const { return head->song; }
    Song pop() {
        Node* n = head; Song s = n->song;
        head = n->next; if (!head) tail = 0;
        delete n; count--;
        return s;
    }
    void clear() { while (head) pop(); }
    bool empty() const { return head == 0; }
    int size() const { return count; }
};
