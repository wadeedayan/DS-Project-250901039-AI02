// make_plots.cpp
// Reads the benchmark CSV files and draws the graphs, using only standard C++.
// The graphs are written as SVG files (they open in any web browser), plus one
// HTML page that shows all graphs and the summary table together.
//
// How to run (from the project root folder):
//   g++ -O2 -std=c++11 benchmarks/make_plots.cpp -o make_plots.exe
//   .\make_plots.exe
//   (optional) .\make_plots.exe benchmarks report
//                               ^CSV folder  ^output folder
//
// Input : <csv folder>/results_time.csv, results_memory.csv, results_bst_worstcase.csv
// Output: <output folder>/plots/*.svg, <output folder>/plots/index.html,
//         <output folder>/summary_table.md
//
// To use a graph in the report: open plots/index.html in the browser, then
// either take a screenshot of the graph or use "Print -> Save as PDF".
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
    #include <direct.h>
    #define MAKE_DIR(p) _mkdir(p)
#else
    #include <sys/stat.h>
    #define MAKE_DIR(p) mkdir(p, 0755)
#endif
using namespace std;

// ---------------- Basic data types ----------------
struct Series {
    string name;
    string color;
    vector<pair<double, double> > pts;   // (x, y) points
};

typedef map<string, string> Row;         // one CSV row: column name -> value

// 4 structures: the first three are written from scratch, the 4th is the STL reference baseline
const int NUM_S = 4;
const char* STRUCT_KEYS[NUM_S] = {"DynamicArray", "DoublyLinkedList", "HashTable+BST", "StdReference"};
const char* STRUCT_LABELS[NUM_S] = {"Dynamic Array", "Doubly Linked List", "Hash Table + BST", "STL Reference"};
const char* COLORS[NUM_S] = {"#1f77b4", "#d62728", "#2ca02c", "#7f7f7f"};

// ---------------- Small helpers ----------------
string num(double v) {                    // number to text (for SVG attributes and labels)
    ostringstream o;
    o << v;
    return o.str();
}

string fixed1(double v) {
    ostringstream o;
    o << fixed << setprecision(1) << v;
    return o.str();
}

string fixed2(double v) {
    ostringstream o;
    o << fixed << setprecision(2) << v;
    return o.str();
}

string kLabel(double n) {                 // 10000 -> "10k"
    ostringstream o;
    if (n >= 1000) o << (n / 1000.0) << "k";
    else o << n;
    return o.str();
}

vector<string> splitComma(const string& line) {
    vector<string> parts;
    string cur;
    stringstream ss(line);
    while (getline(ss, cur, ',')) {
        if (!cur.empty() && cur[cur.size() - 1] == '\r') cur.erase(cur.size() - 1);
        parts.push_back(cur);
    }
    return parts;
}

// Read a CSV file into a list of rows. Returns false if the file does not exist.
bool readCsv(const string& path, vector<Row>& rows) {
    ifstream f(path.c_str());
    if (!f.is_open()) return false;
    string line;
    getline(f, line);
    vector<string> header = splitComma(line);
    while (getline(f, line)) {
        if (line.empty()) continue;
        vector<string> cells = splitComma(line);
        Row r;
        for (size_t i = 0; i < header.size() && i < cells.size(); i++) r[header[i]] = cells[i];
        rows.push_back(r);
    }
    return true;
}

// Round a number up to a "nice" value (1, 2, 5 times a power of ten)
double niceCeil(double v) {
    if (v <= 0) return 1;
    double p = pow(10.0, floor(log10(v)));
    double f = v / p;
    double nf = (f <= 1) ? 1 : (f <= 2) ? 2 : (f <= 5) ? 5 : 10;
    return nf * p;
}

// ---------------- SVG drawing ----------------
const int W = 720, H = 460;
const int ML = 90, MR = 25, MT = 70, MB = 70;     // margins (left, right, top, bottom)

