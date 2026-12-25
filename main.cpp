#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <stack>
#include <limits>
#include <memory>
#include <filesystem>
#include <algorithm>
#include "ITree.h"
#include "BST.h"
#include "AVL.h"
#include "Treap.h"
#include "Validator.h"
#include "Benchmark.h"

using namespace std;
namespace fs = std::filesystem;

void resetCin() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

bool readInt(const string& prompt, int& outVal) {
    cout << prompt;
    if (cin >> outVal) {
        return true;
    }
    resetCin();
    cout << "  -> Loi: Vui long nhap so nguyen hop le!" << endl;
    return false;
}

template <typename NodePtr>
void printTreeGeneric(NodePtr root, const string& prefix = "", bool isRight = false, bool isRoot = true) {
    if (!root) {
        if (isRoot) cout << "  (Cay dang rong)" << endl;
        return;
    }
    struct Frame {
        NodePtr n;
        string p;
        bool r;
        bool rootFlag;
    };
    stack<Frame> st;
    st.push({ root, prefix, isRight, isRoot });
    while (!st.empty()) {
        Frame curr = st.top();
        st.pop();
        cout << "  " << curr.p;
        if (curr.rootFlag) cout << "[ROOT] ";
        else cout << (curr.r ? "|--R--> " : "|--L--> ");
        cout << curr.n->key << endl;

        string nextP = curr.p + (curr.rootFlag ? "    " : "|   ");
        if (curr.n->left) st.push({ curr.n->left, nextP, false, false });
        if (curr.n->right) st.push({ curr.n->right, nextP, true, false });
    }
}

void printTreeByType(const ITree& tree, int treeChoice) {
    if (treeChoice == 1) {
        printTreeGeneric(static_cast<const BST&>(tree).getRoot());
    }
    else if (treeChoice == 2) {
        printTreeGeneric(static_cast<const AVL&>(tree).getRoot());
    }
    else {
        printTreeGeneric(static_cast<const Treap&>(tree).getRoot());
    }
}

bool checkTreeInvariant(const ITree& tree, int treeChoice) {
    if (treeChoice == 1) {
        return Validator::isBST(static_cast<const BST&>(tree));
    }
    else if (treeChoice == 2) {
        return Validator::isAVL(static_cast<const AVL&>(tree));
    }
    else {
        return Validator::isHeap(static_cast<const Treap&>(tree));
    }
}

void printVector(const string& label, const vector<int>& v) {
    cout << label << ": ";
    if (v.empty()) {
        cout << "(cay rong)" << endl;
        return;
    }
    for (size_t i = 0; i < v.size(); ++i) {
        cout << v[i] << (i + 1 < v.size() ? ", " : "");
    }
    cout << endl;
}

unique_ptr<ITree> makeTreeByChoice(int treeChoice) {
    if (treeChoice == 2) return make_unique<AVL>();
    if (treeChoice == 3) return make_unique<Treap>(12345ULL);
    return make_unique<BST>();
}

struct PresetFile {
    string label;
    fs::path path;
};

fs::path findProjectRoot(const char* argv0) {
    vector<fs::path> starts = { fs::current_path() };
    if (argv0 && *argv0) {
        error_code ec;
        fs::path exePath = fs::weakly_canonical(fs::path(argv0), ec);
        if (!ec && exePath.has_parent_path()) {
            starts.push_back(exePath.parent_path());
        }
    }
    for (const fs::path& start : starts) {
        fs::path cur = start;
        for (int depth = 0; depth < 6; ++depth) {
            error_code ec;
            if (fs::exists(cur / "tests" / "small_known.txt", ec) ||
                fs::exists(cur / "data.txt", ec)) {
                return cur;
            }
            if (!cur.has_parent_path() || cur.parent_path() == cur) break;
            cur = cur.parent_path();
        }
    }
    return fs::current_path();
}

int extractLeadingNumber(const string& name) {
    if (name.size() < 2 || name[0] != 'n') return INT_MAX;
    size_t i = 1;
    while (i < name.size() && isdigit(static_cast<unsigned char>(name[i]))) ++i;
    if (i == 1) return INT_MAX;
    return stoi(name.substr(1, i - 1));
}

