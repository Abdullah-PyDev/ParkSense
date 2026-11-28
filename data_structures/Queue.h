#ifndef PARKING_REQUEST_H
#define PARKING_REQUEST_H

#include <string>
using namespace std;

class ParkingRequest
{
public:

    string ownerName;
    string vehicleNumber;

    int priority;     
    int agingCounter; 
    ParkingRequest()
    {
        priority = 0;
        agingCounter = 0;
    }
};

#endif