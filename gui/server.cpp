// server.cpp - local web GUI for the playlist engine. All work is done by our own C++ structures.
// Run from the project root, then open http://localhost:8080
#ifdef _WIN32
  #include <winsock2.h>
  typedef SOCKET Sock;
  typedef int SockLen;
  #define closeSock closesocket
#else
  #include <netinet/in.h>
  #include <sys/socket.h>
  #include <unistd.h>
  typedef int Sock;
  typedef socklen_t SockLen;
  #define closeSock close
#endif
#include "../src/memory_tracker.h"
#include "../src/timer.h"
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include "../src/csv_loader.h"
#include "../src/doubly_linked_list.h"
#include "../src/dynamic_array.h"
#include "../src/hash_bst_playlist.h"
#include "../src/std_reference_playlist.h"
using namespace std;

const int NUM = 4;
Playlist* lists[NUM];
HashBSTPlaylist* hb = 0;
double memMB[NUM];
int nextId = 1;
vector<Song> undoStack;   // removed songs, newest last

void load(int n) {
    vector<Song> songs = loadSongs("data/songs_100k.csv", n);
    if (songs.empty()) songs = loadSongs("data/sample_songs.csv", n);
    for (int k = 0; k < NUM; k++) {
        delete lists[k];
        size_t before = memtrack::current();
        lists[k] = k == 0 ? (Playlist*)new DynamicArray() : k == 1 ? (Playlist*)new DoublyLinkedList()
                 : k == 2 ? (Playlist*)new HashBSTPlaylist() : (Playlist*)new StdReferencePlaylist();
        for (size_t i = 0; i < songs.size(); i++) lists[k]->add(songs[i]);
        memMB[k] = (memtrack::current() - before) / 1048576.0;
    }
    hb = static_cast<HashBSTPlaylist*>(lists[2]);
    nextId = 1;
    for (size_t i = 0; i < songs.size(); i++) if (songs[i].id >= nextId) nextId = songs[i].id + 1;
    undoStack.clear();
}

string esc(const string& s) {
    string o;
    for (size_t i = 0; i < s.size(); i++) {
        unsigned char c = s[i];
        if (c == '"' || c == '\\') { o += '\\'; o += (char)c; }
        else if (c >= 32) o += (char)c;
    }
    return o;
}
string songJson(const Song* s) {
    if (!s) return "null";
    ostringstream o;
    o << "{\"id\":" << s->id << ",\"title\":\"" << esc(s->title) << "\",\"artist\":\"" << esc(s->artist)
      << "\",\"genre\":\"" << esc(s->genre) << "\",\"duration\":" << s->duration << "}";
    return o.str();
}
string urlDecode(const string& s) {
    string o;
    for (size_t i = 0; i < s.size(); i++) {
        unsigned v = 0;
        if (s[i] == '%' && i + 2 < s.size() && sscanf(s.substr(i + 1, 2).c_str(), "%x", &v) == 1) { o += (char)v; i += 2; }
        else o += s[i] == '+' ? ' ' : s[i];
    }
    return o;
}

