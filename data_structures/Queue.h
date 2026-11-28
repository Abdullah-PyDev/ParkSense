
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
