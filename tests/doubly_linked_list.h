// generate_songs.cpp
// Synthetic (nakli) songs ka dataset banata hai.
// Chalane ka tareeqa:
//   g++ -O2 -std=c++11 data_scripts/generate_songs.cpp -o generate_songs
//   ./generate_songs 100000 data/songs_100k.csv
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>
using namespace std;

int main(int argc, char* argv[]) {
    int n = 100000;                          // default: 1 lakh songs
    string out = "data/songs_100k.csv";
    if (argc > 1) n = atoi(argv[1]);
    if (argc > 2) out = argv[2];

    vector<string> genres = {"Pop", "Rock", "HipHop", "Jazz", "Classical",
                             "Electronic", "Folk", "Qawwali", "Country", "RnB"};
    vector<string> words = {"Midnight", "Dream", "Fire", "Ocean", "Lost", "Golden",
                            "Echo", "Silent", "Neon", "Wild", "Heart", "Road", "Sky",
                            "Shadow", "Light", "Storm", "River", "Dance", "Moon", "Story"};

    mt19937 rng(42);   // fixed seed: har baar same dataset banega

    ofstream f(out);
    if (!f.is_open()) {
        cerr << "File nahi khul saki: " << out << " (data folder maujood hai?)\n";
        return 1;
    }

    f << "id,title,artist,album,genre,duration\n";
    for (int i = 1; i <= n; i++) {
        // Title: 2 se 4 random lafz + id taake har title unique ho
        // (unique title se search ka result clear rehta hai)
        int numWords = 2 + rng() % 3;
        string title;
        for (int w = 0; w < numWords; w++) {
            title += words[rng() % words.size()] + " ";
        }
        { ostringstream num; num << i; title += num.str(); }   // number ko text banao

        f << i << ',' << title << ',' << "Artist_" << rng() % 2000 << ','
          << "Album_" << rng() % 5000 << ',' << genres[rng() % genres.size()]
          << ',' << (90 + rng() % 331) << '\n';
    }
    cout << n << " songs generate hue -> " << out << "\n";
    return 0;
}
