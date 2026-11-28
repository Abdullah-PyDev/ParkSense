#ifndef PARKING_RECORD_H
#define PARKING_RECORD_H

#include <string>
using namespace std;

class ParkingRecord {
private:
    int recordId;
    string registration;
    int spotId;
    long long entryTime;
    long long exitTime;  
    double fee;

public:
    
    ParkingRecord() {
        recordId = 0;
        spotId = 0;
        entryTime = 0;
        exitTime = 0;
        fee = 0;
    }

    ParkingRecord(int recordId, string registration, int spotId, long long entryTime) {
        this->recordId = recordId;
        this->registration = registration;
        this->spotId = spotId;
        this->entryTime = entryTime;
        exitTime = 0;
        fee = 0;
    }

    int getRecordId() { return recordId; }
    string getRegistration() { return registration; }
    int getSpotId() { return spotId; }
    long long getEntryTime() { return entryTime; }
    long long getExitTime() { return exitTime; }
    double getFee() { return fee; }

    bool isActive() { return exitTime == 0; }

    bool closeRecord(long long exitTime, double fee) {
        if (!isActive()) return false;
        this->exitTime = exitTime;
        this->fee = fee;
        return true;
    }
};

#endif
