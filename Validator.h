#pragma once
#include "ITree.h"
#include "BST.h"
#include "AVL.h"
#include "Treap.h"
#include <climits>
#include <stack>
#include <algorithm>

using namespace std;

struct BSTNodeRange {
    BSTNode* node;
    long long minVal;
    long long maxVal;
};

struct AVLNodeRange {
    AVLNode* node;
    long long minVal;
    long long maxVal;
};

struct TreapNodeRange {
    TreapNode* node;
    long long minVal;
    long long maxVal;
};

class Validator {
public:
    static bool checkInOrderStrict(const ITree& tree, int expectedSize) {
        if (tree.getSize() != expectedSize) return false;
        vector<int> arr = tree.inOrder();
        if ((int)arr.size() != expectedSize) return false;
        for (size_t i = 1; i < arr.size(); ++i) {
            if (arr[i - 1] >= arr[i]) return false;
        }
        return true;
    }

    static bool isBST(const BST& tree) {
        BSTNode* root = tree.getRoot();
        if (!root) return true;
        stack<BSTNodeRange> st;
        st.push({ root, LLONG_MIN, LLONG_MAX });
        while (!st.empty()) {
            BSTNodeRange curr = st.top();
            st.pop();
            if (curr.node->key <= curr.minVal || curr.node->key >= curr.maxVal) {
                return false;
            }
            if (curr.node->right) {
                st.push({ curr.node->right, curr.node->key, curr.maxVal });
            }
            if (curr.node->left) {
                st.push({ curr.node->left, curr.minVal, curr.node->key });
            }
        }
        return true;
    }

    static bool isAVL(const AVL& tree) {
        AVLNode* root = tree.getRoot();
        if (!root) return true;
        stack<AVLNodeRange> st;
        st.push({ root, LLONG_MIN, LLONG_MAX });
        while (!st.empty()) {
            AVLNodeRange curr = st.top();
            st.pop();
            AVLNode* n = curr.node;
            if (n->key <= curr.minVal || n->key >= curr.maxVal) {
                return false;
            }
            int lh = n->left ? n->left->height : -1;
            int rh = n->right ? n->right->height : -1;
            int expectedH = 1 + max(lh, rh);
            int bf = lh - rh;
            if (n->height != expectedH || bf < -1 || bf > 1) {
                return false;
            }
            if (n->right) {
                st.push({ n->right, n->key, curr.maxVal });
            }
            if (n->left) {
                st.push({ n->left, curr.minVal, n->key });
            }
        }
        return true;
    }

    static bool isHeap(const Treap& tree) {
        TreapNode* root = tree.getRoot();
        if (!root) return true;
        stack<TreapNodeRange> st;
        st.push({ root, LLONG_MIN, LLONG_MAX });
        while (!st.empty()) {
            TreapNodeRange curr = st.top();
            st.pop();
            TreapNode* n = curr.node;
            if (n->key <= curr.minVal || n->key >= curr.maxVal) {
                return false;
            }
            if (n->left) {
                if (n->left->priority > n->priority) return false;
                st.push({ n->left, curr.minVal, n->key });
            }
            if (n->right) {
                if (n->right->priority > n->priority) return false;
                st.push({ n->right, n->key, curr.maxVal });
            }
        }
        return true;
    }
};