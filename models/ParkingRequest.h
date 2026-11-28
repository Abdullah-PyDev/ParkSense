
#ifndef PARKING_REQUEST_H
#define PARKING_REQUEST_H

#include <string>
using namespace std;

class ParkingRequest
{
public:

    int requestID;
    string ownerName;
    string vehicleNumber;
    string vehicleType;

    int priority;
    int agingCounter;
    ParkingRequest()
    {
        requestID = 0;
        priority = 0;
        agingCounter = 0;
    }
};

#endif
