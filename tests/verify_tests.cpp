#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <memory>
#include <cassert>
#include <filesystem>
#include "../BaiTapLon/BaiTapLon/ITree.h"
#include "../BaiTapLon/BaiTapLon/BST.h"
#include "../BaiTapLon/BaiTapLon/AVL.h"
#include "../BaiTapLon/BaiTapLon/Treap.h"
#include "../BaiTapLon/BaiTapLon/Validator.h"

using namespace std;
namespace fs = std::filesystem;

static fs::path resolveBaseDir(const char* argv0) {
    error_code ec;
    fs::path p = fs::weakly_canonical(fs::path(argv0), ec);
    if (!ec && p.has_parent_path()) return p.parent_path();
    return fs::current_path();
}

static vector<int> loadKeysFromFile(const fs::path& path) {
    ifstream in(path);
    assert(in.is_open() && "Khong mo duoc file test");
    vector<int> keys;
    int x;
    while (in >> x) keys.push_back(x);
    return keys;
}

static void verifySmallKnownTest(const fs::path& baseDir) {
    vector<int> keys = loadKeysFromFile(baseDir / "small_known.txt");
    assert((keys == vector<int>{10, 20, 30, 40, 50, 25, 5}));

    // 1. BST
    BST bst;
    for (int k : keys) assert(bst.insert(k));
    assert(!bst.insert(25)); // khoa trung khong chen
    assert(bst.getSize() == 7 && bst.height() == 4);
    assert(Validator::isBST(bst));
    assert(bst.search(25) && !bst.search(99));
    assert((bst.preOrder() == vector<int>{10, 5, 20, 30, 25, 40, 50}));
    assert((bst.inOrder() == vector<int>{5, 10, 20, 25, 30, 40, 50}));
    assert((bst.postOrder() == vector<int>{5, 25, 50, 40, 30, 20, 10}));
    assert((bst.levelOrder() == vector<int>{10, 5, 20, 30, 25, 40, 50}));
    assert(bst.remove(20) && !bst.remove(99));
    assert(bst.getSize() == 6 && bst.height() == 3 && Validator::isBST(bst));
    assert((bst.preOrder() == vector<int>{10, 5, 30, 25, 40, 50}));
    assert((bst.inOrder() == vector<int>{5, 10, 25, 30, 40, 50}));
    assert((bst.postOrder() == vector<int>{5, 25, 50, 40, 30, 10}));
    assert((bst.levelOrder() == vector<int>{10, 5, 30, 25, 40, 50}));

    // 2. AVL
    AVL avl;
    for (int k : keys) assert(avl.insert(k));
    assert(!avl.insert(10));
    assert(avl.getSize() == 7 && avl.height() == 3);
    assert(Validator::isAVL(avl));
    assert(avl.search(25) && !avl.search(99));
    assert((avl.preOrder() == vector<int>{30, 20, 10, 5, 25, 40, 50}));
    assert((avl.inOrder() == vector<int>{5, 10, 20, 25, 30, 40, 50}));
    assert((avl.postOrder() == vector<int>{5, 10, 25, 20, 50, 40, 30}));
    assert((avl.levelOrder() == vector<int>{30, 20, 40, 10, 25, 50, 5}));
    assert(avl.remove(20));
    assert(avl.getSize() == 6 && avl.height() == 2 && Validator::isAVL(avl));
    assert((avl.preOrder() == vector<int>{30, 10, 5, 25, 40, 50}));
    assert((avl.inOrder() == vector<int>{5, 10, 25, 30, 40, 50}));
    assert((avl.postOrder() == vector<int>{5, 25, 10, 50, 40, 30}));
    assert((avl.levelOrder() == vector<int>{30, 10, 40, 5, 25, 50}));

    // 3. Treap (seed = 12345)
    Treap treap(12345ULL);
    for (int k : keys) assert(treap.insert(k));
    assert(!treap.insert(50));
    assert(treap.getSize() == 7 && treap.height() == 3);
    assert(Validator::isHeap(treap));
    assert(treap.search(25) && !treap.search(99));
    assert((treap.preOrder() == vector<int>{30, 20, 10, 5, 25, 50, 40}));
    assert((treap.inOrder() == vector<int>{5, 10, 20, 25, 30, 40, 50}));
    assert((treap.postOrder() == vector<int>{5, 10, 25, 20, 40, 50, 30}));
    assert((treap.levelOrder() == vector<int>{30, 20, 50, 10, 25, 40, 5}));
    assert(treap.remove(20));
    assert(treap.getSize() == 6 && treap.height() == 2 && Validator::isHeap(treap));
    assert((treap.preOrder() == vector<int>{30, 10, 5, 25, 50, 40}));
    assert((treap.inOrder() == vector<int>{5, 10, 25, 30, 40, 50}));
    assert((treap.postOrder() == vector<int>{5, 25, 10, 40, 50, 30}));
    assert((treap.levelOrder() == vector<int>{30, 10, 50, 5, 25, 40}));

    cout << "[PASS] Bo test nho co dap an da biet (small_known.txt): BST / AVL / Treap\n";
}

