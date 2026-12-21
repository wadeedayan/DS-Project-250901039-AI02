// song.h
// Ek gaane (song) ka record. Teeno data structures yahi Song store karte hain.
#pragma once
#include <string>

struct Song {
    int id = 0;            // unique song ID
    std::string title;     // gaane ka naam
    std::string artist;    // artist ka naam
    std::string album;     // album ka naam
    std::string genre;     // Pop, Rock, etc.
    int duration = 0;      // seconds mein
};
