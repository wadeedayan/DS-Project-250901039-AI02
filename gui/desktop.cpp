// desktop.cpp - native Windows GUI (Win32 API, no extra libraries). Uses our own data structures.
// Old MinGW hides newer Windows features unless these are defined first
#define _WIN32_WINNT 0x0600
#include <windows.h>
#include "../src/memory_tracker.h"
#include "../src/timer.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <random>
#include <string>
#include <vector>
#include "../src/csv_loader.h"
#include "../src/doubly_linked_list.h"
#include "../src/dynamic_array.h"
#include "../src/hash_bst_playlist.h"
#include "../src/std_reference_playlist.h"
#include "play_queue.h"
#include "real_songs.h"
using std::string;
using std::vector;

const COLORREF BG = RGB(13,14,18), CARD = RGB(24,26,32), RAISED = RGB(38,41,50), INK = RGB(240,242,245), DIM = RGB(140,146,160), ACCENT = RGB(30,215,96);
const COLORREF COL[4] = { RGB(118,128,150), RGB(86,156,214), RGB(30,215,96), RGB(166,140,220) };
const char* NAMES[4] = { "Dynamic Array", "Linked List", "Hash + BST", "STL Reference" };
const int SIZES[4] = { 10000, 25000, 50000, 100000 };
enum { ID_SEARCH = 100, ID_EXACT, ID_QUEUE, ID_REMOVE, ID_UNDO, ID_ADD, ID_PREV, ID_NEXT, ID_SHUFFLE, ID_STRESS, ID_SCALE, ID_LOAD };
#define WM_DONE (WM_APP + 1)

HWND win, search, list, edT, edA, edG, edD;
HFONT font, big, tiny;
HBRUSH editBrush;
Playlist* lists[4];
HashBSTPlaylist* hb;
PlayQueue upNext;
vector<Song> shown, removed, live;
Song now; bool playing = false, busy = false, hasScale = false;
int nextId = 1;
double speed[4], mem[4], scale[4][4];
char status[200] = "", speedTitle[80] = "Speed of last action (microseconds)", stats[120] = "";

void setStats() {
    sprintf(stats, "%d songs   |   BST height %d   |   longest hash chain %d   |   %d queued",
            hb->size(), hb->treeHeight(), hb->longestHashChain(), upNext.size());
}
int baseN = 100000, realFirst = 0, chip = 0;
bool isReal(int id) { return id >= realFirst && id < realFirst + REAL_COUNT; }
void load(int n) {
    baseN = n;
    live = loadSongs("data/songs_100k.csv", n);
    if (live.empty()) live = loadSongs("data/sample_songs.csv", n);
    for (int k = 0; k < 4; k++) {
        delete lists[k];
        size_t before = memtrack::current();
        lists[k] = k == 0 ? (Playlist*)new DynamicArray() : k == 1 ? (Playlist*)new DoublyLinkedList()
                 : k == 2 ? (Playlist*)new HashBSTPlaylist() : (Playlist*)new StdReferencePlaylist();
        for (size_t i = 0; i < live.size(); i++) lists[k]->add(live[i]);
        mem[k] = (memtrack::current() - before) / 1048576.0;
    }
    hb = static_cast<HashBSTPlaylist*>(lists[2]);
    nextId = 1;
    for (size_t i = 0; i < live.size(); i++) if (live[i].id >= nextId) nextId = live[i].id + 1;
    removed.clear(); upNext.clear(); playing = false;
    realFirst = nextId;
    if (!busy) {   // add the real songs to all four structures (benchmarks use only the dataset)
        for (int i = 0; i < REAL_COUNT; i++) {
            Song s; s.id = nextId++; s.title = REAL[i].title; s.artist = REAL[i].artist; s.genre = REAL[i].genre; s.album = "Classics"; s.duration = 0;
            for (int k = 0; k < 4; k++) lists[k]->add(s);
            live.push_back(s);
        }
    }
    setStats();
}
string text(HWND h) { char b[200]; GetWindowTextA(h, b, sizeof(b)); return b; }

