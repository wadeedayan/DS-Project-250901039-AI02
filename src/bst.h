// bst.h
// Binary Search Tree (BST), sorted by song title, written from scratch.
//
// Each node stores only a pointer to a Song (the real song data lives elsewhere).
// The key is (title, id). The ID is added so that two songs with the same title
// still get their own place in the tree.
//
// Rule: every key in the left subtree is smaller, every key in the right subtree is bigger.
// Time: insert/search/delete are O(log n) on average, O(n) in the worst case
//       (when the data arrives already sorted, the tree becomes a straight line).
//
// All functions use loops (no recursion), so even a tree that is 100,000 levels
// deep cannot crash the program with a stack overflow. Where a stack is needed,
// our own GrowArray is used (no standard containers in the core logic).
#pragma once
#include <string>
#include "grow_array.h"
#include "song.h"

class TitleBST {
private:
    struct Node {
        const Song* song;
        Node* left;
        Node* right;
        Node(const Song* s) : song(s), left(nullptr), right(nullptr) {}
    };

    Node* root;
    int count;

    // Compare two songs by key: -1 (a is smaller), 0 (equal), +1 (a is bigger)
    static int compare(const Song& a, const Song& b) {
        int c = a.title.compare(b.title);
        if (c < 0) return -1;
        if (c > 0) return 1;
        if (a.id < b.id) return -1;
        if (a.id > b.id) return 1;
        return 0;
    }

    // Helper for prefix search: start at "cur" and walk down to the left,
    // pushing only nodes whose title is >= prefix onto the stack
    void pushLeftPath(Node* cur, const std::string& prefix, GrowArray<Node*>& st) const {
        while (cur != nullptr) {
            if (cur->song->title >= prefix) {
                st.push_back(cur);
                cur = cur->left;
            } else {
                cur = cur->right;   // this node and its left side are smaller than the prefix, skip them
            }
        }
    }

public:
    TitleBST() : root(nullptr), count(0) {}

    TitleBST(const TitleBST&) = delete;
    TitleBST& operator=(const TitleBST&) = delete;

    // Delete all nodes (with a loop, not recursion)
    ~TitleBST() {
        GrowArray<Node*> st;
        if (root != nullptr) st.push_back(root);
        while (!st.empty()) {
            Node* n = st.back();
            st.pop_back();
            if (n->left != nullptr) st.push_back(n->left);
            if (n->right != nullptr) st.push_back(n->right);
            delete n;
        }
    }

    // Insert a song: start at the root and go down. Smaller goes left, bigger goes right.
    void insert(const Song* s) {
        Node* n = new Node(s);
        count++;
        if (root == nullptr) { root = n; return; }

        Node* cur = root;
        while (true) {
            if (compare(*s, *cur->song) < 0) {
                if (cur->left == nullptr) { cur->left = n; return; }
                cur = cur->left;
            } else {
                if (cur->right == nullptr) { cur->right = n; return; }
                cur = cur->right;
            }
        }
    }

    // Remove a song (found by its title + id). Returns true if it was found.
    // There are three cases:
    //   1) no children (leaf)   -> just remove it
    //   2) one child            -> put the child in its place
    //   3) two children         -> take the smallest node of the right subtree
    //                              (the successor) and put it in this node's place
    bool remove(const Song* s) {
        Node* parent = nullptr;
        Node* cur = root;
        while (cur != nullptr) {
            int c = compare(*s, *cur->song);
            if (c == 0) break;
            parent = cur;
            cur = (c < 0) ? cur->left : cur->right;
        }
        if (cur == nullptr) return false;

        if (cur->left != nullptr && cur->right != nullptr) {
            // Case 3: find the successor (go right once, then always left)
            Node* succParent = cur;
            Node* succ = cur->right;
            while (succ->left != nullptr) {
                succParent = succ;
                succ = succ->left;
            }
            cur->song = succ->song;               // move the successor's song into this node
            if (succParent == cur) succParent->right = succ->right;
            else succParent->left = succ->right;
            delete succ;                          // delete the successor's old node
        } else {
            // Case 1 and 2
            Node* child = (cur->left != nullptr) ? cur->left : cur->right;
            if (parent == nullptr) root = child;
            else if (parent->left == cur) parent->left = child;
            else parent->right = child;
            delete cur;
        }
        count--;
        return true;
    }

    // Find a song by title. Returns a pointer to the Song, or nullptr if not found.
    const Song* findTitle(const std::string& title) const {
        Node* cur = root;
        while (cur != nullptr) {
            int c = title.compare(cur->song->title);
            if (c == 0) return cur->song;
            cur = (c < 0) ? cur->left : cur->right;
        }
        return nullptr;
    }

    // Prefix search: finds the songs whose title starts with the prefix (in sorted
    // order), at most "limit" songs. The results are put into "out" (its old content
    // is cleared). Returns the number of results found.
    // Time: O(h + k), where h = height and k = number of results.
    int findPrefix(const std::string& prefix, int limit, GrowArray<const Song*>& out) const {
        out.clear();
        GrowArray<Node*> st;
        pushLeftPath(root, prefix, st);

        while (!st.empty() && out.size() < limit) {
            Node* n = st.back();
            st.pop_back();
            // In sorted order, once a title does not start with the prefix, no later title will
            if (n->song->title.compare(0, prefix.size(), prefix) != 0) break;
            out.push_back(n->song);
            pushLeftPath(n->right, prefix, st);
        }
        return out.size();
    }

    // Height of the tree (number of levels). Used in the report to show the worst case.
    // Loop-based depth-first walk: every stack entry remembers the depth of its node.
    int height() const {
        if (root == nullptr) return 0;
        GrowArray<Node*> nodes;
        GrowArray<int> depths;
        nodes.push_back(root);
        depths.push_back(1);
        int best = 0;
        while (!nodes.empty()) {
            Node* n = nodes.back();
            int d = depths.back();
            nodes.pop_back();
            depths.pop_back();
            if (d > best) best = d;
            if (n->left != nullptr) { nodes.push_back(n->left); depths.push_back(d + 1); }
            if (n->right != nullptr) { nodes.push_back(n->right); depths.push_back(d + 1); }
        }
        return best;
    }

    int size() const { return count; }
};
