// test_dataset.cpp
// Checks the generated dataset data/songs_100k.csv (made by data_scripts/generate_songs.cpp):
// size, ids, unique titles, filled fields and the artists that must be in it.
// Run alone:  g++ -std=c++11 -Wall -Wextra -Isrc tests/test_dataset.cpp -o test_dataset.exe
//             .\test_dataset.exe
// If the file is missing, run first:  .\generate_songs.exe 100000 data/songs_100k.csv
#include <map>
#include <set>
#include "test_utils.h"
#include "../src/csv_loader.h"
using namespace testutil;

int runDatasetTests() {
    Suite suite("Dataset (data/songs_100k.csv from data_scripts/generate_songs.cpp)");

    std::vector<Song> songs = loadSongs("data/songs_100k.csv");
    if (songs.empty()) {
        std::cout << "  data/songs_100k.csv not found. Run:  .\\generate_songs.exe 100000 data/songs_100k.csv\n";
        check(false, "the dataset file must exist");
        return suite.finish();
    }

    suite.step("size");
    check(songs.size() == 100000, "the dataset has exactly 100000 songs (the rules ask for at least 50000)");

    suite.step("ids and titles");
    bool idsOk = true, titlesEndWithId = true, fieldsOk = true, durationsOk = true;
    std::set<std::string> titles;
    for (size_t i = 0; i < songs.size(); i++) {
        const Song& s = songs[i];
        if (s.id != (int)i + 1) idsOk = false;
        if (s.title.size() < 3 || s.title.compare(s.title.size() - toText(s.id).size() - 1, std::string::npos, "#" + toText(s.id)) != 0)
            titlesEndWithId = false;
        if (s.title.empty() || s.artist.empty() || s.album.empty() || s.genre.empty()) fieldsOk = false;
        if (s.duration < 100 || s.duration > 1000) durationsOk = false;
        titles.insert(s.title);
    }
    check(idsOk, "ids are 1, 2, 3, ... 100000 in order");
    check(titles.size() == songs.size(), "all titles are unique");
    check(titlesEndWithId, "every title ends with #<id>");
    check(fieldsOk, "no field is empty");
    check(durationsOk, "all durations are between 100 and 1000 seconds");

    suite.step("artists");
    std::map<std::string, int> perArtist;
    for (size_t i = 0; i < songs.size(); i++) perArtist[songs[i].artist]++;
    std::cout << "    " << perArtist.size() << " different artists\n";
    check(perArtist.size() >= 15, "at least 15 different artists");
    const char* required[5] = {"Ustad Ghulam Ali", "Jagjit Singh", "Kishore Kumar",
                               "Nusrat Fateh Ali Khan", "Lata Mangeshkar"};
    for (int k = 0; k < 5; k++) {
        check(perArtist[required[k]] >= 3000, std::string(required[k]) + " has at least 3000 songs in the dataset");
    }

    suite.step("genres");
    std::map<std::string, int> perGenre;
    for (size_t i = 0; i < songs.size(); i++) perGenre[songs[i].genre]++;
    check(perGenre["Ghazal"] > 0 && perGenre["Qawwali"] > 0 && perGenre["Bollywood"] > 0, "Ghazal, Qawwali and Bollywood are present");

    suite.step("the sample file matches the start of the big file");
    std::vector<Song> sample = loadSongs("data/sample_songs.csv");
    bool same = sample.size() == 100;
    for (size_t i = 0; i < sample.size() && i < songs.size(); i++) {
        if (sample[i].id != songs[i].id || sample[i].title != songs[i].title ||
            sample[i].artist != songs[i].artist || sample[i].duration != songs[i].duration) same = false;
    }
    check(same, "data/sample_songs.csv is the same as the first 100 rows of the big dataset");

    return suite.finish();
}

#ifndef TEST_ALL
int main() { return runDatasetTests() == 0 ? 0 : 1; }
#endif
