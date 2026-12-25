#pragma once
#include <vector>
#include <random>
#include <numeric>
#include <algorithm>
#include <cstdint>

using namespace std;

enum class Scenario {
    RandomPerm,
    SortedAsc,
    SortedDesc
};

class DataGenerator {
public:
    static vector<int> generate(int n, Scenario scenario, uint64_t seed) {
        vector<int> data(n);
        iota(data.begin(), data.end(), 1); // 1 .. n

        if (scenario == Scenario::RandomPerm) {
            mt19937_64 rng(seed);
            for (int i = n - 1; i > 0; --i) {
                uniform_int_distribution<int> dist(0, i);
                int j = dist(rng);
                swap(data[i], data[j]);
            }
        }
        else if (scenario == Scenario::SortedDesc) {
            reverse(data.begin(), data.end()); // n .. 1
        }
        return data;
    }
};