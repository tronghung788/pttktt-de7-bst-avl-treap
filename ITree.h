#pragma once
#include <iostream>
#include <vector>
#include <string>

using namespace std;

class ITree {
public:
    virtual ~ITree() = default;

    virtual string getName() const = 0;
    virtual bool insert(int key) = 0;
    virtual bool search(int key) const = 0;
    virtual bool remove(int key) = 0;

    virtual vector<int> preOrder() const = 0;
    virtual vector<int> inOrder() const = 0;
    virtual vector<int> postOrder() const = 0;
    virtual vector<int> levelOrder() const = 0;

    virtual int height() const = 0;
    virtual int getSize() const = 0;
    virtual void clear() = 0;
};