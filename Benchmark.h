#pragma once
#include "AVL.h"
#include "BST.h"
#include "DataGenerator.h"
#include "ITree.h"
#include "Treap.h"
#include "Validator.h"
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <numeric>
#include <string>
#include <vector>

using namespace std;

struct BenchmarkRow {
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

class Benchmark {
private:
    static double calcMean(const vector<double>& v) {
        if (v.empty())
            return 0.0;
        double sum = accumulate(v.begin(), v.end(), 0.0);
        return sum / static_cast<double>(v.size());
    }

    static double calcStdDev(const vector<double>& v, double mean) {
        if (v.size() <= 1)
            return 0.0;
        double sqSum = 0.0;
        for (double x : v) {
            double diff = x - mean;
            sqSum += diff * diff;
        }
        return sqrt(sqSum / static_cast<double>(v.size() - 1));
    }

    static unique_ptr<ITree> createTree(const string& treeType,
        uint64_t treapSeed) {
        if (treeType == "BST")
            return make_unique<BST>();
        if (treeType == "AVL")
            return make_unique<AVL>();
        if (treeType == "Treap")
            return make_unique<Treap>(treapSeed);
        return nullptr;
    }

    static bool checkInvariant(const ITree& tree, const string& treeType) {
        if (treeType == "BST") {
            return Validator::isBST(static_cast<const BST&>(tree));
        }
        if (treeType == "AVL") {
            return Validator::isAVL(static_cast<const AVL&>(tree));
        }
        if (treeType == "Treap") {
            return Validator::isHeap(static_cast<const Treap&>(tree));
        }
        return false;
    }

    static string scenarioName(Scenario sc) {
        switch (sc) {
        case Scenario::RandomPerm:
            return "Ngau nhien";
        case Scenario::SortedAsc:
            return "Tang dan";
        case Scenario::SortedDesc:
            return "Giam dan";
        }
        return "";
    }

public:
    static vector<BenchmarkRow>
        runFullMatrix(const string& csvOutputPath = "benchmark_results.csv",
            uint64_t baseSeed = 12345ULL, int defaultRuns = 5) {
        const vector<int> sizes = { 500,   1000,  2500,  5000,
                                   10000, 25000, 50000, 100000 };
        const vector<Scenario> scenarios = {
            Scenario::RandomPerm, Scenario::SortedAsc, Scenario::SortedDesc };
        const vector<string> treeTypes = { "BST", "AVL", "Treap" };

        vector<BenchmarkRow> results;

        cout << "\n=== BAT DAU CHAY THUC NGHIEM MA TRAN (Seed goc: " << baseSeed
            << ") ===" << endl;

        for (int n : sizes) {
            double log2n = log2(static_cast<double>(n));

            for (Scenario sc : scenarios) {
                string scName = scenarioName(sc);

                for (const string& tType : treeTypes) {
                    int runs = defaultRuns;

                    cout << "-> Dang do [n=" << setw(6) << n << " | " << setw(10)
                        << scName << " | " << setw(5) << tType << "] (" << runs
                        << " lan + warm-up)..." << flush;

                    // QU-10: Chay khoi dong 1 lan (bo ket qua) truoc khi do chinh thuc
                    {
                        uint64_t warmSeed = baseSeed + static_cast<uint64_t>(n) * 997ULL;
                        vector<int> warmData = DataGenerator::generate(n, sc, warmSeed);
                        auto warmTree = createTree(tType, warmSeed);
                        for (int k : warmData) {
                            warmTree->insert(k);
                        }
                        warmTree->clear();
                    }

                    vector<double> timesMs;
                    vector<double> heights;
                    timesMs.reserve(runs);
                    heights.reserve(runs);
                    bool allValid = true;

                    for (int r = 0; r < runs; ++r) {
                        uint64_t iterSeed = baseSeed +
                            static_cast<uint64_t>(n) * 100003ULL +
                            static_cast<uint64_t>(r) * 7919ULL;
                        vector<int> keys = DataGenerator::generate(n, sc, iterSeed);
                        auto tree = createTree(tType, iterSeed);

                        // QU-06: Chi bam gio quanh vong lap chen n khoa
                        auto start = chrono::steady_clock::now();
                        for (int k : keys) {
                            tree->insert(k);
                        }
                        auto end = chrono::steady_clock::now();

                        double elapsedMs =
                            chrono::duration<double, milli>(end - start).count();
                        int h = tree->height();

                        bool orderOk = Validator::checkInOrderStrict(*tree, n);
                        bool invOk = checkInvariant(*tree, tType);
                        if (!orderOk || !invOk) {
                            allValid = false;
                        }

                        timesMs.push_back(elapsedMs);
                        heights.push_back(static_cast<double>(h));

                        // FR-18: Giai phong cay an toan sau moi lan chay
                        tree->clear();
                    }

                    double avgTime = calcMean(timesMs);
                    double stdTime = calcStdDev(timesMs, avgTime);
                    double avgH = calcMean(heights);
                    double stdH = calcStdDev(heights, avgH);
                    double ratio = (log2n > 0.0) ? (avgH / log2n) : 0.0;

                    BenchmarkRow row{ n,    log2n, scName,  tType,   runs,    avgH,
                                     stdH, ratio, avgTime, stdTime, allValid };
                    results.push_back(row);

                    cout << fixed << setprecision(2) << " h=" << setw(7) << avgH
                        << " | h/log2n=" << setw(6) << ratio << " | t=" << setw(9)
                        << avgTime << " ms (sd=" << stdTime << ")"
                        << (allValid ? " [OK]" : " [LOI]") << endl;
                }
            }
        }

        // Ghi file CSV theo FR-19
        ofstream outCsv(csvOutputPath);
        if (outCsv.is_open()) {
            outCsv << "n,log2n,KichBan,LoaiCay,SoLanLap,ChieuCao_TB,DoLechChuan_H,h_"
                "div_log2n,ThoiGian_TB_ms,DoLechChuan_T_ms,HopLe\n";
            for (const auto& r : results) {
                outCsv << r.n << "," << fixed << setprecision(4) << r.log2n << ","
                    << r.scenario << "," << r.treeName << "," << r.runs << ","
                    << setprecision(2) << r.avgHeight << "," << setprecision(2)
                    << r.stdHeight << "," << setprecision(4) << r.ratioHLog2 << ","
                    << setprecision(4) << r.avgTimeMs << "," << setprecision(4)
                    << r.stdTimeMs << "," << (r.allValid ? "TRUE" : "FALSE") << "\n";
            }
            outCsv.close();
            cout << "\n-> Da xuat bang ket qua ra file: " << csvOutputPath << endl;
        }
        else {
            cout << "\n-> CANH BAO: Khong mo duoc file CSV '" << csvOutputPath
                << "' de ghi." << endl;
        }

        return results;
    }
};