// Show up to 100 songs whose title starts with the search box text (BST prefix search)
const char* CHIPS[7] = { "All", "Ghulam Ali", "Jagjit Singh", "Kishore Kumar", "Nusrat Fateh Ali Khan", "Lata Mangeshkar", "Others" };
const char* CHIPTEXT[7] = { "All", "Ghulam Ali", "Jagjit Singh", "Kishore", "Nusrat", "Lata", "Others" };
void prefixSearch() {
    if (GetWindowTextLengthA(search) == 0) {
        shown.clear();
        for (int i = 0; i < REAL_COUNT; i++) {
            const Song* s = hb->searchById(realFirst + i);
            bool other = true;
            for (int c = 1; c < 6; c++) if (strcmp(REAL[i].artist, CHIPS[c]) == 0) other = false;
            if (s && (chip == 0 || (chip == 6 ? other : s->artist == CHIPS[chip]))) shown.push_back(*s);
        }
        return;
    }
    GrowArray<const Song*> r;
    Timer t; t.begin();
    hb->searchPrefix(text(search), 100, r);
    double us = t.ms() * 1000.0;
    shown.clear();
    for (int i = 0; i < r.size(); i++) shown.push_back(*r[i]);
    sprintf(status, "%d songs shown (BST prefix search, %.1f us). Capital letters matter.", r.size(), us);
}
// Run one operation on all four structures and time each one
template <typename F> void race(const char* what, F op) {
    Timer t;
    for (int k = 0; k < 4; k++) { t.begin(); op(lists[k]); speed[k] = t.ms() * 1000.0; }
    sprintf(speedTitle, "Speed of %s (microseconds)", what);
}
// 10,000 mixed operations. Works on the loaded lists and returns true if all four agree.
bool stress(double ms[4], double peak[4]) {
    std::mt19937 rng(2026);
    vector<int> type, ids, live2; vector<Song> adds; vector<string> keys;
    for (size_t i = 0; i < live.size(); i++) live2.push_back(live[i].id);
    int newId = nextId;
    for (int i = 0; i < 10000; i++) {
        int r = rng() % 100, t = r < 25 ? 0 : r < 40 ? 1 : r < 60 ? 2 : r < 70 ? 3 : r < 99 ? 4 : 5;
        Song s; int id = -1; string key;
        if (t == 0) { s.id = newId++; char name[32]; sprintf(name, "Stress %u", (unsigned)rng()); s.title = name; s.artist = "Test"; s.duration = 200; live2.push_back(s.id); }
        if (t == 1 && !live2.empty()) { size_t p = rng() % live2.size(); id = live2[p]; live2[p] = live2.back(); live2.pop_back(); }
        if (t == 4) key = live[rng() % live.size()].title;
        type.push_back(t); ids.push_back(id); adds.push_back(s); keys.push_back(key);
    }
    long long sum[4];
    for (int k = 0; k < 4; k++) {
        size_t base = memtrack::current(); memtrack::resetPeak();
        long long total = 0; Timer t; t.begin();
        for (int i = 0; i < 10000; i++) {
            const Song* s = 0;
            switch (type[i]) {
                case 0: lists[k]->add(adds[i]); break;
                case 1: total += lists[k]->removeById(ids[i]); break;
                case 2: s = lists[k]->next(); break;
                case 3: s = lists[k]->prev(); break;
                case 4: s = lists[k]->searchByTitle(keys[i]); break;
                default: lists[k]->shuffle(i);
            }
            if (s) total += s->id;
        }
        ms[k] = t.ms(); peak[k] = (memtrack::peak() - base) / 1048576.0; sum[k] = total;
    }
    return sum[0] == sum[1] && sum[1] == sum[2] && sum[2] == sum[3];
}
// Background thread, so the window stays responsive during benchmarks
DWORD WINAPI worker(LPVOID p) {
    bool scaling = p != 0, ok = true;
    int old = baseN, count = scaling ? 4 : 1;
    CreateDirectoryA("benchmarks", 0);
    std::ofstream out(scaling ? "benchmarks/gui_scaling.csv" : "benchmarks/gui_stress.csv");
    out << "n,structure,operations,total_ms,peak_mb,memory_after_load_mb,answers_match\n";
    for (int i = 0; i < count; i++) {
        load(scaling ? SIZES[i] : old);
        int n = (int)live.size();
        double ms[4], peak[4];
        bool same = stress(ms, peak);
        ok = ok && same;
        for (int k = 0; k < 4; k++) {
            out << n << ',' << NAMES[k] << ",10000," << ms[k] << ',' << mem[k] + peak[k] << ',' << mem[k] << ',' << (same ? "yes" : "no") << '\n';
            speed[k] = ms[k]; if (scaling) scale[k][i] = ms[k];
        }
    }
    load(old);   // restore a clean playlist
    hasScale = hasScale || scaling;
    sprintf(speedTitle, "10,000 mixed operations (milliseconds)");
    sprintf(status, "Correctness: %s. Saved benchmarks/%s", ok ? "PASS" : "FAIL", scaling ? "gui_scaling.csv" : "gui_stress.csv");
    PostMessageA(win, WM_DONE, 0, 0);
    return 0;
}
// ---------------- Audio (Windows MCI) ----------------
bool paused = false;
int page = 0, scroll = 0, posMs = 0, lenMs = 0, volume = 700, mx = -1, my = -1, tick = 0;
struct Hit { RECT r; int id; }; Hit hits[64]; int hitCount = 0;
double barSpeed[4], barMem[4];
enum { H_LIB = 1, H_BENCH, H_ADDPAGE, H_PLAY, H_PREV, H_NEXT, H_SHUF, H_SEEK, H_VOL, H_UNDO, H_SAVE, H_STRESS, H_SCALE, H_EXACT, H_YT = 16, H_SIZE = 20, H_CHIP = 40, H_ROW = 1000, H_Q = 2000, H_DEL = 3000 };

