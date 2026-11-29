#ifndef PARKING_SLOT_H
#define PARKING_SLOT_H

// One parking slot. Plain data holder, no behaviour.
//
// All 50 slots share one pool: urgent and regular users differ only in
// the waiting queue, not in which slots they may use.
//
// slotID is also the graph node ID (valid range 1..50), so the graph
// and the heap always agree on which slot is meant.
//
// Fields are public because Heap compares them directly.
struct ParkingSlot
{
    int slotID;                // 1..50, 0 = not a real slot
    int distanceFromEntrance;  // from ParkingGraph, -1 = not known yet

    ParkingSlot()
    {
        slotID = 0;
        distanceFromEntrance = -1;
    }

    ParkingSlot(int slotID, int distanceFromEntrance)
    {
        this->slotID = slotID;
        this->distanceFromEntrance = distanceFromEntrance;
    }
};

#endif