string svgHeader(const string& title) {
    ostringstream o;
    o << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << W << "\" height=\"" << H
      << "\" viewBox=\"0 0 " << W << " " << H << "\" font-family=\"Arial, sans-serif\">\n"
      << "<rect width=\"" << W << "\" height=\"" << H << "\" fill=\"white\"/>\n"
      << "<text x=\"" << W / 2 << "\" y=\"28\" text-anchor=\"middle\" font-size=\"17\" "
      << "font-weight=\"bold\">" << title << "</text>\n";
    return o.str();
}

// A marker: circle, square or triangle (depends on the series number)
string marker(int shape, double x, double y, const string& color) {
    ostringstream o;
    if (shape == 0) {
        o << "<circle cx=\"" << x << "\" cy=\"" << y << "\" r=\"5\" fill=\"" << color << "\"/>";
    } else if (shape == 1) {
        o << "<rect x=\"" << x - 4.5 << "\" y=\"" << y - 4.5 << "\" width=\"9\" height=\"9\" fill=\""
          << color << "\"/>";
    } else {
        o << "<polygon points=\"" << x << "," << y - 6 << " " << x - 5.5 << "," << y + 4.5 << " "
          << x + 5.5 << "," << y + 4.5 << "\" fill=\"" << color << "\"/>";
    }
    return o.str();
}

string legend(const vector<Series>& series) {
    ostringstream o;
    double x = ML;
    for (size_t i = 0; i < series.size(); i++) {
        o << "<line x1=\"" << x - 6 << "\" y1=\"50\" x2=\"" << x + 18 << "\" y2=\"50\" stroke=\""
          << series[i].color << "\" stroke-width=\"2.5\""
          << (i == 3 ? " stroke-dasharray=\"5,3\"" : "") << "/>\n";
        o << marker((int)i, x + 6, 50, series[i].color) << "\n";   // marker is drawn on top of the line
        o << "<text x=\"" << x + 26 << "\" y=\"55\" font-size=\"13\">" << series[i].name << "</text>\n";
        x += 40 + series[i].name.size() * 7.5;
    }
    return o.str();
}

