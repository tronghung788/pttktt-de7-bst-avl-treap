#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <cmath>
#include <memory>
#include <numeric>
#include <string>
#include <vector>
#include <filesystem>
#include "../BaiTapLon/BaiTapLon/ITree.h"
#include "../BaiTapLon/BaiTapLon/BST.h"
#include "../BaiTapLon/BaiTapLon/AVL.h"
#include "../BaiTapLon/BaiTapLon/Treap.h"
#include "../BaiTapLon/BaiTapLon/Validator.h"

using namespace std;
namespace fs = std::filesystem;

struct ManifestEntry {
    string filename;
    int n;
    string scenario;
    uint64_t seed;
};

struct ResultRow {
    int n;
    double log2n;
    string scenario;
    string treeName;
    int runs;
    double avgHeight;
    double stdHeight;
    double ratioHLog2;
    double avgTimeMs;
    double stdTimeMs;
    bool allValid;
};

static fs::path resolveBaseDir(const char* argv0) {
    error_code ec;
    fs::path p = fs::weakly_canonical(fs::path(argv0), ec);
    if (!ec && p.has_parent_path()) return p.parent_path();
    return fs::current_path();
}

static double calcMean(const vector<double>& v) {
    if (v.empty()) return 0.0;
    return accumulate(v.begin(), v.end(), 0.0) / static_cast<double>(v.size());
}

static double calcStdDev(const vector<double>& v, double mean) {
    if (v.size() <= 1) return 0.0;
    double sq = 0.0;
    for (double x : v) {
        double d = x - mean;
        sq += d * d;
    }
    return sqrt(sq / static_cast<double>(v.size() - 1));
}

static unique_ptr<ITree> makeTree(const string& tType, uint64_t seed) {
    if (tType == "BST") return make_unique<BST>();
    if (tType == "AVL") return make_unique<AVL>();
    return make_unique<Treap>(seed);
}

static bool checkInv(const ITree& tree, const string& tType) {
    if (tType == "BST") return Validator::isBST(static_cast<const BST&>(tree));
    if (tType == "AVL") return Validator::isAVL(static_cast<const AVL&>(tree));
    return Validator::isHeap(static_cast<const Treap&>(tree));
}

static vector<int> readTestFile(const fs::path& path) {
    ifstream in(path);
    vector<int> keys;
    int x;
    while (in >> x) keys.push_back(x);
    return keys;
}