vector<PresetFile> collectPresetFiles(const fs::path& projectRoot) {
    vector<PresetFile> presets;
    error_code ec;

    auto addIfExists = [&](const fs::path& p, const string& label) {
        if (fs::exists(p, ec) && fs::is_regular_file(p, ec)) {
            presets.push_back({ label, p });
        }
        };

    addIfExists(projectRoot / "tests" / "small_known.txt", "tests/small_known.txt (7 khoa mau)");
    addIfExists(projectRoot / "data.txt", "data.txt (100 khoa ngau nhien phan biet)");
    addIfExists(projectRoot / "input.txt", "input.txt (100 so, co 5 khoa trung)");

    fs::path testsDir = projectRoot / "tests";
    if (fs::exists(testsDir, ec) && fs::is_directory(testsDir, ec)) {
        vector<fs::path> testDatasets;
        for (const auto& entry : fs::directory_iterator(testsDir, ec)) {
            if (!entry.is_regular_file(ec)) continue;
            string fname = entry.path().filename().string();
            if (entry.path().extension() == ".txt" && !fname.empty() && fname[0] == 'n') {
                testDatasets.push_back(entry.path());
            }
        }
        sort(testDatasets.begin(), testDatasets.end(), [](const fs::path& a, const fs::path& b) {
            string na = a.filename().string();
            string nb = b.filename().string();
            int ka = extractLeadingNumber(na);
            int kb = extractLeadingNumber(nb);
            if (ka != kb) return ka < kb;
            return na < nb;
            });
        for (const fs::path& p : testDatasets) {
            presets.push_back({ "tests/" + p.filename().string(), p });
        }
    }

    return presets;
}

fs::path resolveUserFilePath(const string& rawInput, const fs::path& projectRoot) {
    fs::path p(rawInput);
    error_code ec;
    if (p.is_absolute() || fs::exists(p, ec)) return p;
    if (fs::exists(projectRoot / p, ec)) return projectRoot / p;
    if (fs::exists(projectRoot / "tests" / p, ec)) return projectRoot / "tests" / p;
    return p;
}

void importKeysFromFile(const fs::path& filePath, ITree& tree, int treeChoice) {
    ifstream inFile(filePath);
    if (!inFile.is_open()) {
        cout << "  -> LOI: Khong mo duoc file '" << filePath.string() << "'!" << endl;
        return;
    }

    int x, totalRead = 0, insertedCount = 0;
    while (inFile >> x) {
        totalRead++;
        if (tree.insert(x)) insertedCount++;
    }
    inFile.close();

    if (totalRead == 0) {
        cout << "  -> File rong hoac khong chua so nguyen hop le!" << endl;
    }
    else {
        cout << "\n--- HOAN TAT IMPORT (" << filePath.filename().string() << "): Doc " << totalRead
            << " so, chen thanh cong " << insertedCount << " nut (Tong nut: " << tree.getSize()
            << ", Chieu cao: " << tree.height() << ") ---" << endl;
        printTreeByType(tree, treeChoice);
    }
}

void handleImportMenu(ITree& tree, int treeChoice, const fs::path& projectRoot) {
    cout << "\n--- CHON CACH IMPORT DANH SACH KHOA ---" << endl;
    cout << "1. Tu nhap ten file hoac duong dan file (.txt)" << endl;
    cout << "2. Chon danh sach khoa co san trong chuong trinh" << endl;
    cout << "0. Quay lai menu chinh" << endl;

    int mode = 0;
    if (!readInt("Chon cach import: ", mode) || mode == 0) {
        return;
    }

    if (mode == 1) {
        string filePath;
        cout << "Nhap ten file hoac duong dan day du (.txt): ";
        cin >> ws;
        getline(cin, filePath);

        if (filePath.size() >= 2 && filePath.front() == '"' && filePath.back() == '"') {
            filePath = filePath.substr(1, filePath.size() - 2);
        }

        fs::path resolved = resolveUserFilePath(filePath, projectRoot);
        importKeysFromFile(resolved, tree, treeChoice);
    }
    else if (mode == 2) {
        vector<PresetFile> presets = collectPresetFiles(projectRoot);
        if (presets.empty()) {
            cout << "  -> Khong tim thay file danh sach co san nao." << endl;
            return;
        }

        cout << "\n--- DANH SACH FILE CO SAN ---" << endl;
        for (size_t i = 0; i < presets.size(); ++i) {
            cout << "  " << (i + 1) << ". " << presets[i].label << endl;
        }
        cout << "  0. Quay lai" << endl;

        int pick = 0;
        if (!readInt("Chon danh sach (0 - " + to_string(presets.size()) + "): ", pick) || pick == 0) {
            return;
        }
        if (pick < 1 || pick > static_cast<int>(presets.size())) {
            cout << "  -> Lua chon khong hop le." << endl;
            return;
        }

        importKeysFromFile(presets[pick - 1].path, tree, treeChoice);
    }
    else {
        cout << "  -> Lua chon khong hop le." << endl;
    }
}

