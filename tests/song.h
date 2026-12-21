// doubly_linked_list.h
// DATA STRUCTURE 2 (Intermediate): Doubly Linked List
// Har gaana ek "node" hai jis ke paas pichle (prev) aur agle (next) node
// ka pointer hota hai. Beech mein insert/delete ke liye shifting nahi
// karni padti, sirf pointers badalte hain.
#pragma once
#include <random>
#include <vector>
#include "playlist.h"

class DoublyLinkedList : public Playlist {
private:
    struct Node {
        Song song;
        Node* prev;
        Node* next;
        Node(const Song& s) : song(s), prev(nullptr), next(nullptr) {}
    };

    Node* head;     // pehla node
    Node* tail;     // aakhri node
    Node* cursor;   // abhi play hone wala node
    int count;

public:
    DoublyLinkedList() : head(nullptr), tail(nullptr), cursor(nullptr), count(0) {}

    DoublyLinkedList(const DoublyLinkedList&) = delete;
    DoublyLinkedList& operator=(const DoublyLinkedList&) = delete;

    // Saare nodes delete karo (memory leak se bachne ke liye)
    ~DoublyLinkedList() {
        Node* cur = head;
        while (cur != nullptr) {
            Node* nxt = cur->next;
            delete cur;
            cur = nxt;
        }
    }

    // O(1): tail pointer ki wajah se seedha end mein jodo
    void add(const Song& s) override {
        Node* n = new Node(s);
        if (tail == nullptr) {       // list khali thi
            head = tail = n;
        } else {
            tail->next = n;
            n->prev = tail;
            tail = n;
        }
        count++;
    }

    // O(n) dhoondne ke liye, phir O(1) mein pointers badal kar delete
    bool removeById(int id) override {
        Node* cur = head;
        while (cur != nullptr && cur->song.id != id) {
            cur = cur->next;
        }
        if (cur == nullptr) return false;

        // Agar yahi gaana play ho raha tha to cursor pichle node par le jao
        if (cursor == cur) cursor = cur->prev;

        // Aas paas ke nodes ko aapas mein jodo
        if (cur->prev != nullptr) cur->prev->next = cur->next;
        else head = cur->next;                 // pehla node delete hua

        if (cur->next != nullptr) cur->next->prev = cur->prev;
        else tail = cur->prev;                 // aakhri node delete hua

        delete cur;
        count--;
        return true;
    }

    // O(1): next pointer follow karo. End par pohanche to head par wapas
    const Song* next() override {
        if (head == nullptr) return nullptr;
        if (cursor == nullptr || cursor->next == nullptr) cursor = head;
        else cursor = cursor->next;
        return &cursor->song;
    }

    // O(1): prev pointer follow karo. Shuru par ho to tail par chale jao
    const Song* prev() override {
        if (head == nullptr) return nullptr;
        if (cursor == nullptr || cursor->prev == nullptr) cursor = tail;
        else cursor = cursor->prev;
        return &cursor->song;
    }

    // O(n): shuru se aakhir tak check karo
    const Song* searchByTitle(const std::string& title) const override {
        Node* cur = head;
        while (cur != nullptr) {
            if (cur->song.title == title) return &cur->song;
            cur = cur->next;
        }
        return nullptr;
    }

    // O(n): node pointers ka array banao, shuffle karo, phir dobara link karo
    void shuffle(unsigned seed) override {
        if (count < 2) return;

        std::vector<Node*> nodes;
        nodes.reserve(count);
        for (Node* cur = head; cur != nullptr; cur = cur->next) {
            nodes.push_back(cur);
        }

        std::mt19937 rng(seed);
        for (int i = count - 1; i > 0; i--) {
            int j = (int)(rng() % (i + 1));
            std::swap(nodes[i], nodes[j]);
        }

        // Naye order ke hisaab se pointers dobara set karo
        for (int i = 0; i < count; i++) {
            nodes[i]->prev = (i == 0) ? nullptr : nodes[i - 1];
            nodes[i]->next = (i == count - 1) ? nullptr : nodes[i + 1];
        }
        head = nodes[0];
        tail = nodes[count - 1];
        cursor = nullptr;   // shuffle ke baad shuru se
    }

    int size() const override { return count; }
    std::string name() const override { return "DoublyLinkedList"; }
};
