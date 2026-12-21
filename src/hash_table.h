// hash_table.h
// Hash Table with separate chaining, written from scratch
// (no std::map or std::unordered_map is used).
//
// How it works:
//  - There is an array of "buckets". Each bucket holds a linked list (a chain).
//  - A hash function turns the key (song ID) into a number, and that number
//    chooses the bucket.
//  - If two keys land in the same bucket (a collision), both stay in that
//    bucket's chain. This method is called "separate chaining".
//  - When the load factor (count / buckets) becomes more than 0.75, we double
//    the number of buckets and place all keys again (rehash). This keeps the
//    chains short.
//
// Time: insert/find/remove are O(1) on average, O(n) in the worst case
// (when every key ends up in one bucket).
#pragma once

template <typename V>
class HashTable {
private:
    struct Node {
        int key;
        V value;
        Node* next;   // next node in the same chain
        Node(int k, const V& v) : key(k), value(v), next(nullptr) {}
    };

    Node** buckets;    // array of buckets (each element is the head of a chain)
    int bucketCount;   // always a power of two (so we can use & to get the index)
    int count;         // number of keys stored

    // Hash function: mixes the bits of the key well, so even keys like
    // 1, 2, 3, 4... spread evenly over the buckets.
    int indexFor(int key, int bucketTotal) const {
        unsigned x = (unsigned)key;
        x ^= x >> 16;
        x *= 0x45d9f3bu;
        x ^= x >> 16;
        x *= 0x45d9f3bu;
        x ^= x >> 16;
        return (int)(x & (unsigned)(bucketTotal - 1));
    }

    // Double the number of buckets and relink the old nodes into the new buckets
    void rehash() {
        int newTotal = bucketCount * 2;
        Node** fresh = new Node*[newTotal];
        for (int i = 0; i < newTotal; i++) fresh[i] = nullptr;

        for (int i = 0; i < bucketCount; i++) {
            Node* cur = buckets[i];
            while (cur != nullptr) {
                Node* nxt = cur->next;                 // remember the next node first
                int idx = indexFor(cur->key, newTotal);
                cur->next = fresh[idx];                // put it in front of the new chain
                fresh[idx] = cur;
                cur = nxt;
            }
        }
        delete[] buckets;
        buckets = fresh;
        bucketCount = newTotal;
    }

public:
    HashTable() : buckets(nullptr), bucketCount(16), count(0) {
        buckets = new Node*[bucketCount];
        for (int i = 0; i < bucketCount; i++) buckets[i] = nullptr;
    }

    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    ~HashTable() {
        for (int i = 0; i < bucketCount; i++) {
            Node* cur = buckets[i];
            while (cur != nullptr) {
                Node* nxt = cur->next;
                delete cur;
                cur = nxt;
            }
        }
        delete[] buckets;
    }

    // Insert a (key, value) pair. If the key already exists, return false
    // and change nothing.
    bool insert(int key, const V& value) {
        if (find(key) != nullptr) return false;

        if (count + 1 > bucketCount * 3 / 4) rehash();   // keep load factor <= 0.75

        int idx = indexFor(key, bucketCount);
        Node* n = new Node(key, value);
        n->next = buckets[idx];     // add at the front of the chain (O(1))
        buckets[idx] = n;
        count++;
        return true;
    }

    // Look up a key. Returns a pointer to the stored value, or nullptr if missing.
    V* find(int key) const {
        Node* cur = buckets[indexFor(key, bucketCount)];
        while (cur != nullptr) {
            if (cur->key == key) return &cur->value;
            cur = cur->next;
        }
        return nullptr;
    }

    // Delete a key. Returns true if the key was found.
    bool remove(int key) {
        int idx = indexFor(key, bucketCount);
        Node* cur = buckets[idx];
        Node* before = nullptr;   // the node just before cur
        while (cur != nullptr && cur->key != key) {
            before = cur;
            cur = cur->next;
        }
        if (cur == nullptr) return false;

        if (before == nullptr) buckets[idx] = cur->next;   // it was the first node of the chain
        else before->next = cur->next;
        delete cur;
        count--;
        return true;
    }

    int size() const { return count; }
    int bucketTotal() const { return bucketCount; }

    // Length of the longest chain (used for the collision analysis in the report)
    int longestChain() const {
        int best = 0;
        for (int i = 0; i < bucketCount; i++) {
            int len = 0;
            for (Node* cur = buckets[i]; cur != nullptr; cur = cur->next) len++;
            if (len > best) best = len;
        }
        return best;
    }
};
