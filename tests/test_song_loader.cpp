// test_song_loader.cpp
// Tests src/song.h and src/csv_loader.h.
// Run alone:  g++ -std=c++11 -Wall -Wextra -Isrc tests/test_song_loader.cpp -o test_song_loader.exe
//             .\test_song_loader.exe
#include <cstdio>
#include <fstream>
#include "test_utils.h"
#include "../src/csv_loader.h"
using namespace testutil;

namespace {
const char* TEMP_FILE = "tests_temp_songs.csv";   // created in the current folder and deleted at the end

void writeTemp(const std::string& content) {
    std::ofstream f(TEMP_FILE, std::ios::binary);
    f << content;
}
}  // namespace

int runSongLoaderTests() {
    Suite suite("Song and CSV loader (src/song.h, src/csv_loader.h)");

    suite.step("Song default values");
    Song s;
    check(s.id == 0 && s.duration == 0, "default numbers are 0");
    check(s.title.empty() && s.artist.empty() && s.album.empty() && s.genre.empty(),
          "default texts are empty");

    suite.step("missing file");
    check(loadSongs("this_file_does_not_exist.csv").empty(), "a missing file gives an empty vector");

    suite.step("normal file");
    writeTemp("id,title,artist,album,genre,duration\n"
              "1,Song A,Artist A,Album A,Ghazal,200\n"
              "2,Song B,Artist B,Album B,Qawwali,300\n"
              "3,Song C,Artist C,Album C,Pop,150\n");
    std::vector<Song> songs = loadSongs(TEMP_FILE);
    check(songs.size() == 3, "3 rows are loaded (the header line is skipped)");
    if (songs.size() == 3) {
        check(songs[0].id == 1 && songs[0].title == "Song A" && songs[0].artist == "Artist A" &&
              songs[0].album == "Album A" && songs[0].genre == "Ghazal" && songs[0].duration == 200,
              "all fields of row 1 are read correctly");
        check(songs[2].id == 3 && songs[2].duration == 150, "the last row is read correctly");
    }

    suite.step("maxRows limit");
    check(loadSongs(TEMP_FILE, 2).size() == 2, "maxRows = 2 loads 2 rows");
    check(loadSongs(TEMP_FILE, 0).size() == 3, "maxRows = 0 loads all rows");
    check(loadSongs(TEMP_FILE, 100).size() == 3, "maxRows bigger than the file loads all rows");

    suite.step("blank lines and Windows line endings");
    writeTemp("id,title,artist,album,genre,duration\r\n"
              "1,Song A,Artist A,Album A,Ghazal,200\r\n"
              "\r\n"
              "\n"
              "2,Song B,Artist B,Album B,Qawwali,300\r\n");
    songs = loadSongs(TEMP_FILE);
    check(songs.size() == 2, "blank lines are skipped");
    check(songs.size() == 2 && songs[1].id == 2 && songs[1].duration == 300,
          "numbers are read correctly with \\r\\n line endings");

    suite.step("broken rows");
    writeTemp("id,title,artist,album,genre,duration\n"
              "1,Song A,Artist A,Album A,Ghazal,200\n"
              "just some text\n"
              ",No Id,Artist,Album,Pop,100\n"
              "2,Song B,Artist B,Album B,Qawwali,300\n");
    songs = loadSongs(TEMP_FILE);
    check(songs.size() == 2, "broken rows are skipped");
    check(songs.size() == 2 && songs[0].id == 1 && songs[1].id == 2, "the good rows are kept in order");

    suite.step("empty file and header-only file");
    writeTemp("");
    check(loadSongs(TEMP_FILE).empty(), "an empty file gives no songs");
    writeTemp("id,title,artist,album,genre,duration\n");
    check(loadSongs(TEMP_FILE).empty(), "a header-only file gives no songs");

    std::remove(TEMP_FILE);

    suite.step("data/sample_songs.csv (100 rows)");
    songs = loadSongs("data/sample_songs.csv");
    if (songs.empty()) {
        std::cout << "  (data/sample_songs.csv not found: run the tests from the project root folder)\n";
        check(false, "data/sample_songs.csv should exist");
    } else {
        check(songs.size() == 100, "the sample file has 100 songs");
        bool idsInOrder = true, fieldsFilled = true;
        for (size_t i = 0; i < songs.size(); i++) {
            if (songs[i].id != (int)i + 1) idsInOrder = false;
            if (songs[i].title.empty() || songs[i].artist.empty() || songs[i].album.empty() ||
                songs[i].genre.empty() || songs[i].duration <= 0) fieldsFilled = false;
        }
        check(idsInOrder, "ids are 1, 2, 3, ... in order");
        check(fieldsFilled, "every field of every song is filled");
    }

    return suite.finish();
}

#ifndef TEST_ALL
int main() { return runSongLoaderTests() == 0 ? 0 : 1; }
#endif
