#ifndef HEAP_H
#define HEAP_H

#include <iostream>
#include "../models/ParkingSlot.h"

using namespace std;

// Min-Heap of FREE parking slots (array based, fixed capacity).
// The root is always the best slot to give next: the smallest distance
// from the entrance, ties broken by the smaller slot ID, so the result
// is always predictable.
class Heap
{
private:

    static const int CAPACITY = 50;

    ParkingSlot data[CAPACITY];
    int count;

    // True if slot a must come out before slot b
    bool isBetter(const ParkingSlot& a, const ParkingSlot& b) const
    {
        if (a.distanceFromEntrance != b.distanceFromEntrance)
        {
            return a.distanceFromEntrance < b.distanceFromEntrance;
        }

        return a.slotID < b.slotID;
    }

    void swapSlots(int i, int j)
    {
        ParkingSlot temp = data[i];
        data[i] = data[j];
        data[j] = temp;
    }

    // Move a new item up until its parent is better than it
    void siftUp(int index)
    {
        while (index > 0)
        {
            int parent = (index - 1) / 2;

            if (!isBetter(data[index], data[parent]))
            {
                break;
            }

            swapSlots(index, parent);
            index = parent;
        }
    }

    // Move the root's replacement down until both children are worse
    void siftDown(int index)
    {
        while (true)
        {
            int left = 2 * index + 1;
            int right = left + 1;
            int best = index;

            if (left < count && isBetter(data[left], data[best]))
            {
                best = left;
            }

            if (right < count && isBetter(data[right], data[best]))
            {
                best = right;
            }

            if (best == index)
            {
                break;
            }

            swapSlots(index, best);
            index = best;
        }
    }

public:

    Heap()
    {
        count = 0;
    }

    bool isEmpty() const
    {
        return count == 0;
    }

    bool isFull() const
    {
        return count >= CAPACITY;
    }

    int size() const
    {
        return count;
    }

    // Is this slot already in the heap (already free)? O(n), n <= 50
    bool contains(int slotID) const
    {
        for (int i = 0; i < count; i++)
        {
            if (data[i].slotID == slotID)
            {
                return true;
            }
        }

        return false;
    }

    // Add a free slot. O(log n)
    // Returns false (and changes nothing) if the heap is full or the slot
    // is already inside; returning a slot twice would corrupt allocation.
    bool insert(const ParkingSlot& slot)
    {
        if (isFull() || contains(slot.slotID))
        {
            return false;
        }

        data[count] = slot;
        siftUp(count);
        count++;

        return true;
    }

    // Remove and return the best free slot. O(log n). False if empty.
    bool extractMin(ParkingSlot& slot)
    {
        if (isEmpty())
        {
            return false;
        }

        slot = data[0];

        count--;

        if (count > 0)
        {
            data[0] = data[count];
            siftDown(0);
        }

        return true;
    }

    // Look at the best free slot without removing it. O(1)
    bool peekMin(ParkingSlot& slot) const
    {
        if (isEmpty())
        {
            return false;
        }

        slot = data[0];
        return true;
    }

    // Print all free slots, best first. Works on a copy, so the heap is
    // not changed.
    void display() const
    {
        Heap copy = *this;
        ParkingSlot slot;

        while (copy.extractMin(slot))
        {
            cout << "Slot " << slot.slotID
                 << " | Distance: " << slot.distanceFromEntrance
                 << endl;
        }
    }
};

#endif
