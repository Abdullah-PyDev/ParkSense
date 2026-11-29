#ifndef PARKING_SLOT_H
#define PARKING_SLOT_H

struct ParkingSlot
{
    int slotID;                
    int distanceFromEntrance;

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