static void verifyEdgeCases() {
    // Cay rong & 1 nut
    for (int kind = 0; kind < 3; ++kind) {
        unique_ptr<ITree> t;
        if (kind == 0) t = make_unique<BST>();
        else if (kind == 1) t = make_unique<AVL>();
        else t = make_unique<Treap>(12345ULL);

        assert(t->getSize() == 0 && t->height() == -1);
        assert(!t->search(42) && !t->remove(42));
        assert(t->inOrder().empty() && t->preOrder().empty() && t->postOrder().empty() && t->levelOrder().empty());

        assert(t->insert(42));
        assert(t->getSize() == 1 && t->height() == 0 && t->search(42));
        assert(t->remove(42));
        assert(t->getSize() == 0 && t->height() == -1 && !t->search(42));

        // Khoa am, so 0 va clear() roi chen lai
        for (int x : { 0, -50, 50, -25, 25 }) assert(t->insert(x));
        assert(Validator::checkInOrderStrict(*t, 5));
        assert((t->inOrder() == vector<int>{ -50, -25, 0, 25, 50 }));
        assert(t->remove(0)); // xoa nut goc 2 con
        assert(Validator::checkInOrderStrict(*t, 4));
        t->clear();
        assert(t->getSize() == 0 && t->height() == -1);
        assert(t->insert(7) && t->getSize() == 1 && t->height() == 0);
    }

    // Kiem tra ca 4 phep xoay AVL (LL, RR, LR, RL)
    auto checkAVLSeq = [](const vector<int>& seq, const vector<int>& expectedPre) {
        AVL a;
        for (int x : seq) assert(a.insert(x));
        assert(Validator::isAVL(a));
        assert(a.preOrder() == expectedPre);
    };
    checkAVLSeq({ 30, 20, 10 }, { 20, 10, 30 }); // LL
    checkAVLSeq({ 10, 20, 30 }, { 20, 10, 30 }); // RR
    checkAVLSeq({ 30, 10, 20 }, { 20, 10, 30 }); // LR
    checkAVLSeq({ 10, 30, 20 }, { 20, 10, 30 }); // RL

    // Kiem tra xoa goc & xoa cac loai nut tren Treap voi priority co dinh
    Treap fixedTreap;
    fixedTreap.setFixedPriorityForTest(100ULL);
    for (int x : { 50, 30, 70, 20, 40, 60, 80 }) assert(fixedTreap.insert(x));
    assert(Validator::isHeap(fixedTreap));
    assert(fixedTreap.remove(50) && fixedTreap.remove(20) && fixedTreap.remove(70));
    assert(Validator::checkInOrderStrict(fixedTreap, 4) && Validator::isHeap(fixedTreap));
    fixedTreap.clearFixedPriority();

    cout << "[PASS] Cac ca bien (cay rong, 1 nut, xoay AVL LL/RR/LR/RL, Treap co dinh priority)\n";
}

static void verifyDatasetFiles(const fs::path& baseDir) {
    ifstream mf(baseDir / "manifest.csv");
    assert(mf.is_open() && "Khong mo duoc manifest.csv");
    string line;
    getline(mf, line); // bo dong header

    int checked = 0;
    while (getline(mf, line)) {
        if (line.empty()) continue;
        stringstream ss(line);
        string fname, nStr, scLabel, seedStr;
        getline(ss, fname, ',');
        getline(ss, nStr, ',');
        getline(ss, scLabel, ',');
        getline(ss, seedStr, ',');

        int expectedN = stoi(nStr);
        vector<int> keys = loadKeysFromFile(baseDir / fname);
        assert(static_cast<int>(keys.size()) == expectedN);

        if (scLabel == "Tang dan") {
            for (int i = 0; i < expectedN; ++i) assert(keys[i] == i + 1);
        }
        else if (scLabel == "Giam dan") {
            for (int i = 0; i < expectedN; ++i) assert(keys[i] == expectedN - i);
        }

        // Kiem tra BST voi n <= 10000 (tranh mat nhieu phut cho BST lech 50k/100k)
        if (expectedN <= 10000) {
            BST bst;
            for (int k : keys) bst.insert(k);
            assert(Validator::checkInOrderStrict(bst, expectedN) && Validator::isBST(bst));
        }

        // Kiem tra AVL va Treap tren toan bo 15 tep va xac nhan la hoan vi du 1..n
        AVL avl;
        Treap treap(12345ULL);
        for (int k : keys) {
            avl.insert(k);
            treap.insert(k);
        }
        assert(Validator::checkInOrderStrict(avl, expectedN) && Validator::isAVL(avl));
        vector<int> sorted = avl.inOrder();
        assert(sorted.front() == 1 && sorted.back() == expectedN);
        assert(Validator::checkInOrderStrict(treap, expectedN) && Validator::isHeap(treap));
        checked++;
    }

    assert(checked > 0);
    cout << "[PASS] Da kiem tra toan ven " << checked << " tep du lieu trong manifest.csv\n";
}

int main(int argc, char* argv[]) {
    fs::path baseDir = (argc > 0) ? resolveBaseDir(argv[0]) : fs::current_path();
    verifySmallKnownTest(baseDir);
    verifyEdgeCases();
    verifyDatasetFiles(baseDir);
    cout << "=== TAT CA KIEM THU DEU DAT ===\n";
    return 0;
}
