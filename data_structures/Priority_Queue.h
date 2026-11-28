#ifndef PRIORITY_QUEUE_H
#define PRIORITY_QUEUE_H

#include <iostream>
#include "Queue.h"

using namespace std;

class PriorityQueue
{
private:
    static const int PRIORITY_URGENT  = 1;
    static const int PRIORITY_REGULAR = 0;
    static const int AGING_THRESHOLD  = 3;

    Queue urgentQueue;
    Queue regularQueue;

    // Age every waiting regular request by one arrival and promote those
    // that reach the threshold to the rear of the urgent queue.
    // Private: it must run exactly once per accepted arrival, and only
    // enqueue() is allowed to trigger it.
    void updateAging()
    {
        int total = regularQueue.size();

        for (int i = 0; i < total; i++)
        {
            ParkingRequest request;
            regularQueue.dequeue(request);

            request.agingCounter++;

            if (request.agingCounter >= AGING_THRESHOLD)
            {
                request.priority = PRIORITY_URGENT;
                urgentQueue.enqueue(request);
            }
            else
            {
                regularQueue.enqueue(request);
            }
        }
    }

    // Print one queue by rotating it once; the order is unchanged afterwards.
    void printQueue(Queue& queue)
    {
        int total = queue.size();

        for (int i = 0; i < total; i++)
        {
            ParkingRequest request;
            queue.dequeue(request);

            cout << request.vehicleNumber
                      << " | Age: " << request.agingCounter
                      << endl;

            queue.enqueue(request);
        }
    }

public:
    // New arrival: age the waiting regular requests first, then insert.
    // Call only for accepted requests (not duplicates or rejected ones).
    void enqueue(ParkingRequest request)
    {
        request.agingCounter = 0; // a new arrival always starts at 0

        updateAging();

        if (request.priority == PRIORITY_URGENT)
        {
            urgentQueue.enqueue(request);
        }
        else
        {
            request.priority = PRIORITY_REGULAR;
            regularQueue.enqueue(request);
        }
    }

    // Put a request back exactly as saved (used when loading from file).
    // No aging happens here. Save each queue front to back and restore in
    // that order: priority 1 goes to the urgent queue (this includes
    // promoted requests), priority 0 to the regular queue.
    void restore(const ParkingRequest& request)
    {
        if (request.priority == PRIORITY_URGENT)
        {
            urgentQueue.enqueue(request);
        }
        else
        {
            regularQueue.enqueue(request);
        }
    }

    // Serve urgent requests first
    bool dequeue(ParkingRequest& request)
    {
        if (!urgentQueue.isEmpty())
        {
            return urgentQueue.dequeue(request);
        }

        return regularQueue.dequeue(request);
    }

    // Look at the next request to serve without removing it
    bool peek(ParkingRequest& request)
    {
        if (!urgentQueue.isEmpty())
        {
            return urgentQueue.peek(request);
        }

        return regularQueue.peek(request);
    }

    bool isEmpty()
    {
        return urgentQueue.isEmpty() && regularQueue.isEmpty();
    }

    int size()
    {
        return urgentQueue.size() + regularQueue.size();
    }

    void display()
    {
        cout << "\n--- Urgent Queue ---\n";
        printQueue(urgentQueue);

        cout << "\n--- Regular Queue ---\n";
        printQueue(regularQueue);
    }
};

#endif
