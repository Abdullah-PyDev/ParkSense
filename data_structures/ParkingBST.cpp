#include "ParkingBST.h"

void freeResults(ResultNode* head) {
    while (head != NULL) {
        ResultNode* temp = head;
        head = head->next;
        delete temp;
    }
}

void ParkingBST::insert(ParkingRecord record) {
    Node* newNode = new Node(record);
    count++;

    if (root == NULL) {
        root = newNode;
        return;
    }

    Node* temp = root;

    while (true) {
        if (record.getEntryTime() < temp->data.getEntryTime()) {
            if (temp->left == NULL) {
                temp->left = newNode;
                return;
            }
            temp = temp->left;
        }
        else {
            if (temp->right == NULL) {
                temp->right = newNode;
                return;
            }
            temp = temp->right;
        }
    }
}

ParkingRecord* ParkingBST::find(long long entryTime, int recordId) {
    Node* temp = root;

    while (temp != NULL) {
        if (temp->data.getEntryTime() == entryTime &&
            temp->data.getRecordId() == recordId) {
            return &temp->data;
        }

        if (entryTime < temp->data.getEntryTime())
            temp = temp->left;
        else
            temp = temp->right;
    }

    return NULL;
}

void ParkingBST::collect(Node* root, long long from, long long to, ResultNode*& head) {
    if (root == NULL)
        return;

    if (root->data.getEntryTime() <= to)
        collect(root->right, from, to, head);

    if (root->data.getEntryTime() >= from &&
        root->data.getEntryTime() <= to) {
        ResultNode* newNode = new ResultNode(root->data);
        newNode->next = head;
        head = newNode;
    }

    if (root->data.getEntryTime() >= from)
        collect(root->left, from, to, head);
}

ResultNode* ParkingBST::rangeQuery(long long from, long long to) {
    ResultNode* head = NULL;

    collect(root, from, to, head);

    return head;
}

void ParkingBST::destroy(Node* root) {
    if (root == NULL)
        return;

    destroy(root->left);
    destroy(root->right);

    delete root;
}