// Runs one command on all four structures and returns JSON with the time of each (microseconds)
string api(map<string, string>& q) {
    string cmd = q["cmd"], msg;
    Song result; bool has = false;
    double us[NUM] = {0, 0, 0, 0};
    ostringstream extra;
    Timer t;
    Song added;

    if (cmd == "load") {
        int n = atoi(q["n"].c_str());
        load(n > 0 ? n : 100000);
        msg = "Dataset loaded";
    } else if (cmd == "add") {
        added.id = nextId; added.title = q["title"]; added.artist = q["artist"];
        added.album = "Custom Album"; added.genre = q["genre"]; added.duration = atoi(q["duration"].c_str());
        if (added.title.empty() || added.artist.empty()) return "{\"error\":\"Title and artist are required.\"}";
        if ((added.title + added.artist + added.genre).find(',') != string::npos) return "{\"error\":\"Commas are not allowed.\"}";
        if (added.duration <= 0) added.duration = 200;
        nextId++;
    } else if (cmd == "undo") {
        if (undoStack.empty()) return "{\"error\":\"Nothing to undo.\"}";
        added = undoStack.back(); undoStack.pop_back();
    } else if (cmd == "remove") {
        const Song* s = hb->searchById(atoi(q["id"].c_str()));
        if (!s) return "{\"error\":\"No song has that ID.\"}";
        result = *s; has = true;
        undoStack.push_back(result);
    }

    if (cmd == "next" || cmd == "prev" || cmd == "search" || cmd == "add" || cmd == "undo" || cmd == "remove" || cmd == "shuffle") {
        int id = result.id;
        for (int k = 0; k < NUM; k++) {
            const Song* s = 0;
            t.begin();
            if (cmd == "next") s = lists[k]->next();
            else if (cmd == "prev") s = lists[k]->prev();
            else if (cmd == "search") s = lists[k]->searchByTitle(q["title"]);
            else if (cmd == "remove") lists[k]->removeById(id);
            else if (cmd == "shuffle") lists[k]->shuffle((unsigned)atoi(q["seed"].c_str()));
            else lists[k]->add(added);
            us[k] = t.ms() * 1000.0;
            if (s && k == 2) { result = *s; has = true; }
        }
        if (cmd == "add" || cmd == "undo") { result = added; has = true; msg = cmd == "add" ? "Song added" : "Song restored at the end"; }
        if (cmd == "remove") msg = "Song removed";
        if (cmd == "shuffle") msg = "Playlist shuffled. Press Next to start.";
        if (cmd == "search" && !has) msg = "No exact title match";
    } else if (cmd == "prefix") {
        GrowArray<const Song*> r;
        t.begin();
        hb->searchPrefix(q["title"], 25, r);
        us[2] = t.ms() * 1000.0;
        extra << ",\"matches\":[";
        for (int i = 0; i < r.size(); i++) extra << (i ? "," : "") << songJson(r[i]);
        extra << "]";
    }

    ostringstream o;
    o << "{\"cmd\":\"" << esc(cmd) << "\",\"msg\":\"" << msg << "\",\"song\":" << songJson(has ? &result : 0)
      << ",\"size\":" << hb->size() << ",\"height\":" << hb->treeHeight() << ",\"chain\":" << hb->longestHashChain()
      << ",\"undo\":" << undoStack.size() << ",\"us\":[" << us[0] << "," << us[1] << "," << us[2] << "," << us[3]
      << "],\"mem\":[" << memMB[0] << "," << memMB[1] << "," << memMB[2] << "," << memMB[3] << "]" << extra.str() << "}";
    return o.str();
}

int main() {
#ifdef _WIN32
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
#endif
    cout << "Loading songs..." << endl;
    load(100000);
    if (hb->size() == 0) { cout << "No data. Run this from the project root folder." << endl; return 1; }
    Sock server = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr = sockaddr_in();
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);   // only this computer can connect
    addr.sin_port = htons(8080);
    if (bind(server, (sockaddr*)&addr, sizeof(addr)) != 0 || listen(server, 8) != 0) {
        cout << "Port 8080 is busy. Close the other server window." << endl; return 1;
    }
    cout << "Open http://localhost:8080 in your browser (Ctrl+C to stop)" << endl;
    while (true) {
        SockLen len = sizeof(addr);
        Sock c = accept(server, (sockaddr*)&addr, &len);
        char buf[4096];
        int n = recv(c, buf, sizeof(buf) - 1, 0);
        if (n > 0) {
            buf[n] = 0;
            istringstream req(buf);
            string method, target, body, type = "application/json";
            req >> method >> target;
            if (target.compare(0, 5, "/api?") == 0) {
                map<string, string> q;
                stringstream ss(target.substr(5));
                string pair;
                while (getline(ss, pair, '&')) {
                    size_t eq = pair.find('=');
                    if (eq != string::npos) q[pair.substr(0, eq)] = urlDecode(pair.substr(eq + 1));
                }
                body = api(q);
            } else {
                ifstream f("gui/index.html", ios::binary);
                stringstream ss; ss << f.rdbuf();
                body = ss.str(); type = "text/html; charset=utf-8";
            }
            ostringstream res;
            res << "HTTP/1.1 200 OK\r\nContent-Type: " << type << "\r\nContent-Length: " << body.size()
                << "\r\nConnection: close\r\n\r\n" << body;
            string out = res.str();
            size_t sent = 0;
            while (sent < out.size()) {
                int w = send(c, out.c_str() + sent, (int)(out.size() - sent), 0);
                if (w <= 0) break;
                sent += w;
            }
        }
        closeSock(c);
    }
}
