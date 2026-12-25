#pragma once
#include "ITree.h"
#include <random>
#include <stack>
#include <queue>
#include <cstdint>

using namespace std;

struct TreapNode {
    int key;
    uint64_t priority;
    TreapNode* left;
    TreapNode* right;
    TreapNode(int k, uint64_t p) : key(k), priority(p), left(nullptr), right(nullptr) {}
};

class Treap : public ITree {
private:
    TreapNode* root = nullptr;
    int nodeCount = 0;
    mt19937_64 rng;
    bool hasFixedPriority = false;
    uint64_t fixedPriority = 0;

    uint64_t nextPriority() {
        if (hasFixedPriority) return fixedPriority;
        return rng();
    }

    // Xoay phai khi con trai co priority lon hon cha
    TreapNode* rotateRight(TreapNode* y) {
        TreapNode* x = y->left;
        TreapNode* T2 = x->right;

        x->right = y;
        y->left = T2;
        return x;
    }

    // Xoay trai khi con phai co priority lon hon cha
    TreapNode* rotateLeft(TreapNode* x) {
        TreapNode* y = x->right;
        TreapNode* T2 = y->left;

        y->left = x;
        x->right = T2;
        return y;
    }

    TreapNode* insertNode(TreapNode* node, int key, bool& inserted) {
        if (!node) {
            inserted = true;
            nodeCount++;
            return new TreapNode(key, nextPriority());
        }

        if (key < node->key) {
            node->left = insertNode(node->left, key, inserted);
            if (inserted && node->left && node->left->priority > node->priority) {
                node = rotateRight(node);
            }
        }
        else if (key > node->key) {
            node->right = insertNode(node->right, key, inserted);
            if (inserted && node->right && node->right->priority > node->priority) {
                node = rotateLeft(node);
            }
        }
        else {
            inserted = false; // QU-01
        }
        return node;
    }

    TreapNode* deleteNode(TreapNode* node, int key, bool& deleted) {
        if (!node) return nullptr;

        if (key < node->key) {
            node->left = deleteNode(node->left, key, deleted);
        }
        else if (key > node->key) {
            node->right = deleteNode(node->right, key, deleted);
        }
        else {
            deleted = true;
            if (!node->left && !node->right) {
                delete node;
                nodeCount--;
                return nullptr;
            }
            else if (!node->left) {
                TreapNode* r = node->right;
                delete node;
                nodeCount--;
                return r;
            }
            else if (!node->right) {
                TreapNode* l = node->left;
                delete node;
                nodeCount--;
                return l;
            }
            else {
                // Co 2 con: xoay nut xuong phia con co priority lon hon
                if (node->left->priority > node->right->priority) {
                    node = rotateRight(node);
                    node->right = deleteNode(node->right, key, deleted);
                }
                else {
                    node = rotateLeft(node);
                    node->left = deleteNode(node->left, key, deleted);
                }
            }
        }
        return node;
    }

public:
    explicit Treap(uint64_t seed = 12345ULL) : rng(seed) {}

    void setSeed(uint64_t seed) {
        hasFixedPriority = false;
        rng.seed(seed);
    }

    // Dung cho kiem thu xac dinh (TC-07, NFR-04)
    void setFixedPriorityForTest(uint64_t prio) {
        hasFixedPriority = true;
        fixedPriority = prio;
    }

    void clearFixedPriority() {
        hasFixedPriority = false;
    }

    ~Treap() override { clear(); }

    TreapNode* getRoot() const { return root; }

    string getName() const override { return "Treap"; }

    bool insert(int key) override {
        bool inserted = false;
        root = insertNode(root, key, inserted);
        return inserted;
    }

    bool search(int key) const override {
        TreapNode* curr = root;
        while (curr) {
            if (key == curr->key) return true;
            curr = (key < curr->key) ? curr->left : curr->right;
        }
        return false;
    }

    bool remove(int key) override {
        bool deleted = false;
        root = deleteNode(root, key, deleted);
        return deleted;
    }

    vector<int> preOrder() const override {
        vector<int> res;
        if (!root) return res;
        res.reserve(nodeCount);
        stack<TreapNode*> st;
        st.push(root);
        while (!st.empty()) {
            TreapNode* u = st.top(); st.pop();
            res.push_back(u->key);
            if (u->right) st.push(u->right);
            if (u->left) st.push(u->left);
        }
        return res;
    }

    vector<int> inOrder() const override {
        vector<int> res;
        res.reserve(nodeCount);
        stack<TreapNode*> st;
        TreapNode* curr = root;
        while (curr || !st.empty()) {
            while (curr) {
                st.push(curr);
                curr = curr->left;
            }
            curr = st.top(); st.pop();
            res.push_back(curr->key);
            curr = curr->right;
        }
        return res;
    }

    vector<int> postOrder() const override {
        vector<int> res;
        if (!root) return res;
        res.reserve(nodeCount);
        stack<TreapNode*> s1, s2;
        s1.push(root);
        while (!s1.empty()) {
            TreapNode* u = s1.top(); s1.pop();
            s2.push(u);
            if (u->left) s1.push(u->left);
            if (u->right) s1.push(u->right);
        }
        while (!s2.empty()) {
            res.push_back(s2.top()->key);
            s2.pop();
        }
        return res;
    }

    vector<int> levelOrder() const override {
        vector<int> res;
        if (!root) return res;
        res.reserve(nodeCount);
        queue<TreapNode*> q;
        q.push(root);
        while (!q.empty()) {
            TreapNode* u = q.front(); q.pop();
            res.push_back(u->key);
            if (u->left) q.push(u->left);
            if (u->right) q.push(u->right);
        }
        return res;
    }

    int height() const override {
        if (!root) return -1;
        queue<TreapNode*> q;
        q.push(root);
        int h = -1;
        while (!q.empty()) {
            int sz = (int)q.size();
            h++;
            for (int i = 0; i < sz; ++i) {
                TreapNode* u = q.front(); q.pop();
                if (u->left) q.push(u->left);
                if (u->right) q.push(u->right);
            }
        }
        return h;
    }

    int getSize() const override { return nodeCount; }

    void clear() override {
        if (!root) return;
        stack<TreapNode*> st;
        st.push(root);
        while (!st.empty()) {
            TreapNode* u = st.top(); st.pop();
            if (u->left) st.push(u->left);
            if (u->right) st.push(u->right);
            delete u;
        }
        root = nullptr;
        nodeCount = 0;
    }
};
