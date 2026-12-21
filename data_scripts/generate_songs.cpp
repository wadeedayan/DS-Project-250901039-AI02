// generate_songs.cpp
// Generates the song dataset (up to 100,000 records).
//
// HOW THE DATASET IS BUILT (this must be disclosed in the report):
//  - The table below contains REAL artist names and the names of their famous
//    songs and ghazals (Ghulam Ali, Jagjit Singh, Kishore Kumar, Nusrat Fateh
//    Ali Khan, Lata Mangeshkar, Mehdi Hassan, and others).
//  - To reach 100,000 records, every record picks one song from the table and
//    gives it an "edition" (Live, Remastered, Acoustic...). This makes every
//    title unique: "<song> (<edition>) #<id>".
//  - Album and duration are RANDOM (synthetic), not real data.
//
// How to run:
//   g++ -O2 -std=c++11 data_scripts/generate_songs.cpp -o generate_songs.exe
//   .\generate_songs.exe 100000 data/songs_100k.csv
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>
using namespace std;

struct Entry {
    const char* artist;
    const char* title;
    const char* genre;
};

// NOTE: there must be no comma (,) in any text, otherwise the CSV columns break.
static const Entry ENTRIES[] = {
    // ---- Ustad Ghulam Ali ----
    {"Ustad Ghulam Ali", "Chupke Chupke Raat Din", "Ghazal"},
    {"Ustad Ghulam Ali", "Hungama Hai Kyun Barpa", "Ghazal"},
    {"Ustad Ghulam Ali", "Kal Chaudhvin Ki Raat Thi", "Ghazal"},
    {"Ustad Ghulam Ali", "Dil Mein Ek Lehar Si Uthi Hai", "Ghazal"},
    {"Ustad Ghulam Ali", "Yeh Dil Yeh Pagal Dil Mera", "Ghazal"},
    {"Ustad Ghulam Ali", "Apni Dhun Mein Rehta Hoon", "Ghazal"},
    {"Ustad Ghulam Ali", "Hum Ko Kis Ke Gham Ne Mara", "Ghazal"},
    {"Ustad Ghulam Ali", "Chamakte Chand Ko Toota Hua Tara", "Ghazal"},
    // ---- Jagjit Singh ----
    {"Jagjit Singh", "Hoshwalon Ko Khabar Kya", "Ghazal"},
    {"Jagjit Singh", "Tum Itna Jo Muskura Rahe Ho", "Ghazal"},
    {"Jagjit Singh", "Chitthi Na Koi Sandesh", "Ghazal"},
    {"Jagjit Singh", "Woh Kagaz Ki Kashti", "Ghazal"},
    {"Jagjit Singh", "Hothon Se Chhu Lo Tum", "Ghazal"},
    {"Jagjit Singh", "Tumko Dekha To Yeh Khayal Aaya", "Ghazal"},
    {"Jagjit Singh", "Jhuki Jhuki Si Nazar", "Ghazal"},
    {"Jagjit Singh", "Koi Fariyad", "Ghazal"},
    {"Jagjit Singh", "Sarakti Jaye Hai Rukh Se Naqab", "Ghazal"},
    // ---- Kishore Kumar ----
    {"Kishore Kumar", "Roop Tera Mastana", "Bollywood"},
    {"Kishore Kumar", "Mere Sapnon Ki Rani", "Bollywood"},
    {"Kishore Kumar", "Zindagi Ke Safar Mein", "Bollywood"},
    {"Kishore Kumar", "Chala Jata Hoon", "Bollywood"},
    {"Kishore Kumar", "Pal Pal Dil Ke Paas", "Bollywood"},
    {"Kishore Kumar", "Mere Naina Sawan Bhadon", "Bollywood"},
    {"Kishore Kumar", "Yeh Shaam Mastani", "Bollywood"},
    {"Kishore Kumar", "Ek Ladki Bheegi Bhagi Si", "Bollywood"},
    {"Kishore Kumar", "Khaike Paan Banaras Wala", "Bollywood"},
    {"Kishore Kumar", "Kuch Toh Log Kahenge", "Bollywood"},
    // ---- Nusrat Fateh Ali Khan ----
    {"Nusrat Fateh Ali Khan", "Mere Rashke Qamar", "Qawwali"},
    {"Nusrat Fateh Ali Khan", "Tumhein Dillagi Bhool Jani Padegi", "Qawwali"},
    {"Nusrat Fateh Ali Khan", "Afreen Afreen", "Qawwali"},
    {"Nusrat Fateh Ali Khan", "Allah Hu Allah Hu", "Qawwali"},
    {"Nusrat Fateh Ali Khan", "Dam Mast Qalandar", "Qawwali"},
    {"Nusrat Fateh Ali Khan", "Yeh Jo Halka Halka Suroor Hai", "Qawwali"},
    {"Nusrat Fateh Ali Khan", "Kinna Sohna", "Qawwali"},
    {"Nusrat Fateh Ali Khan", "Sanson Ki Mala Pe", "Qawwali"},
    {"Nusrat Fateh Ali Khan", "Kali Kali Zulfon Ke Phande", "Qawwali"},
    {"Nusrat Fateh Ali Khan", "Mustt Mustt", "Qawwali"},
    // ---- Lata Mangeshkar ----
    {"Lata Mangeshkar", "Lag Ja Gale", "Bollywood"},
    {"Lata Mangeshkar", "Ajeeb Dastan Hai Yeh", "Bollywood"},
    {"Lata Mangeshkar", "Pyar Kiya To Darna Kya", "Bollywood"},
    {"Lata Mangeshkar", "Aayega Aanewala", "Bollywood"},
    {"Lata Mangeshkar", "Ae Mere Watan Ke Logon", "Patriotic"},
    {"Lata Mangeshkar", "Naina Barse", "Bollywood"},
    {"Lata Mangeshkar", "Allah Tero Naam", "Bhajan"},
    {"Lata Mangeshkar", "Yeh Zindagi Usi Ki Hai", "Bollywood"},
    {"Lata Mangeshkar", "Jyoti Kalash Chhalke", "Classical"},
    // ---- Mehdi Hassan ----
    {"Mehdi Hassan", "Zindagi Mein To Sabhi Pyar Kiya Karte Hain", "Ghazal"},
    {"Mehdi Hassan", "Ranjish Hi Sahi", "Ghazal"},
    {"Mehdi Hassan", "Gulon Mein Rang Bhare", "Ghazal"},
    {"Mehdi Hassan", "Mujhe Tum Nazar Se Gira To Rahe Ho", "Ghazal"},
    {"Mehdi Hassan", "Patta Patta Boota Boota", "Ghazal"},
    {"Mehdi Hassan", "Mohabbat Karne Wale Kam Na Honge", "Ghazal"},
    {"Mehdi Hassan", "Rafta Rafta Woh Meri Hasti Ka Saman Ho Gaye", "Ghazal"},
    // ---- Mohammed Rafi ----
    {"Mohammed Rafi", "Chaudhvin Ka Chand Ho", "Bollywood"},
    {"Mohammed Rafi", "Baharon Phool Barsao", "Bollywood"},
    {"Mohammed Rafi", "Din Dhal Jaye Hai Raat Na Jaye", "Bollywood"},
    {"Mohammed Rafi", "Chhu Lene Do Nazuk Hothon Ko", "Bollywood"},
    {"Mohammed Rafi", "Kya Hua Tera Wada", "Bollywood"},
    {"Mohammed Rafi", "Yeh Duniya Yeh Mehfil", "Bollywood"},
    {"Mohammed Rafi", "Aaj Mausam Bada Beimaan Hai", "Bollywood"},
    {"Mohammed Rafi", "Pukarta Chala Hoon Main", "Bollywood"},
    {"Mohammed Rafi", "Madhuban Mein Radhika Naache Re", "Classical"},
    // ---- Asha Bhosle ----
    {"Asha Bhosle", "Dum Maro Dum", "Bollywood"},
    {"Asha Bhosle", "In Aankhon Ki Masti", "Bollywood"},
    {"Asha Bhosle", "Piya Tu Ab To Aaja", "Bollywood"},
    {"Asha Bhosle", "Aaiye Meherbaan", "Bollywood"},
    {"Asha Bhosle", "Yeh Mera Dil Pyar Ka Diwana", "Bollywood"},
    {"Asha Bhosle", "Dil Cheez Kya Hai", "Ghazal"},
    {"Asha Bhosle", "Mera Kuch Saaman", "Bollywood"},
    // ---- Noor Jehan ----
    {"Noor Jehan", "Awaz De Kahan Hai", "Classic"},
    {"Noor Jehan", "Jawan Hai Mohabbat", "Classic"},
    {"Noor Jehan", "Chandni Raatein", "Classic"},
    {"Noor Jehan", "Mujh Se Pehli Si Mohabbat", "Classic"},
    // ---- Abida Parveen ----
    {"Abida Parveen", "Yaar Ko Hum Ne", "Sufi"},
    {"Abida Parveen", "Tere Ishq Nachaya", "Sufi"},
    {"Abida Parveen", "Jab Se Tune Mujhe Deewana Bana Rakha Hai", "Sufi"},
    {"Abida Parveen", "Dam Mast Qalandar", "Sufi"},
    // ---- Rahat Fateh Ali Khan ----
    {"Rahat Fateh Ali Khan", "Zaroori Tha", "Sufi"},
    {"Rahat Fateh Ali Khan", "Tere Mast Mast Do Nain", "Bollywood"},
    {"Rahat Fateh Ali Khan", "Teri Ore", "Bollywood"},
    {"Rahat Fateh Ali Khan", "O Re Piya", "Bollywood"},
    {"Rahat Fateh Ali Khan", "Jag Ghoomeya", "Bollywood"},
    {"Rahat Fateh Ali Khan", "Mann Ki Lagan", "Sufi"},
    // ---- Farida Khanum ----
    {"Farida Khanum", "Aaj Jaane Ki Zid Na Karo", "Ghazal"},
    {"Farida Khanum", "Woh Mujh Se Hue Hamkalam", "Ghazal"},
    // ---- Iqbal Bano ----
    {"Iqbal Bano", "Hum Dekhenge", "Poetry"},
    {"Iqbal Bano", "Dasht-e-Tanhai", "Ghazal"},
    // ---- Pankaj Udhas ----
    {"Pankaj Udhas", "Chitthi Aayi Hai", "Ghazal"},
    {"Pankaj Udhas", "Chandi Jaisa Rang Hai Tera", "Ghazal"},
    {"Pankaj Udhas", "Na Kajre Ki Dhar", "Ghazal"},
    {"Pankaj Udhas", "Aur Aahista Kijiye Baatein", "Ghazal"},
    {"Pankaj Udhas", "Thodi Thodi Piya Karo", "Ghazal"},
    // ---- Mukesh ----
    {"Mukesh", "Kahin Door Jab Din Dhal Jaye", "Bollywood"},
    {"Mukesh", "Jaane Kahan Gaye Woh Din", "Bollywood"},
    {"Mukesh", "Dost Dost Na Raha", "Bollywood"},
    {"Mukesh", "Kisi Ki Muskurahaton Pe", "Bollywood"},
    {"Mukesh", "Mera Joota Hai Japani", "Bollywood"},
    // ---- Atif Aslam ----
    {"Atif Aslam", "Tera Hone Laga Hoon", "Pop"},
    {"Atif Aslam", "Dil Diyan Gallan", "Pop"},
    {"Atif Aslam", "Aadat", "Pop"},
    {"Atif Aslam", "Woh Lamhe", "Pop"},
    {"Atif Aslam", "Pehli Nazar Mein", "Pop"},
    {"Atif Aslam", "Tajdar-e-Haram", "Sufi"},
    // ---- Talat Mahmood ----
    {"Talat Mahmood", "Jalte Hain Jiske Liye", "Ghazal"},
    {"Talat Mahmood", "Phir Wohi Shaam Wohi Gham", "Ghazal"},
    {"Talat Mahmood", "Ae Mere Dil Kahin Aur Chal", "Ghazal"},
    {"Talat Mahmood", "Hum Se Aaya Na Gaya", "Ghazal"}
};