// ---------------- Actions ----------------
void command(int id) {
    status[0] = 0;
    if (id >= H_DEL) {
        Song s = shown[id - H_DEL];
        race("remove", [&](Playlist* p) { p->removeById(s.id); });
        removed.push_back(s);
        for (size_t i = 0; i < live.size(); i++) if (live[i].id == s.id) { live.erase(live.begin() + i); break; }
        shown.erase(shown.begin() + (id - H_DEL));
        if (playing && now.id == s.id) { playing = false; }
        strcpy(status, "Removed. Undo brings it back.");
    } else if (id >= H_Q) {
        upNext.push(shown[id - H_Q]); strcpy(status, "Added to the Up Next queue.");
    } else if (id >= H_ROW) {
        now = shown[id - H_ROW]; playing = true;
    } else if (id >= H_CHIP) {
        chip = id - H_CHIP; SetWindowTextA(search, ""); scroll = 0; prefixSearch();
    } else if ((id == H_NEXT || id == H_PREV) && playing && isReal(now.id) && upNext.empty() && !shown.empty()) {
        int at = 0, n = (int)shown.size();
        for (int i = 0; i < n; i++) if (shown[i].id == now.id) at = i;
        now = shown[(at + (id == H_NEXT ? 1 : n - 1)) % n]; 
    } else if (id >= H_SIZE && id < H_SIZE + 4) {
        load(SIZES[id - H_SIZE]); scroll = 0; prefixSearch();
    } else if (id == H_LIB || id == H_BENCH || id == H_ADDPAGE) {
        page = id - H_LIB;
        ShowWindow(search, page == 0 ? SW_SHOW : SW_HIDE);
        HWND boxes[4] = { edT, edA, edG, edD };
        for (int i = 0; i < 4; i++) ShowWindow(boxes[i], page == 2 ? SW_SHOW : SW_HIDE);
    } else if (id == H_NEXT || id == H_PREV) {
        if (id == H_NEXT && !upNext.empty()) now = upNext.pop();
        else {
            const Song* s = 0;
            race(id == H_PREV ? "previous" : "next", [&](Playlist* p) { s = id == H_PREV ? p->prev() : p->next(); });
            if (!s) return;
            now = *s;
        }
        playing = true; 
    } else if (id == H_SHUF) {
        unsigned seed = GetTickCount();
        race("shuffle", [&](Playlist* p) { p->shuffle(seed); });
        command(H_NEXT); strcpy(status, "Shuffled.");
    } else if (id == H_EXACT) {
        const Song* found = 0; string key = text(search);
        race("exact title search", [&](Playlist* p) { found = p->searchByTitle(key); });
        shown.clear(); if (found) shown.push_back(*found); scroll = 0;
        if (!found) strcpy(status, "No song has exactly that title.");
    } else if (id == H_UNDO || id == H_SAVE) {
        Song s;
        if (id == H_UNDO) {
            if (removed.empty()) { strcpy(status, "Nothing to undo."); return; }
            s = removed.back(); removed.pop_back();
        } else {
            s.id = nextId; s.title = text(edT); s.artist = text(edA); s.genre = text(edG); s.album = "Custom Album";
            s.duration = atoi(text(edD).c_str()); if (s.duration <= 0) s.duration = 200;
            if (s.title.empty() || s.artist.empty() || (s.title + s.artist + s.genre).find(',') != string::npos) {
                strcpy(status, "Enter a title and artist, without commas."); return;
            }
            nextId++;
        }
        race("add", [&](Playlist* p) { p->add(s); });
        live.push_back(s); shown.insert(shown.begin(), s); scroll = 0;
        strcpy(status, id == H_SAVE ? "Song added. See it in the library." : "Song restored.");
    } else if (id == H_STRESS || id == H_SCALE) {
        playing = false; busy = true; SetWindowTextA(search, "");
        strcpy(status, "Benchmark running, please wait...");
        CloseHandle(CreateThread(0, 0, worker, id == H_SCALE ? (LPVOID)1 : 0, 0, 0));
        return;
    }
    setStats();
}

