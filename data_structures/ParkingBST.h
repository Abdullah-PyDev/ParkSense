#ifndef PARKING_BST_H
#define PARKING_BST_H

#include "../models/ParkingRecord.h"

class ResultNode {
public:
    ParkingRecord data;
    ResultNode* next;

    ResultNode(ParkingRecord r) {
        data = r;
        next = NULL;
    }
};

void freeResults(ResultNode* head);

class ParkingBST {
private:
    class Node {
    public:
        ParkingRecord data;
        Node* left;
        Node* right;

        Node(ParkingRecord r) {
            data = r;
            left = NULL;
            right = NULL;
        }
    };

    Node* root;
    int count;

    void destroy(Node* root);
    void collect(Node* root, long long from, long long to, ResultNode*& head);

public:
    ParkingBST() {
        root = NULL;
        count = 0;
    }

    ~ParkingBST() {
        destroy(root);
    }

    void insert(ParkingRecord record);

    ParkingRecord* find(long long entryTime, int recordId);

    ResultNode* rangeQuery(long long from, long long to);

    ResultNode* listAll() {
        return rangeQuery(0, 9223372036854775807LL);
    }

    int size() {
        return count;
    }
};

#endif