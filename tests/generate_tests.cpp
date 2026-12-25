#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cstdint>
#include <filesystem>
#include "../BaiTapLon/BaiTapLon/DataGenerator.h"

using namespace std;
namespace fs = std::filesystem;

static fs::path resolveBaseDir(const char* argv0) {
    error_code ec;
    fs::path p = fs::weakly_canonical(fs::path(argv0), ec);
    if (!ec && p.has_parent_path()) return p.parent_path();
    return fs::current_path();
}

static string buildFileName(int n, Scenario sc, uint64_t seed) {
    if (sc == Scenario::RandomPerm) {
        return "n" + to_string(n) + "_ngau_nhien_seed" + to_string(seed) + ".txt";
    }
    if (sc == Scenario::SortedAsc) {
        return "n" + to_string(n) + "_tang_dan.txt";
    }
    return "n" + to_string(n) + "_giam_dan.txt";
}

int main(int argc, char* argv[]) {
    fs::path baseDir = (argc > 0) ? resolveBaseDir(argv[0]) : fs::current_path();
    const uint64_t BASE_SEED = 12345ULL;
    const vector<int> sizes = { 500, 1000, 2500, 5000, 10000, 25000, 50000, 100000 };
    const vector<Scenario> scenarios = {
        Scenario::RandomPerm,
        Scenario::SortedAsc,
        Scenario::SortedDesc
    };

    ofstream manifest(baseDir / "manifest.csv");
    if (!manifest.is_open()) {
        cerr << "LOI: Khong tao duoc " << (baseDir / "manifest.csv") << "\n";
        return 1;
    }
    manifest << "filename,n,scenario,seed\n";

    cout << "=== SINH BO TEST VAO THU MUC tests/ (seed=" << BASE_SEED << ") ===\n";

    for (int n : sizes) {
        for (Scenario sc : scenarios) {
            uint64_t seed = (sc == Scenario::RandomPerm)
                ? (BASE_SEED + static_cast<uint64_t>(n))
                : 0ULL;

            vector<int> data = DataGenerator::generate(n, sc, seed);
            string fileName = buildFileName(n, sc, seed);

            ofstream out(baseDir / fileName);
            if (!out.is_open()) {
                cerr << "LOI: Khong ghi duoc file " << (baseDir / fileName) << "\n";
                return 1;
            }

            for (size_t i = 0; i < data.size(); ++i) {
                out << data[i] << ((i + 1) % 20 == 0 || i + 1 == data.size() ? '\n' : ' ');
            }
            out.close();

            string scLabel = (sc == Scenario::RandomPerm)
                ? "Ngau nhien"
                : (sc == Scenario::SortedAsc ? "Tang dan" : "Giam dan");
            manifest << fileName << "," << n << "," << scLabel << "," << seed << "\n";

            cout << "  + Da tao: " << fileName << " (" << n << " khoa, " << scLabel << ")\n";
        }
    }

    manifest.close();
    cout << "-> Hoan tat sinh " << (sizes.size() * scenarios.size()) << " bo test va manifest.csv\n";
    return 0;
}