int main(int argc, char* argv[]) {
    fs::path baseDir = (argc > 0) ? resolveBaseDir(argv[0]) : fs::current_path();
    int maxN = 100000;
    int defaultRuns = 5;
    fs::path outCsvPath = baseDir / "tests_benchmark_results.csv";

    for (int i = 1; i < argc; ++i) {
        string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            cout << "Cach dung: run_tests_benchmark.exe [--max-n <N>] [--runs <R>] [--out <file.csv>]\n";
            return 0;
        }
        else if (arg == "--max-n" && i + 1 < argc) {
            maxN = stoi(argv[++i]);
        }
        else if (arg == "--runs" && i + 1 < argc) {
            defaultRuns = stoi(argv[++i]);
        }
        else if (arg == "--out" && i + 1 < argc) {
            fs::path custom(argv[++i]);
            outCsvPath = custom.is_absolute() ? custom : (fs::current_path() / custom);
        }
        else {
            cerr << "LOI: Tham so khong hop le hoac thieu gia tri: " << arg << "\n";
            return 1;
        }
    }
    if (maxN <= 0 || defaultRuns <= 0) {
        cerr << "LOI: --max-n va --runs phai lon hon 0.\n";
        return 1;
    }

    ifstream mf(baseDir / "manifest.csv");
    if (!mf.is_open()) {
        cerr << "LOI: Khong mo duoc " << (baseDir / "manifest.csv") << ". Hay chay generate_tests.exe truoc.\n";
        return 1;
    }

    vector<ManifestEntry> entries;
    string line;
    getline(mf, line); // bo header
    while (getline(mf, line)) {
        if (line.empty()) continue;
        stringstream ss(line);
        ManifestEntry e;
        string nStr, seedStr;
        getline(ss, e.filename, ',');
        getline(ss, nStr, ',');
        getline(ss, e.scenario, ',');
        getline(ss, seedStr, ',');
        e.n = stoi(nStr);
        e.seed = stoull(seedStr);
        if (e.n <= maxN) entries.push_back(e);
    }
    mf.close();

    const vector<string> treeTypes = { "BST", "AVL", "Treap" };
    const uint64_t baseSeed = 12345ULL;
    vector<ResultRow> results;

    cout << "=== CHAY BENCHMARK TU THU MUC tests/ (maxN=" << maxN << ") ===\n";

    for (const auto& entry : entries) {
        vector<int> keys = readTestFile(baseDir / entry.filename);
        if (static_cast<int>(keys.size()) != entry.n) {
            cerr << "LOI: File " << entry.filename << " khong du " << entry.n << " khoa.\n";
            return 1;
        }

        double log2n = log2(static_cast<double>(entry.n));

        for (const string& tType : treeTypes) {
            int runs = defaultRuns;

            cout << "-> Dang chay [n=" << setw(6) << entry.n
                 << " | " << setw(10) << entry.scenario
                 << " | " << setw(5) << tType << "] (" << runs << " lan + warm-up)..." << flush;

            // Warm-up 1 lan
            {
                auto warm = makeTree(tType, baseSeed);
                for (int k : keys) warm->insert(k);
                warm->clear();
            }

            vector<double> timesMs, heights;
            timesMs.reserve(runs);
            heights.reserve(runs);
            bool allValid = true;

            for (int r = 0; r < runs; ++r) {
                uint64_t treapSeed = baseSeed + static_cast<uint64_t>(entry.n) * 100003ULL + static_cast<uint64_t>(r) * 7919ULL;
                auto tree = makeTree(tType, treapSeed);

                auto start = chrono::steady_clock::now();
                for (int k : keys) {
                    tree->insert(k);
                }
                auto end = chrono::steady_clock::now();

                double ms = chrono::duration<double, milli>(end - start).count();
                int h = tree->height();
                if (!Validator::checkInOrderStrict(*tree, entry.n) || !checkInv(*tree, tType)) {
                    allValid = false;
                }
                timesMs.push_back(ms);
                heights.push_back(static_cast<double>(h));
                tree->clear();
            }

            double avgT = calcMean(timesMs);
            double stdT = calcStdDev(timesMs, avgT);
            double avgH = calcMean(heights);
            double stdH = calcStdDev(heights, avgH);
            double ratio = (log2n > 0.0) ? (avgH / log2n) : 0.0;

            results.push_back({
                entry.n, log2n, entry.scenario, tType, runs,
                avgH, stdH, ratio, avgT, stdT, allValid
            });

            cout << fixed << setprecision(2)
                 << " h=" << avgH << " | t=" << avgT << " ms"
                 << (allValid ? " [OK]" : " [LOI]") << "\n" << flush;
        }
    }

    ofstream outCsv(outCsvPath);
    if (!outCsv.is_open()) {
        cerr << "LOI: Khong ghi duoc " << outCsvPath << "\n";
        return 1;
    }

    outCsv << "n,log2n,KichBan,LoaiCay,SoLanLap,ChieuCao_TB,DoLechChuan_H,h_div_log2n,ThoiGian_TB_ms,DoLechChuan_T_ms,HopLe\n";
    for (const auto& r : results) {
        outCsv << r.n << ","
               << fixed << setprecision(4) << r.log2n << ","
               << r.scenario << ","
               << r.treeName << ","
               << r.runs << ","
               << setprecision(2) << r.avgHeight << ","
               << setprecision(2) << r.stdHeight << ","
               << setprecision(4) << r.ratioHLog2 << ","
               << setprecision(4) << r.avgTimeMs << ","
               << setprecision(4) << r.stdTimeMs << ","
               << (r.allValid ? "TRUE" : "FALSE") << "\n";
    }
    outCsv.close();
    cout << "\n-> Da xuat ket qua CSV tai: " << outCsvPath << "\n";
    return 0;
}
