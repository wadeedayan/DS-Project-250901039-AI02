// song.h
// One song record. All three data structures store this same Song struct.
#pragma once
#include <string>

struct Song {
    int id = 0;            // unique song ID
    std::string title;     // song title
    std::string artist;    // artist name
    std::string album;     // album name
    std::string genre;     // Ghazal, Qawwali, Bollywood, etc.
    int duration = 0;      // length in seconds
};