// Line chart with a logarithmic y axis. xTicks are the x values that get a label.
bool lineChartLog(const string& file, const string& title, const string& xLabel,
                  const string& yLabel, const vector<Series>& series, const vector<double>& xTicks) {
    double minY = 1e300, maxY = 0;
    for (size_t i = 0; i < series.size(); i++)
        for (size_t j = 0; j < series[i].pts.size(); j++) {
            double y = max(series[i].pts[j].second, 1e-3);   // a log axis cannot show 0
            minY = min(minY, y);
            maxY = max(maxY, y);
        }
    if (maxY == 0) return false;
    int lo = (int)floor(log10(minY));
    int hi = (int)ceil(log10(maxY));
    if (hi <= lo) hi = lo + 1;

    double xmin = xTicks.front(), xmax = xTicks.back();
    double pad = (xmax - xmin) * 0.04;
    xmin -= pad; xmax += pad;
    double pw = W - ML - MR, ph = H - MT - MB;

    ostringstream o;
    o << svgHeader(title) << legend(series);

    // Horizontal grid lines and labels: one for every power of ten
    for (int d = lo; d <= hi; d++) {
        double y = MT + ph - (double)(d - lo) / (hi - lo) * ph;
        o << "<line x1=\"" << ML << "\" y1=\"" << y << "\" x2=\"" << W - MR << "\" y2=\"" << y
          << "\" stroke=\"#dddddd\"/>\n";
        o << "<text x=\"" << ML - 8 << "\" y=\"" << y + 4 << "\" text-anchor=\"end\" font-size=\"12\">"
          << num(pow(10.0, d)) << "</text>\n";
    }
    // Vertical grid lines and labels for every N
    for (size_t i = 0; i < xTicks.size(); i++) {
        double x = ML + (xTicks[i] - xmin) / (xmax - xmin) * pw;
        o << "<line x1=\"" << x << "\" y1=\"" << MT << "\" x2=\"" << x << "\" y2=\"" << MT + ph
          << "\" stroke=\"#eeeeee\"/>\n";
        o << "<text x=\"" << x << "\" y=\"" << MT + ph + 20 << "\" text-anchor=\"middle\" font-size=\"12\">"
          << kLabel(xTicks[i]) << "</text>\n";
    }
    // Axes
    o << "<line x1=\"" << ML << "\" y1=\"" << MT << "\" x2=\"" << ML << "\" y2=\"" << MT + ph
      << "\" stroke=\"black\"/>\n";
    o << "<line x1=\"" << ML << "\" y1=\"" << MT + ph << "\" x2=\"" << W - MR << "\" y2=\"" << MT + ph
      << "\" stroke=\"black\"/>\n";
    o << "<text x=\"" << ML + pw / 2 << "\" y=\"" << H - 22 << "\" text-anchor=\"middle\" font-size=\"13\">"
      << xLabel << "</text>\n";
    o << "<text transform=\"rotate(-90 22 " << MT + ph / 2 << ")\" x=\"22\" y=\"" << MT + ph / 2
      << "\" text-anchor=\"middle\" font-size=\"13\">" << yLabel << "</text>\n";

    // Lines and markers
    for (size_t i = 0; i < series.size(); i++) {
        ostringstream pts;
        for (size_t j = 0; j < series[i].pts.size(); j++) {
            double x = ML + (series[i].pts[j].first - xmin) / (xmax - xmin) * pw;
            double yv = max(series[i].pts[j].second, 1e-3);
            double y = MT + ph - (log10(yv) - lo) / (hi - lo) * ph;
            pts << x << "," << y << " ";
        }
        o << "<polyline points=\"" << pts.str() << "\" fill=\"none\" stroke=\"" << series[i].color
          << "\" stroke-width=\"2.5\"" << (i == 3 ? " stroke-dasharray=\"7,4\"" : "") << "/>\n";
        for (size_t j = 0; j < series[i].pts.size(); j++) {
            double x = ML + (series[i].pts[j].first - xmin) / (xmax - xmin) * pw;
            double yv = max(series[i].pts[j].second, 1e-3);
            double y = MT + ph - (log10(yv) - lo) / (hi - lo) * ph;
            o << marker((int)i, x, y, series[i].color) << "\n";
        }
    }
    o << "</svg>\n";

    ofstream f(file.c_str());
    if (!f.is_open()) return false;
    f << o.str();
    return true;
}

