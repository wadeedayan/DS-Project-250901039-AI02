// test_utils.h
// A tiny test helper shared by all test files (we do not use any test library).
//
//   check(condition, "message")  counts a pass or prints a FAIL line
//   Suite                        prints a heading and the pass/fail numbers of one test file
//   makeSong / numberedTitle     build test songs
//   traversalConsistent          checks that next() and prev() walk the playlist correctly
#pragma once
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "../src/playlist.h"
#include "../src/song.h"

namespace testutil {

inline int& passedRef() { static int v = 0; return v; }
inline int& failedRef() { static int v = 0; return v; }

inline void check(bool condition, const std::string& message) {
    if (condition) {
        passedRef()++;
    } else {
        failedRef()++;
        std::cout << "  FAIL: " << message << "\n";
    }
}

inline std::string toText(int value) {
    std::ostringstream o;
    o << value;
    return o.str();
}

inline Song makeSong(int id, const std::string& title) {
    Song s;
    s.id = id;
    s.title = title;
    s.artist = "Artist";
    s.album = "Album";
    s.genre = "Pop";
    s.duration = 100;
    return s;
}

// A song whose title is "Song <id>"
inline Song makeSong(int id) { return makeSong(id, "Song " + toText(id)); }

// "T 000042": the zero padding keeps the titles in sorted order
inline std::string numberedTitle(const std::string& base, int n) {
    std::ostringstream o;
    o << base << " " << std::setw(6) << std::setfill('0') << n;
    return o.str();
}

// Heading and result numbers of one test file
class Suite {
private:
    std::string suiteName;
    int passedBefore;
    int failedBefore;
public:
    explicit Suite(const std::string& title)
        : suiteName(title), passedBefore(passedRef()), failedBefore(failedRef()) {
        std::cout << "\n=== " << suiteName << " ===\n";
    }
    void step(const std::string& what) { std::cout << "  " << what << " ...\n"; }
    // Prints the result and returns the number of failed checks
    int finish() {
        int passed = passedRef() - passedBefore;
        int failed = failedRef() - failedBefore;
        std::cout << "  Result: " << passed << " passed, " << failed << " failed\n";
        return failed;
    }
};

// The ids of all songs in playlist order (the playlist must be "fresh": no song played yet)
inline std::vector<int> playlistOrder(Playlist& p) {
    std::vector<int> ids;
    int n = p.size();
    for (int i = 0; i < n; i++) ids.push_back(p.next()->id);
    return ids;
}

// Walks through a playlist with next() and prev() and checks that both directions give the same
// songs. The playlist must be "fresh" (no song has been played yet, or it was just shuffled).
inline bool traversalConsistent(Playlist& p) {
    int n = p.size();
    if (n == 0) return p.next() == nullptr && p.prev() == nullptr;

    std::vector<int> forward;
    for (int i = 0; i < n; i++) {
        const Song* s = p.next();
        if (s == nullptr) return false;
        forward.push_back(s->id);
    }
    for (int i = n - 2; i >= 0; i--) {               // walk back to the first song
        const Song* s = p.prev();
        if (s == nullptr || s->id != forward[i]) return false;
    }
    const Song* wrapBack = p.prev();                  // before the first song: the last song
    if (wrapBack == nullptr || wrapBack->id != forward[n - 1]) return false;
    const Song* wrapForward = p.next();               // after the last song: the first song
    return wrapForward != nullptr && wrapForward->id == forward[0];
}

}  // namespace testutil