static const char* EDITIONS[] = {"Original", "Live", "Remastered", "Acoustic", "Unplugged",
                                 "Studio", "Concert", "Radio Edit", "Extended", "Mehfil"};

int main(int argc, char* argv[]) {
    int n = 100000;                          // default: 100,000 songs
    string out = "data/songs_100k.csv";
    if (argc > 1) n = atoi(argv[1]);
    if (argc > 2) out = argv[2];

    int numEntries = (int)(sizeof(ENTRIES) / sizeof(ENTRIES[0]));
    int numEditions = (int)(sizeof(EDITIONS) / sizeof(EDITIONS[0]));

    mt19937 rng(42);   // fixed seed: the same dataset is generated every time

    ofstream f(out.c_str());
    if (!f.is_open()) {
        cerr << "Could not open the file: " << out << " (does the data folder exist?)\n";
        return 1;
    }

    f << "id,title,artist,album,genre,duration\n";
    for (int i = 1; i <= n; i++) {
        const Entry& e = ENTRIES[rng() % numEntries];
        string genre = e.genre;

        // Duration in seconds: ghazals, qawwalis and sufi songs are longer
        int duration;
        if (genre == "Qawwali") duration = 300 + (int)(rng() % 600);
        else if (genre == "Ghazal" || genre == "Sufi") duration = 200 + (int)(rng() % 300);
        else duration = 150 + (int)(rng() % 250);

        // Title = song name + edition + id (so that every title is unique)
        ostringstream title;
        title << e.title << " (" << EDITIONS[rng() % numEditions] << ") #" << i;

        ostringstream album;
        album << e.artist << " Collection " << (1 + rng() % 50);

        f << i << ',' << title.str() << ',' << e.artist << ',' << album.str()
          << ',' << genre << ',' << duration << '\n';
    }
    cout << "Generated " << n << " songs -> " << out << "\n";
    return 0;
}