void showMenu(const string& activeTreeName) {
    cout << "\n================ MENU CAY [" << activeTreeName << "] ================" << endl;
    cout << "1. Import danh sach khoa tu file (.txt) & hien thi cay" << endl;
    cout << "2. Tim kiem mot khoa" << endl;
    cout << "3. Xoa mot khoa" << endl;
    cout << "4. Hien thi hinh dang cay (nhanh trai / phai)" << endl;
    cout << "5. Xem thong tin cay & 4 phep duyet" << endl;
    cout << "6. Test chiu tai N = 100.000 khoa tang dan (cay hien tai)" << endl;
    cout << "7. Xoa toan bo cay (Reset)" << endl;
    cout << "8. Chay thuc nghiem tu dong (BST / AVL / Treap -> CSV)" << endl;
    cout << "9. Doi loai cay dang thao tac (1: BST, 2: AVL, 3: Treap)" << endl;
    cout << "0. Thoat" << endl;
    cout << "Chon chuc nang: ";
}

int main(int argc, char* argv[]) {
    fs::path projectRoot = findProjectRoot(argc > 0 ? argv[0] : nullptr);
    int treeChoice = 1;
    auto tree = makeTreeByChoice(treeChoice);
    int choice;

    while (true) {
        showMenu(tree->getName());
        if (!(cin >> choice)) {
            resetCin();
            cout << "Vui long nhap so (0 - 9)!" << endl;
            continue;
        }

        if (choice == 0) {
            cout << "Da thoat chuong trinh." << endl;
            break;
        }
        else if (choice == 1) {
            handleImportMenu(*tree, treeChoice, projectRoot);
        }
        else if (choice == 2) {
            int x;
            if (!readInt("Nhap khoa can tim: ", x)) continue;
            cout << "  -> Ket qua tim kiem [" << x << "] tren " << tree->getName() << ": "
                << (tree->search(x) ? "TIM THAY" : "KHONG TIM THAY") << endl;
        }
        else if (choice == 3) {
            int x;
            if (!readInt("Nhap khoa can xoa: ", x)) continue;
            if (tree->remove(x)) {
                cout << "  -> Da xoa [" << x << "] | So nut con lai: " << tree->getSize()
                    << " | Chieu cao moi: " << tree->height() << endl;
                cout << "  -> Kiem tra bat bien: "
                    << (checkTreeInvariant(*tree, treeChoice) ? "HOP LE" : "LOI") << endl;
                printTreeByType(*tree, treeChoice);
            }
            else {
                cout << "  -> Khong tim thay khoa [" << x << "] (cay giu nguyen)." << endl;
            }
        }
        else if (choice == 4) {
            cout << "\n--- CAU TRUC CAY " << tree->getName() << " HIEN TAI ---" << endl;
            printTreeByType(*tree, treeChoice);
        }
        else if (choice == 5) {
            cout << "  - Loai cay    : " << tree->getName() << endl;
            cout << "  - Tong so nut : " << tree->getSize() << endl;
            cout << "  - Chieu cao   : " << tree->height() << " (cay rong = -1)" << endl;
            cout << "  - Hop le      : " << (checkTreeInvariant(*tree, treeChoice) ? "CO" : "KHONG") << endl;
            printVector("  - Pre-order   ", tree->preOrder());
            printVector("  - In-order    ", tree->inOrder());
            printVector("  - Post-order  ", tree->postOrder());
            printVector("  - Level-order ", tree->levelOrder());
        }
        else if (choice == 6) {
            const int N = 100000;
            auto testTree = makeTreeByChoice(treeChoice);
            cout << "Dang chen 1 -> " << N << " vao " << testTree->getName() << "..." << endl;
            for (int i = 1; i <= N; ++i) {
                testTree->insert(i);
            }
            cout << "  -> So nut: " << testTree->getSize()
                << " | Chieu cao: " << testTree->height() << endl;
            cout << "  -> In-order tang dan du " << N << " khoa: "
                << (Validator::checkInOrderStrict(*testTree, N) ? "DAT" : "LOI") << endl;
            cout << "  -> Bat bien cay: "
                << (checkTreeInvariant(*testTree, treeChoice) ? "HOP LE" : "LOI") << endl;
            testTree->clear();
            cout << "  -> Da giai phong " << N << " nut an toan." << endl;
        }
        else if (choice == 7) {
            tree->clear();
            cout << "  -> Da xoa sach cay (So nut = 0, Chieu cao = -1)." << endl;
        }
        else if (choice == 8) {
            Benchmark::runFullMatrix("benchmark_results.csv", 12345ULL, 5);
        }
        else if (choice == 9) {
            int nextChoice;
            if (!readInt("Chon loai cay (1: BST, 2: AVL, 3: Treap): ", nextChoice) ||
                nextChoice < 1 || nextChoice > 3) {
                cout << "  -> Lua chon khong hop le." << endl;
                continue;
            }
            treeChoice = nextChoice;
            tree = makeTreeByChoice(treeChoice);
            cout << "  -> Da chuyen sang cay " << tree->getName() << "." << endl;
        }
        else {
            cout << "Lua chon khong hop le, vui long nhap lai." << endl;
        }
    }

    return 0;
}