// Grouped bar chart with a linear y axis. groups[g][s] = value of series s in group g.
bool barChart(const string& file, const string& title, const string& xLabel, const string& yLabel,
              const vector<string>& groupLabels, const vector<vector<double> >& groups,
              const vector<Series>& series) {
    double maxV = 0;
    for (size_t g = 0; g < groups.size(); g++)
        for (size_t s = 0; s < groups[g].size(); s++) maxV = max(maxV, groups[g][s]);
    if (maxV <= 0) return false;
    double top = niceCeil(maxV * 1.1);
    double pw = W - ML - MR, ph = H - MT - MB;

    ostringstream o;
    o << svgHeader(title);
    // The legend uses squares for a bar chart
    double lx = ML;
    for (size_t i = 0; i < series.size(); i++) {
        o << "<rect x=\"" << lx << "\" y=\"43\" width=\"14\" height=\"14\" fill=\"" << series[i].color << "\"/>\n";
        o << "<text x=\"" << lx + 20 << "\" y=\"55\" font-size=\"13\">" << series[i].name << "</text>\n";
        lx += 40 + series[i].name.size() * 7.5;
    }
    // Grid lines (5 steps)
    for (int t = 0; t <= 5; t++) {
        double v = top * t / 5.0;
        double y = MT + ph - v / top * ph;
        o << "<line x1=\"" << ML << "\" y1=\"" << y << "\" x2=\"" << W - MR << "\" y2=\"" << y
          << "\" stroke=\"#dddddd\"/>\n";
        o << "<text x=\"" << ML - 8 << "\" y=\"" << y + 4 << "\" text-anchor=\"end\" font-size=\"12\">"
          << num(v) << "</text>\n";
    }
    o << "<line x1=\"" << ML << "\" y1=\"" << MT << "\" x2=\"" << ML << "\" y2=\"" << MT + ph << "\" stroke=\"black\"/>\n";
    o << "<line x1=\"" << ML << "\" y1=\"" << MT + ph << "\" x2=\"" << W - MR << "\" y2=\"" << MT + ph << "\" stroke=\"black\"/>\n";

    double groupW = pw / groups.size();
    double barW = groupW * 0.8 / series.size();
    for (size_t g = 0; g < groups.size(); g++) {
        double gx = ML + g * groupW + groupW * 0.1;
        for (size_t s = 0; s < groups[g].size(); s++) {
            double h = groups[g][s] / top * ph;
            double x = gx + s * barW;
            o << "<rect x=\"" << x << "\" y=\"" << MT + ph - h << "\" width=\"" << barW - 2 << "\" height=\""
              << h << "\" fill=\"" << series[s].color << "\"/>\n";
            o << "<text x=\"" << x + (barW - 2) / 2 << "\" y=\"" << MT + ph - h - 5
              << "\" text-anchor=\"middle\" font-size=\"11\">" << fixed1(groups[g][s]) << "</text>\n";
        }
        o << "<text x=\"" << ML + g * groupW + groupW / 2 << "\" y=\"" << MT + ph + 20
          << "\" text-anchor=\"middle\" font-size=\"12\">" << groupLabels[g] << "</text>\n";
    }
    o << "<text x=\"" << ML + pw / 2 << "\" y=\"" << H - 22 << "\" text-anchor=\"middle\" font-size=\"13\">"
      << xLabel << "</text>\n";
    o << "<text transform=\"rotate(-90 22 " << MT + ph / 2 << ")\" x=\"22\" y=\"" << MT + ph / 2
      << "\" text-anchor=\"middle\" font-size=\"13\">" << yLabel << "</text>\n";
    o << "</svg>\n";

    ofstream f(file.c_str());
    if (!f.is_open()) return false;
    f << o.str();
    return true;
}