// ---------------- Drawing ----------------
void darkTitle(HWND h) {
    typedef HRESULT (WINAPI *Fn)(HWND, DWORD, LPCVOID, DWORD);
    HMODULE dll = LoadLibraryA("dwmapi.dll");
    Fn f = dll ? (Fn)GetProcAddress(dll, "DwmSetWindowAttribute") : 0;
    BOOL on = TRUE;
    if (f) f(h, 20, &on, sizeof(on));
}
// Smooth rounded rectangle: draw 3x bigger, then shrink (anti-aliasing with plain GDI)
void pill(HDC dc, int x, int y, int w, int h, int r, COLORREF c, COLORREF back) {
    if (w < 1 || h < 1) return;
    HDC m = CreateCompatibleDC(dc); HBITMAP bmp = CreateCompatibleBitmap(dc, w * 3, h * 3);
    HGDIOBJ oldBmp = SelectObject(m, bmp);
    RECT all = { 0, 0, w * 3, h * 3 }; HBRUSH bg = CreateSolidBrush(back), fg = CreateSolidBrush(c);
    FillRect(m, &all, bg);
    HGDIOBJ oldB = SelectObject(m, fg), oldP = SelectObject(m, GetStockObject(NULL_PEN));
    RoundRect(m, 0, 0, w * 3 + 1, h * 3 + 1, r * 6, r * 6);
    SetStretchBltMode(dc, HALFTONE); SetBrushOrgEx(dc, 0, 0, 0);
    StretchBlt(dc, x, y, w, h, m, 0, 0, w * 3, h * 3, SRCCOPY);
    SelectObject(m, oldB); SelectObject(m, oldP); SelectObject(m, oldBmp);
    DeleteObject(bg); DeleteObject(fg); DeleteObject(bmp); DeleteDC(m);
}
COLORREF mix(COLORREF a, COLORREF b, double t) {
    return RGB(GetRValue(a) + (int)((GetRValue(b) - GetRValue(a)) * t), GetGValue(a) + (int)((GetGValue(b) - GetGValue(a)) * t),
               GetBValue(a) + (int)((GetBValue(b) - GetBValue(a)) * t));
}
void say(HDC dc, int x, int y, const char* s, COLORREF c, HFONT f) {
    SelectObject(dc, f); SetTextColor(dc, c); TextOutA(dc, x, y, s, (int)strlen(s));
}
void bars(HDC dc, int y, const double v[4], const double anim[4]) {
    double top = 0; for (int k = 0; k < 4; k++) if (v[k] > top) top = v[k];
    for (int k = 0; k < 4; k++) {
        char num[32]; sprintf(num, "%.2f", v[k]);
        say(dc, 776, y + k * 32, NAMES[k], DIM, font);
        pill(dc, 890, y + k * 32 + 5, 180, 9, 4, RAISED, CARD);
        if (top > 0) pill(dc, 890, y + k * 32 + 5, 9 + (int)(anim[k] / top * 171), 9, 4, COL[k], CARD);
        say(dc, 1085, y + k * 32, num, INK, font);
    }
}
bool over(int x, int y, int w, int h) { return mx >= x && mx < x + w && my >= y && my < y + h; }
void hit(int x, int y, int w, int h, int id) {
    if (hitCount < 64) { RECT r = { x, y, x + w, y + h }; hits[hitCount].r = r; hits[hitCount++].id = id; }
}
void fillRect(HDC dc, int x, int y, int w, int h, COLORREF c) {
    RECT r = { x, y, x + w, y + h }; HBRUSH b = CreateSolidBrush(c); FillRect(dc, &r, b); DeleteObject(b);
}
void label(HDC dc, int x, int y, int w, const char* s, COLORREF c, HFONT f) {   // cut long text with ...
    RECT r = { x, y, x + w, y + 34 }; SelectObject(dc, f); SetTextColor(dc, c);
    DrawTextA(dc, s, -1, &r, DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
}
void button(HDC dc, int x, int y, int w, const char* s, int id, bool primary, COLORREF back) {
    bool h = over(x, y, w, 36);
    pill(dc, x, y, w, 36, 18, primary ? (h ? RGB(90,235,140) : ACCENT) : (h ? RGB(62,66,80) : RAISED), back);
    RECT r = { x, y, x + w, y + 36 }; SelectObject(dc, font); SetTextColor(dc, primary ? RGB(5,30,14) : INK);
    DrawTextA(dc, s, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE); hit(x, y, w, 36, id);
}
// Coloured cover tile, the colour comes from the song ID
void cover(HDC dc, int x, int y, int size, int id, COLORREF back) {
    const COLORREF tones[6] = { RGB(232,82,120), RGB(96,92,230), RGB(20,160,150), RGB(225,130,50), RGB(150,80,200), RGB(50,130,220) };
    COLORREF c = tones[id % 6];
    pill(dc, x, y, size, size, size / 6, c, back);
}
void initial(HDC dc, int x, int y, int size, const Song& s) {
    COLORREF c = RGB(255, 255, 255); char letter[2] = { s.artist.empty() ? '?' : s.artist.c_str()[0], 0 };
    RECT r = { x, y, x + size, y + size }; SelectObject(dc, big); SetTextColor(dc, c);
    DrawTextA(dc, letter, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}
void equalizer(HDC dc, int x, int bottom, COLORREF back) {
    for (int i = 0; i < 4; i++) {
        int h = 4 + (int)(16 * fabs(sin(tick * 0.25 + i * 1.3)));
        fillRect(dc, x + i * 6, bottom - h, 4, h, ACCENT);
    }
}
void triangle(HDC dc, int x, int y, int size, int dir, COLORREF c) {
    POINT p[3] = { { x, y - size }, { x, y + size }, { x + dir * size * 3 / 2, y } };
    HBRUSH b = CreateSolidBrush(c); HGDIOBJ ob = SelectObject(dc, b), op = SelectObject(dc, GetStockObject(NULL_PEN));
    Polygon(dc, p, 3); SelectObject(dc, ob); SelectObject(dc, op); DeleteObject(b);
}
void library(HDC dc) {
    for (int i = 0; i < 70; i++) fillRect(dc, 200, i * 2, 980, 2, mix(RGB(24,84,55), BG, i / 70.0));
    say(dc, 224, 16, "Your library", INK, big);
    pill(dc, 224, 62, 420, 38, 19, RAISED, mix(RGB(24,84,55), BG, 0.55));
    button(dc, 656, 63, 110, "Exact title", H_EXACT, false, BG);
    button(dc, 776, 63, 130, "Undo remove", H_UNDO, false, BG);
    int cx = 224;
    for (int c = 0; c < 7; c++) {
        int w = 40 + (int)strlen(CHIPTEXT[c]) * 8;
        button(dc, cx, 108, w, CHIPTEXT[c], H_CHIP + c, chip == c, BG); cx += w + 8;
    }
    say(dc, 236, 152, "#", DIM, font); say(dc, 326, 152, "Title", DIM, font);
    say(dc, 720, 152, "Genre", DIM, font); say(dc, 900, 152, "Time", DIM, font);
    fillRect(dc, 224, 174, 932, 1, RAISED);
    for (int row = 0; row < 8 && scroll + row < (int)shown.size(); row++) {
        int i = scroll + row, y = 180 + row * 54;
        const Song& s = shown[i];
        bool current = playing && s.id == now.id, hover = over(216, y, 948, 50);
        COLORREF back = hover ? RAISED : BG;
        if (hover) pill(dc, 216, y, 948, 50, 10, RAISED, BG);
        char n[16]; sprintf(n, "%d", i + 1);
        if (current) equalizer(dc, 236, y + 34, back);
        else if (hover) triangle(dc, 238, y + 25, 8, 1, INK);
        else say(dc, 236, y + 16, n, DIM, font);
        cover(dc, 272, y + 5, 40, s.id, back); initial(dc, 272, y + 5, 40, s);
        label(dc, 326, y + 6, 370, s.title.c_str(), current ? ACCENT : INK, font);
        label(dc, 326, y + 26, 370, s.artist.c_str(), DIM, tiny);
        label(dc, 720, y + 16, 140, s.genre.c_str(), DIM, font);
        if (s.duration) sprintf(n, "%d:%02d", s.duration / 60, s.duration % 60); else strcpy(n, "-"); say(dc, 900, y + 16, n, DIM, font);
        hit(216, y, 740, 50, H_ROW + i);
        if (hover) { button(dc, 978, y + 7, 88, "+ Queue", H_Q + i, false, back); button(dc, 1074, y + 7, 80, "Remove", H_DEL + i, false, back); }
    }
    if (shown.empty()) say(dc, 224, 190, "No songs match. Titles start with a capital letter.", DIM, font);
}
void benchPage(HDC dc) {
    say(dc, 224, 16, "Benchmarks", INK, big);
    say(dc, 224, 54, stats, DIM, font);
    const char* sz[4] = { "10k songs", "25k songs", "50k songs", "100k songs" };
    for (int i = 0; i < 4; i++) button(dc, 224 + i * 118, 84, 108, sz[i], H_SIZE + i, false, BG);
    button(dc, 730, 84, 140, "Stress test", H_STRESS, false, BG);
    button(dc, 882, 84, 210, "Scaling benchmark", H_SCALE, true, BG);
    pill(dc, 760, 140, 400, 176, 14, CARD, BG); say(dc, 776, 150, speedTitle, INK, tiny); bars(dc, 182, speed, barSpeed);
    pill(dc, 760, 330, 400, 176, 14, CARD, BG); say(dc, 776, 340, "Memory after load (MB)", INK, font); bars(dc, 372, mem, barMem);
    pill(dc, 224, 140, 520, 366, 14, CARD, BG); say(dc, 244, 154, "Time for 10,000 operations as N grows", INK, font);
    if (busy) {
        for (int i = 0; i < 5; i++) { int r = 4 + (int)(5 * fabs(sin(tick * 0.12 - i * 0.6))); pill(dc, 436 + i * 24 - r, 320 - r, r * 2, r * 2, r, ACCENT, CARD); }
    } else if (!hasScale) say(dc, 244, 310, "Run the scaling benchmark to draw this chart.", DIM, font);
    else {
        double top = 1; for (int k = 0; k < 4; k++) for (int i = 0; i < 4; i++) if (scale[k][i] > top) top = scale[k][i];
        for (int k = 0; k < 4; k++) {
            HPEN pen = CreatePen(PS_SOLID, 3, COL[k]); HGDIOBJ old = SelectObject(dc, pen);
            for (int i = 0; i < 4; i++) {
                int x = 274 + i * 140, y = 456 - (int)(scale[k][i] / top * 250);
                if (i) LineTo(dc, x, y); else MoveToEx(dc, x, y, 0);
            }
            SelectObject(dc, old); DeleteObject(pen);
            say(dc, 244 + k * 125, 478, NAMES[k], COL[k], tiny);
        }
        for (int i = 0; i < 4; i++) { char n[16]; sprintf(n, "%dk", SIZES[i] / 1000); say(dc, 264 + i * 140, 460, n, DIM, tiny); }
        char t[48]; sprintf(t, "max %.0f ms", top); say(dc, 244, 180, t, DIM, tiny);
    }
}
void paint(HDC dc) {
    hitCount = 0;
    SetBkMode(dc, TRANSPARENT);
    fillRect(dc, 0, 0, 1180, 720, BG);
    if (page == 0) library(dc);
    else if (page == 1) benchPage(dc);
    else {
        say(dc, 224, 16, "Add a song", INK, big);
        for (int i = 0; i < 4; i++) pill(dc, 224, 80 + i * 54, 420, 38, 10, RAISED, BG);
        button(dc, 224, 304, 160, "Add song", H_SAVE, true, BG);
    }
    fillRect(dc, 0, 0, 200, 624, RGB(0,0,0));
    pill(dc, 20, 20, 36, 36, 18, ACCENT, RGB(0,0,0)); triangle(dc, 33, 38, 8, 1, RGB(0,0,0));
    say(dc, 66, 25, "Playlist", INK, big);
    const char* menu[3] = { "Library", "Benchmarks", "Add song" };
    for (int i = 0; i < 3; i++) {
        int y = 88 + i * 46;
        if (page == i) pill(dc, 12, y, 176, 38, 10, RAISED, RGB(0,0,0));
        say(dc, 28, y + 9, menu[i], page == i || over(12, y, 176, 38) ? INK : DIM, font);
        hit(12, y, 176, 38, H_LIB + i);
    }
    say(dc, 20, 560, "Up next", DIM, tiny);
    label(dc, 20, 580, 165, !busy && !upNext.empty() ? upNext.front().title.c_str() : "Queue is empty", INK, tiny);
    fillRect(dc, 0, 624, 1180, 96, CARD);
    fillRect(dc, 0, 624, 1180, 1, RAISED);
    if (playing) {
        cover(dc, 16, 644, 56, now.id, CARD); initial(dc, 16, 644, 56, now);
        label(dc, 84, 650, 250, now.title.c_str(), INK, font);
        label(dc, 84, 672, 250, now.artist.c_str(), DIM, tiny);
    } else say(dc, 20, 662, "Click a song to select it", DIM, font);
    say(dc, 440, 652, "Shuffle", over(430, 642, 70, 36) ? INK : DIM, font); hit(430, 642, 70, 36, H_SHUF);
    COLORREF pc = over(526, 642, 34, 36) ? ACCENT : INK;
    triangle(dc, 548, 660, 8, -1, pc); fillRect(dc, 532, 652, 3, 17, pc); hit(526, 642, 34, 36, H_PREV);
    COLORREF nc = over(640, 642, 34, 36) ? ACCENT : INK;
    triangle(dc, 650, 660, 8, 1, nc); fillRect(dc, 664, 652, 3, 17, nc); hit(640, 642, 34, 36, H_NEXT);
    label(dc, 700, 662, 460, status, ACCENT, tiny);
}

// ---------------- Window ----------------
HWND make(const char* cls, const char* caption, DWORD style, int x, int y, int w, int h, int id) {
    HWND c = CreateWindowExA(0, cls, caption, WS_CHILD | style, x, y, w, h, win, (HMENU)(INT_PTR)id, 0, 0);
    SendMessageA(c, WM_SETFONT, (WPARAM)font, TRUE);
    return c;
}
// Text box that draws its own grey hint while empty
WNDPROC oldEdit;
LRESULT CALLBACK editProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    LRESULT res = CallWindowProcA(oldEdit, h, m, w, l);
    if (m == WM_PAINT && GetWindowTextLengthA(h) == 0 && GetFocus() != h) {
        const char* hint = (const char*)GetPropA(h, "hint");
        HDC dc = GetDC(h); SetBkMode(dc, TRANSPARENT); SetTextColor(dc, DIM); SelectObject(dc, font);
        TextOutA(dc, 2, 1, hint, (int)strlen(hint)); ReleaseDC(h, dc);
    }
    if (m == WM_SETFOCUS || m == WM_KILLFOCUS) InvalidateRect(h, 0, TRUE);
    return res;
}
HWND edit(const char* hint, int x, int y, int w, int id) {
    HWND e = make("EDIT", "", ES_AUTOHSCROLL | WS_TABSTOP, x + 10, y + 8, w - 20, 22, id);
    SetPropA(e, "hint", (HANDLE)hint);
#ifdef _WIN64
    oldEdit = (WNDPROC)SetWindowLongPtrA(e, GWLP_WNDPROC, (LONG_PTR)editProc);
#else
    oldEdit = (WNDPROC)SetWindowLongA(e, GWL_WNDPROC, (LONG)editProc);
#endif
    return e;
}
void animate() {
    tick++;
    for (int k = 0; k < 4; k++) { barSpeed[k] += (speed[k] - barSpeed[k]) * 0.18; barMem[k] += (mem[k] - barMem[k]) * 0.18; }
    InvalidateRect(win, 0, FALSE);
}
LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_CREATE) {
        win = h; darkTitle(h);
        search = edit("Search: type the start of a title", 244, 62, 390, ID_SEARCH);
        edT = edit("Song title", 224, 80, 420, 0); edA = edit("Artist", 224, 134, 420, 0);
        edG = edit("Genre", 224, 188, 420, 0); edD = edit("Length in seconds", 224, 242, 420, 0);
        ShowWindow(search, SW_SHOW);
        load(100000); prefixSearch(); status[0] = 0;
        SetTimer(h, 1, 40, 0);
        return 0;
    }
    if (m == WM_TIMER) { animate(); return 0; }
    if (m == WM_COMMAND) {
        if (LOWORD(w) == ID_SEARCH && HIWORD(w) == EN_CHANGE && hb && !busy) { scroll = 0; prefixSearch(); }
        return 0;
    }
    if (m == WM_MOUSEMOVE) { mx = (short)LOWORD(l); my = (short)HIWORD(l); return 0; }
    if (m == WM_MOUSEWHEEL) {
        scroll -= (short)HIWORD(w) / 40;
        if (scroll > (int)shown.size() - 8) scroll = (int)shown.size() - 8;
        if (scroll < 0) scroll = 0;
        return 0;
    }
    if (m == WM_LBUTTONDOWN) {
        SetFocus(h);
        mx = (short)LOWORD(l); my = (short)HIWORD(l);
        for (int i = hitCount - 1; i >= 0; i--) {   // the last drawn item is on top
            POINT p = { mx, my };
            if (!PtInRect(&hits[i].r, p)) continue;
            int id = hits[i].id;
            if (!busy) command(id);
            break;
        }
        return 0;
    }
    if (m == WM_DONE) { busy = false; string result = status; load(baseN); prefixSearch(); strcpy(status, result.c_str()); return 0; }
    if (m == WM_CTLCOLOREDIT) { SetTextColor((HDC)w, INK); SetBkColor((HDC)w, RAISED); return (LRESULT)editBrush; }
    if (m == WM_PAINT) {
        PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps);
        HDC memdc = CreateCompatibleDC(dc); HBITMAP bmp = CreateCompatibleBitmap(dc, 1180, 720);
        HGDIOBJ old = SelectObject(memdc, bmp);
        paint(memdc);
        BitBlt(dc, 0, 0, 1180, 720, memdc, 0, 0, SRCCOPY);
        SelectObject(memdc, old); DeleteObject(bmp); DeleteDC(memdc); EndPaint(h, &ps);
        return 0;
    }
    if (m == WM_ERASEBKGND) return 1;
    if (m == WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProcA(h, m, w, l);
}
int main() {
    FreeConsole();
    font = CreateFontA(-15, 0, 0, 0, FW_NORMAL, 0, 0, 0, 0, 0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
    big = CreateFontA(-24, 0, 0, 0, FW_BOLD, 0, 0, 0, 0, 0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
    tiny = CreateFontA(-13, 0, 0, 0, FW_NORMAL, 0, 0, 0, 0, 0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
    editBrush = CreateSolidBrush(RAISED);
    WNDCLASSA wc = WNDCLASSA(); wc.lpfnWndProc = proc; wc.lpszClassName = "Playlist"; wc.hCursor = LoadCursor(0, IDC_ARROW);
    RegisterClassA(&wc);
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    RECT r = { 0, 0, 1180, 720 }; AdjustWindowRect(&r, style, FALSE);
    CreateWindowExA(0, "Playlist", "Music Playlist Engine", style | WS_VISIBLE, 40, 20, r.right - r.left, r.bottom - r.top, 0, 0, 0, 0);
    MSG msg;
    while (GetMessageA(&msg, 0, 0, 0) > 0)
        if (!IsDialogMessageA(win, &msg)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
    return 0;
}
