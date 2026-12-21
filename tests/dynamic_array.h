// csv_loader.h
// CSV file se songs padhta hai.
// Format: id,title,artist,album,genre,duration
#pragma once
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include "song.h"

// maxRows = 0 ka matlab saari rows. Warna sirf itni rows load hongi.
inline std::vector<Song> loadSongs(const std::string& path, int maxRows = 0) {
    std::vector<Song> songs;
    std::ifstream file(path);
    if (!file.is_open()) return songs;   // file nahi mili to khali vector

    std::string line;
    std::getline(file, line);            // pehli line (header) chhor do

    while (std::getline(file, line)) {
        if (maxRows > 0 && (int)songs.size() >= maxRows) break;
        if (line.empty()) continue;

        std::stringstream ss(line);
        std::string idStr, durStr;
        Song s;
        std::getline(ss, idStr, ',');
        std::getline(ss, s.title, ',');
        std::getline(ss, s.artist, ',');
        std::getline(ss, s.album, ',');
        std::getline(ss, s.genre, ',');
        std::getline(ss, durStr, ',');

        s.id = std::atoi(idStr.c_str());   // atoi: purane compilers par bhi chalta hai
        s.duration = std::atoi(durStr.c_str());
        songs.push_back(s);
    }
    return songs;
}
