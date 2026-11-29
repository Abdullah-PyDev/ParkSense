
#ifndef QUEUE_H
#define QUEUE_H

#include "../models/ParkingRequest.h"

class Queue
{
private:

    class Node
    {
    public:
        ParkingRequest data;
        Node* next;

        Node(ParkingRequest value)
        {
            data = value;
            next = nullptr;
        }
    };

    Node* front;
    Node* rear;
    int count;

public:

    Queue()
    {
        front = nullptr;
        rear = nullptr;
        count = 0;
    }

    void enqueue(ParkingRequest request)
    {
        Node* newNode = new Node(request);

        if (front == nullptr)
        {
            front = newNode;
            rear = newNode;
        }
        else
        {
            rear->next = newNode;
            rear = newNode;
        }

        count++;
    }

    bool dequeue(ParkingRequest& request)
    {
        if (front == nullptr)
        {
            return false;
        }

        Node* temp = front;

        request = front->data;

        front = front->next;

        if (front == nullptr)
        {
            rear = nullptr;
        }

        delete temp;
        count--;

        return true;
    }

    bool peek(ParkingRequest& request)
    {
        if (front == nullptr)
        {
            return false;
        }

        request = front->data;
        return true;
    }

    bool isEmpty()
    {
        return front == nullptr;
    }

    int size()
    {
        return count;
    }


    // Does a waiting request with this vehicle number exist?
    bool contains(const string& vehicleNumber) const
    {
        for (Node* n = front; n != nullptr; n = n->next)
            if (n->data.vehicleNumber == vehicleNumber)
                return true;
        return false;
    }

    // Remove one request by vehicle number; the others keep their order.
    bool remove(const string& vehicleNumber)
    {
        Node* prev = nullptr;
        for (Node* n = front; n != nullptr; prev = n, n = n->next)
        {
            if (n->data.vehicleNumber != vehicleNumber)
                continue;
            if (prev) prev->next = n->next; else front = n->next;
            if (n == rear) rear = prev;
            delete n;
            count--;
            return true;
        }
        return false;
    }

    // Read the request at position index (0 = front) without changing the queue.
    bool at(int index, ParkingRequest& request) const
    {
        if (index < 0 || index >= count) return false;
        Node* n = front;
        while (index-- > 0) n = n->next;
        request = n->data;
        return true;
    }

    ~Queue()
    {
        while (front != nullptr)
        {
            Node* temp = front;
            front = front->next;
            delete temp;
        }

        rear = nullptr;
    }

    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;
};

#endif
