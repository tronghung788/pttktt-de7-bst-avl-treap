#pragma once
#include "ITree.h"
#include <stack>
#include <queue>

using namespace std;

struct BSTNode {
    int key;
    BSTNode* left;
    BSTNode* right;
    BSTNode(int k) : key(k), left(nullptr), right(nullptr) {}
};

class BST : public ITree {
private:
    BSTNode* root = nullptr;
    int nodeCount = 0;

public:
    ~BST() override { clear(); }

    BSTNode* getRoot() const { return root; }

    string getName() const override { return "BST"; }

    bool insert(int key) override {
        if (!root) {
            root = new BSTNode(key);
            nodeCount = 1;
            return true;
        }
        BSTNode* curr = root;
        BSTNode* parent = nullptr;
        while (curr) {
            parent = curr;
            if (key == curr->key) return false;
            curr = (key < curr->key) ? curr->left : curr->right;
        }
        if (key < parent->key) parent->left = new BSTNode(key);
        else parent->right = new BSTNode(key);
        nodeCount++;
        return true;
    }

    bool search(int key) const override {
        BSTNode* curr = root;
        while (curr) {
            if (key == curr->key) return true;
            curr = (key < curr->key) ? curr->left : curr->right;
        }
        return false;
    }

    bool remove(int key) override {
        BSTNode* curr = root;
        BSTNode* parent = nullptr;

        while (curr && curr->key != key) {
            parent = curr;
            curr = (key < curr->key) ? curr->left : curr->right;
        }
        if (!curr) return false;

        if (curr->left && curr->right) {
            BSTNode* succParent = curr;
            BSTNode* succ = curr->right;
            while (succ->left) {
                succParent = succ;
                succ = succ->left;
            }
            curr->key = succ->key;
            parent = succParent;
            curr = succ;
        }

        BSTNode* child = (curr->left) ? curr->left : curr->right;
        if (!parent) {
            root = child;
        }
        else if (parent->left == curr) {
            parent->left = child;
        }
        else {
            parent->right = child;
        }
        delete curr;
        nodeCount--;
        return true;
    }

    vector<int> preOrder() const override {
        vector<int> res;
        if (!root) return res;
        res.reserve(nodeCount);
        stack<BSTNode*> st;
        st.push(root);
        while (!st.empty()) {
            BSTNode* u = st.top(); st.pop();
            res.push_back(u->key);
            if (u->right) st.push(u->right);
            if (u->left) st.push(u->left);
        }
        return res;
    }

    vector<int> inOrder() const override {
        vector<int> res;
        res.reserve(nodeCount);
        stack<BSTNode*> st;
        BSTNode* curr = root;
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
        stack<BSTNode*> s1, s2;
        s1.push(root);
        while (!s1.empty()) {
            BSTNode* u = s1.top(); s1.pop();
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
        queue<BSTNode*> q;
        q.push(root);
        while (!q.empty()) {
            BSTNode* u = q.front(); q.pop();
            res.push_back(u->key);
            if (u->left) q.push(u->left);
            if (u->right) q.push(u->right);
        }
        return res;
    }

    int height() const override {
        if (!root) return -1;
        queue<BSTNode*> q;
        q.push(root);
        int h = -1;
        while (!q.empty()) {
            int levelSize = (int)q.size();
            h++;
            for (int i = 0; i < levelSize; ++i) {
                BSTNode* u = q.front(); q.pop();
                if (u->left) q.push(u->left);
                if (u->right) q.push(u->right);
            }
        }
        return h;
    }

    int getSize() const override { return nodeCount; }

    void clear() override {
        if (!root) return;
        stack<BSTNode*> st;
        st.push(root);
        while (!st.empty()) {
            BSTNode* u = st.top(); st.pop();
            if (u->left) st.push(u->left);
            if (u->right) st.push(u->right);
            delete u;
        }
        root = nullptr;
        nodeCount = 0;
    }
};