// ---------------- main ----------------
int main(int argc, char* argv[]) {
    string csvDir = "benchmarks";
    string outDir = "report";
    if (argc > 1) csvDir = argv[1];
    if (argc > 2) outDir = argv[2];
    string plotDir = outDir + "/plots";
    MAKE_DIR(outDir.c_str());
    MAKE_DIR(plotDir.c_str());

    vector<Row> timeRows, memRows, worstRows;
    if (!readCsv(csvDir + "/results_time.csv", timeRows) ||
        !readCsv(csvDir + "/results_memory.csv", memRows)) {
        cerr << "Could not read the CSV files in '" << csvDir
             << "'. Please run run_benchmarks.exe first.\n";
        return 1;
    }
    bool haveWorst = readCsv(csvDir + "/results_bst_worstcase.csv", worstRows);

    // time[operation][structure] = list of (n, ms)
    map<string, map<string, vector<pair<double, double> > > > timeData;
    vector<double> sizes;
    for (size_t i = 0; i < timeRows.size(); i++) {
        double n = atof(timeRows[i]["n"].c_str());
        double ms = atof(timeRows[i]["total_ms"].c_str());
        timeData[timeRows[i]["operation"]][timeRows[i]["structure"]].push_back(make_pair(n, ms));
        if (find(sizes.begin(), sizes.end(), n) == sizes.end()) sizes.push_back(n);
    }
    sort(sizes.begin(), sizes.end());
    if (sizes.empty()) { cerr << "results_time.csv is empty.\n"; return 1; }

    // ---- Time graphs (one per operation) ----
    const char* ops[6] = {"add_all", "search_title", "remove", "play_next", "shuffle", "stress_mixed"};
    const char* opTitles[6] = {"Adding all N songs", "1000 title searches", "500 removes",
                               "100,000 play-next calls", "3 shuffles", "10,000 mixed operations (stress test)"};
    vector<string> graphFiles, graphTitles;
    for (int k = 0; k < 6; k++) {
        vector<Series> series;
        for (int s = 0; s < NUM_S; s++) {
            Series se;
            se.name = STRUCT_LABELS[s];
            se.color = COLORS[s];
            se.pts = timeData[ops[k]][STRUCT_KEYS[s]];
            series.push_back(se);
        }
        string file = string("time_") + ops[k] + ".svg";
        if (lineChartLog(plotDir + "/" + file, opTitles[k], "N (number of songs)",
                         "Time in ms (log scale)", series, sizes)) {
            graphFiles.push_back(file);
            graphTitles.push_back(opTitles[k]);
        }
    }

    // ---- Memory graph ----
    map<string, map<double, double> > mem;
    for (size_t i = 0; i < memRows.size(); i++)
        mem[memRows[i]["structure"]][atof(memRows[i]["n"].c_str())] = atof(memRows[i]["after_build_mb"].c_str());
    {
        vector<string> labels;
        vector<vector<double> > groups;
        vector<Series> series;
        for (int s = 0; s < NUM_S; s++) {
            Series se; se.name = STRUCT_LABELS[s]; se.color = COLORS[s];
            series.push_back(se);
        }
        for (size_t i = 0; i < sizes.size(); i++) {
            labels.push_back(kLabel(sizes[i]));
            vector<double> g;
            for (int s = 0; s < NUM_S; s++) g.push_back(mem[STRUCT_KEYS[s]][sizes[i]]);
            groups.push_back(g);
        }
        if (barChart(plotDir + "/memory_after_load.svg", "Memory used after loading N songs",
                     "N (number of songs)", "Heap memory (MB)", labels, groups, series)) {
            graphFiles.push_back("memory_after_load.svg");
            graphTitles.push_back("Memory used after loading N songs");
        }
    }

    // ---- BST worst-case graphs ----
    if (haveWorst && !worstRows.empty()) {
        vector<double> wsizes;
        Series rnd, srt, rnd2, srt2;
        rnd.name = "random insertion order"; rnd.color = "#2ca02c";
        srt.name = "sorted insertion order"; srt.color = "#d62728";
        rnd2 = rnd; srt2 = srt;
        for (size_t i = 0; i < worstRows.size(); i++) {
            double n = atof(worstRows[i]["n"].c_str());
            double h = atof(worstRows[i]["bst_height"].c_str());
            double ms = atof(worstRows[i]["build_ms"].c_str());
            if (find(wsizes.begin(), wsizes.end(), n) == wsizes.end()) wsizes.push_back(n);
            if (worstRows[i]["insertion_order"] == "random") {
                rnd.pts.push_back(make_pair(n, h)); rnd2.pts.push_back(make_pair(n, ms));
            } else {
                srt.pts.push_back(make_pair(n, h)); srt2.pts.push_back(make_pair(n, ms));
            }
        }
        sort(wsizes.begin(), wsizes.end());
        vector<Series> a, b;
        a.push_back(rnd); a.push_back(srt);
        b.push_back(rnd2); b.push_back(srt2);
        if (lineChartLog(plotDir + "/bst_worst_case_height.svg", "BST height: random vs sorted insertion",
                         "N (number of songs)", "Height in levels (log scale)", a, wsizes)) {
            graphFiles.push_back("bst_worst_case_height.svg");
            graphTitles.push_back("BST height: random vs sorted insertion");
        }
        if (lineChartLog(plotDir + "/bst_worst_case_time.svg", "BST build time: random vs sorted insertion",
                         "N (number of songs)", "Time in ms (log scale)", b, wsizes)) {
            graphFiles.push_back("bst_worst_case_time.svg");
            graphTitles.push_back("BST build time: random vs sorted insertion");
        }
    }

    // ---- Summary table (for the README and the report) ----
    // "Fastest" is chosen only among the three structures written from scratch.
    // The STL reference column is shown for comparison only.
    double big = sizes.back();
    ostringstream md, html;
    md << "Benchmark summary at N = " << (long long)big << " (time in ms, memory in MB)\n\n";
    md << "| Operation | Dynamic Array | Doubly Linked List | Hash Table + BST | STL Reference (comparison only) | Fastest (from scratch) |\n";
    md << "|---|---|---|---|---|---|\n";
    html << "<table><tr><th>Operation</th><th>Dynamic Array</th><th>Doubly Linked List</th>"
         << "<th>Hash Table + BST</th><th>STL Reference (comparison only)</th><th>Fastest (from scratch)</th></tr>\n";
    for (int k = 0; k < 7; k++) {
        double v[NUM_S];
        int best = 0;
        string rowTitle;
        if (k < 6) {
            rowTitle = opTitles[k];
            for (int s = 0; s < NUM_S; s++) {
                v[s] = 0;
                vector<pair<double, double> >& pts = timeData[ops[k]][STRUCT_KEYS[s]];
                for (size_t i = 0; i < pts.size(); i++) if (pts[i].first == big) v[s] = pts[i].second;
            }
        } else {
            rowTitle = "Memory after load (MB)";
            for (int s = 0; s < NUM_S; s++) v[s] = mem[STRUCT_KEYS[s]][big];
        }
        for (int s = 1; s < 3; s++) if (v[s] < v[best]) best = s;     // only the three from-scratch structures
        md << "| " << rowTitle << " | " << fixed2(v[0]) << " | " << fixed2(v[1]) << " | " << fixed2(v[2])
           << " | " << fixed2(v[3]) << " | " << STRUCT_LABELS[best] << " |\n";
        html << "<tr><td>" << rowTitle << "</td><td>" << fixed2(v[0]) << "</td><td>" << fixed2(v[1])
             << "</td><td>" << fixed2(v[2]) << "</td><td>" << fixed2(v[3]) << "</td><td>"
             << STRUCT_LABELS[best] << "</td></tr>\n";
    }
    html << "</table>\n";

    ofstream mdFile((outDir + "/summary_table.md").c_str());
    mdFile << md.str();

    // ---- HTML page with all graphs ----
    ofstream page((plotDir + "/index.html").c_str());
    page << "<!DOCTYPE html>\n<html><head><meta charset=\"utf-8\"><title>Benchmark graphs</title>\n"
         << "<style>body{font-family:Arial,sans-serif;margin:20px;} img{width:48%;min-width:340px;border:1px solid #ccc;margin:6px;}"
         << " table{border-collapse:collapse;margin:12px 0;} td,th{border:1px solid #999;padding:6px 10px;text-align:right;}"
         << " td:first-child,th:first-child{text-align:left;}</style></head><body>\n"
         << "<h1>Music Playlist Engine: benchmark results</h1>\n"
         << "<h2>Summary at N = " << (long long)big << " (time in ms, memory in MB)</h2>\n" << html.str()
         << "<h2>Graphs</h2>\n";
    for (size_t i = 0; i < graphFiles.size(); i++)
        page << "<img src=\"" << graphFiles[i] << "\" alt=\"" << graphTitles[i] << "\">\n";
    page << "</body></html>\n";

    cout << "Done. " << graphFiles.size() << " graphs were written to: " << plotDir << "\n";
    cout << "Open " << plotDir << "/index.html in your web browser to see them.\n\n" << md.str();
    return 0;
}
