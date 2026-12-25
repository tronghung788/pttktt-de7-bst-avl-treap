#pragma once
#include "ITree.h"
#include <algorithm>
#include <stack>
#include <queue>

using namespace std;

struct AVLNode {
    int key;
    int height;
    AVLNode* left;
    AVLNode* right;
    AVLNode(int k) : key(k), height(0), left(nullptr), right(nullptr) {}
};

class AVL : public ITree {
private:
    AVLNode* root = nullptr;
    int nodeCount = 0;

    int nodeHeight(AVLNode* n) const {
        return n ? n->height : -1;
    }

    void updateHeight(AVLNode* n) {
        if (n) {
            n->height = 1 + max(nodeHeight(n->left), nodeHeight(n->right));
        }
    }

    int getBF(AVLNode* n) const {
        return n ? (nodeHeight(n->left) - nodeHeight(n->right)) : 0;
    }

    // Xoay phai (LL)
    AVLNode* rotateRight(AVLNode* y) {
        AVLNode* x = y->left;
        AVLNode* T2 = x->right;

        x->right = y;
        y->left = T2;

        updateHeight(y);
        updateHeight(x);
        return x;
    }

    // Xoay trai (RR)
    AVLNode* rotateLeft(AVLNode* x) {
        AVLNode* y = x->right;
        AVLNode* T2 = y->left;

        y->left = x;
        x->right = T2;

        updateHeight(x);
        updateHeight(y);
        return y;
    }

    AVLNode* rebalance(AVLNode* node) {
        if (!node) return nullptr;
        updateHeight(node);
        int bf = getBF(node);

        // Lech trai (BF > 1)
        if (bf > 1) {
            if (getBF(node->left) < 0) {
                node->left = rotateLeft(node->left); // LR
            }
            return rotateRight(node); // LL
        }

        // Lech phai (BF < -1)
        if (bf < -1) {
            if (getBF(node->right) > 0) {
                node->right = rotateRight(node->right); // RL
            }
            return rotateLeft(node); // RR
        }

        return node;
    }

    AVLNode* insertNode(AVLNode* node, int key, bool& inserted) {
        if (!node) {
            inserted = true;
            nodeCount++;
            return new AVLNode(key);
        }
        if (key < node->key) {
            node->left = insertNode(node->left, key, inserted);
        }
        else if (key > node->key) {
            node->right = insertNode(node->right, key, inserted);
        }
        else {
            inserted = false; // QU-01: khoa trung khong chen
            return node;
        }
        return rebalance(node);
    }

    AVLNode* minValueNode(AVLNode* node) const {
        AVLNode* curr = node;
        while (curr && curr->left) {
            curr = curr->left;
        }
        return curr;
    }

    AVLNode* deleteNode(AVLNode* node, int key, bool& deleted) {
        if (!node) return nullptr;

        if (key < node->key) {
            node->left = deleteNode(node->left, key, deleted);
        }
        else if (key > node->key) {
            node->right = deleteNode(node->right, key, deleted);
        }
        else {
            deleted = true;
            if (!node->left || !node->right) {
                AVLNode* temp = node->left ? node->left : node->right;
                delete node;
                nodeCount--;
                return temp;
            }
            else {
                // QU-04: thay bang nut ke vi nho nhat ben phai
                AVLNode* succ = minValueNode(node->right);
                node->key = succ->key;
                bool dummy = false;
                node->right = deleteNode(node->right, succ->key, dummy);
            }
        }

        return rebalance(node);
    }

public:
    ~AVL() override { clear(); }

    AVLNode* getRoot() const { return root; }

    string getName() const override { return "AVL"; }

    bool insert(int key) override {
        bool inserted = false;
        root = insertNode(root, key, inserted);
        return inserted;
    }

    bool search(int key) const override {
        AVLNode* curr = root;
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
        stack<AVLNode*> st;
        st.push(root);
        while (!st.empty()) {
            AVLNode* u = st.top(); st.pop();
            res.push_back(u->key);
            if (u->right) st.push(u->right);
            if (u->left) st.push(u->left);
        }
        return res;
    }

    vector<int> inOrder() const override {
        vector<int> res;
        res.reserve(nodeCount);
        stack<AVLNode*> st;
        AVLNode* curr = root;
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
        stack<AVLNode*> s1, s2;
        s1.push(root);
        while (!s1.empty()) {
            AVLNode* u = s1.top(); s1.pop();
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
        queue<AVLNode*> q;
        q.push(root);
        while (!q.empty()) {
            AVLNode* u = q.front(); q.pop();
            res.push_back(u->key);
            if (u->left) q.push(u->left);
            if (u->right) q.push(u->right);
        }
        return res;
    }

    int height() const override {
        return nodeHeight(root);
    }

    int getSize() const override { return nodeCount; }

    void clear() override {
        if (!root) return;
        stack<AVLNode*> st;
        st.push(root);
        while (!st.empty()) {
            AVLNode* u = st.top(); st.pop();
            if (u->left) st.push(u->left);
            if (u->right) st.push(u->right);
            delete u;
        }
        root = nullptr;
        nodeCount = 0;
    }
};