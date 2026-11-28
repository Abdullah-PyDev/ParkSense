#ifndef PRIORITY_SCHEDULER_H
#define PRIORITY_SCHEDULER_H

#include "../models/ParkingRequest.h"
#include "../data_structures/Priority_Queue.h"

class PriorityScheduler
{
private:

    PriorityQueue requests;

public:

    // New accepted request (this also ages the waiting regular requests)
    void submitRequest(ParkingRequest request)
    {
        requests.enqueue(request);
    }

    // See who is next without removing them.
    // Use this first, try to allocate a spot, and call getNextRequest()
    // only after allocation succeeds, so a request is never lost.
    bool peekNextRequest(ParkingRequest& request)
    {
        return requests.peek(request);
    }

    // Remove and return the next request to serve
    bool getNextRequest(ParkingRequest& request)
    {
        return requests.dequeue(request);
    }

    bool hasPendingRequests()
    {
        return !requests.isEmpty();
    }

    int pendingCount()
    {
        return requests.size();
    }

    // Used when loading saved queues at startup (no aging)
    void restoreRequest(const ParkingRequest& request)
    {
        requests.restore(request);
    }

    void displayRequests()
    {
        requests.display();
    }
};

#endif
