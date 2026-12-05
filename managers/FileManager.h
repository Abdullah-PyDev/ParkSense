#ifndef FILE_MANAGER_H
#define FILE_MANAGER_H

#include <string>
#include <fstream>

#include "Parking_Lot.h"

using namespace std;

// Saves the lot to a text file and loads it back.
// Values are separated by spaces. The owner name is always last on its
// line, so it may contain spaces.
//
// File layout:
//   next ticket number
//   number of records
//   ticket regNo slot entryTime exitTime fee owner      (one line per record)
//   number of waiting vehicles
//   regNo priority aging owner                          (one line per vehicle)
//
// exitTime 0 means the car is still parked.
class FileManager
{
private:
    string path;

public:
    FileManager(string filePath = "parksense.txt")
    {
        path = filePath;
    }

    string filePath()
    {
        return path;
    }

    // Write everything to the file. Returns false if it failed.
    bool save(ParkingLot& lot)
    {
        ofstream out(path.c_str());
        if (!out) return false;

        out << lot.nextTicketNumber() << endl;

        // Records
        out << lot.recordCount() << endl;
        ResultNode* list = lot.history();
        for (ResultNode* p = list; p != NULL; p = p->next)
        {
            ParkingRecord r = p->data;
            out << r.getTicketId() << " "
                << r.getRegNo() << " "
                << r.getSpotId() << " "
                << r.getEntryTime() << " "
                << r.getExitTime() << " "
                << r.getFee() << " "
                << r.getOwnerName() << endl;
        }
        freeResults(list);

        // Waiting list
        out << lot.waitingCount() << endl;
        for (int i = 0; i < lot.waitingCount(); i++)
        {
            ParkingRequest req;
            lot.waitingAt(i, req);
            out << req.vehicleNumber << " "
                << req.priority << " "
                << req.agingCounter << " "
                << req.ownerName << endl;
        }

        return out.good();
    }

    // Read the file into a NEW ParkingLot.
    // Returns false if there is no file or it is damaged.
    // In that case throw this lot away and use a fresh one.
    bool load(ParkingLot& lot)
    {
        ifstream in(path.c_str());
        if (!in) return false;

        int nextTicket;
        int recordCount;
        in >> nextTicket >> recordCount;
        if (!in) return false;

        // Records
        for (int i = 0; i < recordCount; i++)
        {
            int ticket;
            string reg;
            int slot;
            long long entryTime;
            long long exitTime;
            double fee;
            string owner;

            in >> ticket >> reg >> slot >> entryTime >> exitTime >> fee;
            in.ignore();              // skip the space before the owner name
            getline(in, owner);       // owner = rest of the line
            if (!in) return false;

            ParkingRecord record(ticket, owner, reg, slot, entryTime);
            if (exitTime != 0)
                record.closeRecord(exitTime, fee);

            if (!lot.restoreRecord(record)) return false;
        }

        // Waiting list
        int waitingCount;
        in >> waitingCount;
        if (!in) return false;

        for (int i = 0; i < waitingCount; i++)
        {
            ParkingRequest request;

            in >> request.vehicleNumber >> request.priority >> request.agingCounter;
            in.ignore();
            getline(in, request.ownerName);
            if (!in) return false;

            if (!lot.restoreWaiting(request)) return false;
        }

        return lot.setNextTicketId(nextTicket);
    }
};

#endif
