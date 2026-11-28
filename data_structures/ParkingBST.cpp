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

    if (root == NULL) {
        root = newNode;
        count++;
        return;
    }

    Node* temp = root;

    while (true) {
        if (record.getTicketId() < temp->data.getTicketId()) {
            if (temp->left == NULL) {
                temp->left = newNode;
                count++;
                return;
            }

            temp = temp->left;
        }
        else if (record.getTicketId() > temp->data.getTicketId()) {
            if (temp->right == NULL) {
                temp->right = newNode;
                count++;
                return;
            }

            temp = temp->right;
        }
        else {
            delete newNode;
            return;
        }
    }
}

ParkingRecord* ParkingBST::find(int ticketId) {
    Node* temp = root;

    while (temp != NULL) {
        if (ticketId == temp->data.getTicketId())
            return &temp->data;

        if (ticketId < temp->data.getTicketId())
            temp = temp->left;
        else
            temp = temp->right;
    }

    return NULL;
}

void ParkingBST::collect(Node* root, long long from, long long to,
                         ResultNode*& head) {
    if (root == NULL)
        return;

    collect(root->left, from, to, head);

    long long entryTime = root->data.getEntryTime();

    if (entryTime >= from && entryTime <= to) {
        ResultNode* newNode = new ResultNode(root->data);
        newNode->next = head;
        head = newNode;
    }

    collect(root->right, from, to, head);
}

ResultNode* ParkingBST::rangeQuery(long long from, long long to) {
    ResultNode* head = NULL;

    if (from > to)
        return head;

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
