
#ifndef PARKING_RECORD_H
#define PARKING_RECORD_H

#include <string>
using namespace std;

// One parking visit. Stored only in the BST.
class ParkingRecord {
private:
    int ticketId;
    string ownerName;
    string regNo;
    int spotId;
    long long entryTime;
    long long exitTime;   // 0 = still parked
    double fee;

public:
    ParkingRecord() {
        ticketId = 0;
        spotId = 0;
        entryTime = 0;
        exitTime = 0;
        fee = 0;
    }

    ParkingRecord(int ticketId, string ownerName, string regNo,
                  int spotId, long long entryTime) {
        this->ticketId = ticketId;
        this->ownerName = ownerName;
        this->regNo = regNo;
        this->spotId = spotId;
        this->entryTime = entryTime;
        exitTime = 0;
        fee = 0;
    }

    int getTicketId() const {
        return ticketId;
    }

    string getOwnerName() const {
        return ownerName;
    }

    string getRegNo() const {
        return regNo;
    }

    int getSpotId() const {
        return spotId;
    }

    long long getEntryTime() const {
        return entryTime;
    }

    long long getExitTime() const {
        return exitTime;
    }

    double getFee() const {
        return fee;
    }

    bool isActive() const {
        return exitTime == 0;
    }

    bool closeRecord(long long exitTime, double fee) {
        if (!isActive() || exitTime <= entryTime || fee < 0)
            return false;

        this->exitTime = exitTime;
        this->fee = fee;

        return true;
    }
};

#endif
