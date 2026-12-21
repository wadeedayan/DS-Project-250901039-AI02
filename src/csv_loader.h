// csv_loader.h
// Reads songs from a CSV file.
// File format: id,title,artist,album,genre,duration
// Blank lines and broken rows (missing id or duration) are skipped. Windows line
// endings (\r\n) are handled too.
#pragma once
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include "song.h"

// maxRows = 0 means "load all rows". Otherwise only that many rows are loaded.
inline std::vector<Song> loadSongs(const std::string& path, int maxRows = 0) {
    std::vector<Song> songs;
    std::ifstream file(path.c_str());
    if (!file.is_open()) return songs;   // file not found: return an empty vector

    std::string line;
    std::getline(file, line);            // skip the first line (the header)

    while (std::getline(file, line)) {
        if (maxRows > 0 && (int)songs.size() >= maxRows) break;
        if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);   // Windows line ending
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

        if (idStr.empty() || durStr.empty()) continue;   // broken row: skip it

        s.id = std::atoi(idStr.c_str());   // atoi also works on old compilers
        s.duration = std::atoi(durStr.c_str());
        songs.push_back(s);
    }
    return songs;
}
