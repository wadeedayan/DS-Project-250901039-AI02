// real_songs.h - real songs shown on the home screen. Only names are stored here, no audio.
#pragma once
struct RealSong { const char* title; const char* artist; const char* genre; };
static const RealSong REAL[] = {
    {"Chupke Chupke Raat Din", "Ghulam Ali", "Ghazal"}, {"Hungama Hai Kyon Barpa", "Ghulam Ali", "Ghazal"}, {"Dil Mein Ek Lehar Si", "Ghulam Ali", "Ghazal"},
    {"Hothon Se Chhu Lo Tum", "Jagjit Singh", "Ghazal"}, {"Tum Itna Jo Muskura Rahe Ho", "Jagjit Singh", "Ghazal"}, {"Chitthi Na Koi Sandesh", "Jagjit Singh", "Ghazal"},
    {"Mere Sapno Ki Rani", "Kishore Kumar", "Film"}, {"Pal Pal Dil Ke Paas", "Kishore Kumar", "Film"}, {"O Saathi Re", "Kishore Kumar", "Film"},
    {"Tumhe Dillagi", "Nusrat Fateh Ali Khan", "Qawwali"}, {"Yeh Jo Halka Halka Suroor Hai", "Nusrat Fateh Ali Khan", "Qawwali"}, {"Sanu Ik Pal Chain", "Nusrat Fateh Ali Khan", "Qawwali"},
    {"Lag Ja Gale", "Lata Mangeshkar", "Film"}, {"Ajeeb Dastan Hai Yeh", "Lata Mangeshkar", "Film"}, {"Tere Bina Zindagi Se", "Lata Mangeshkar", "Film"},
    {"Ranjish Hi Sahi", "Mehdi Hassan", "Ghazal"}, {"Gulon Mein Rang Bhare", "Mehdi Hassan", "Ghazal"}, {"Chhap Tilak", "Abida Parveen", "Sufi"},
    {"Aaj Jaane Ki Zid Na Karo", "Farida Khanum", "Ghazal"}, {"Pasoori", "Ali Sethi", "Pop"}, {"Aadat", "Atif Aslam", "Pop"}
};
const int REAL_COUNT = sizeof(REAL) / sizeof(REAL[0]);
