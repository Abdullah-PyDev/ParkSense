#ifndef PARKING_LOT_H
#define PARKING_LOT_H

#include <iostream>
#include <string>
#include <cctype>
#include <ctime>

#include "../data_structures/heap.h"
<<<<<<< HEAD
#include "ParkingBST.h"
#include "../data_structures/hashTable.h"
#include "Priority_Queue.h"
#include "ParkingGraph.h"
#include "Parking_Layout.h"
#include "ParkingSlot.h"
=======
#include "../data_structures/ParkingBST.h"
#include "../data_structures/hashtable.h"
#include "../data_structures/Priority_Queue.h"
#include "../data_structures/ParkingGraph.h"
#include "../models/Parking_Layout.h"
#include "../models/ParkingSLot.h"
>>>>>>> dda808c7d21496010c0dac135d1323c95f11bb50

using namespace std;

enum ParkStatus { PARK_OK, PARK_QUEUED, PARK_INVALID, PARK_DUPLICATE, PARK_FULL, PARK_ERROR };

class ParkResult
{
public:
    ParkStatus status;
    int ticketId;
    int slotId;
    ParkResult() { status = PARK_ERROR; ticketId = 0; slotId = 0; }
};

enum LeaveStatus { LEAVE_OK, LEAVE_INVALID, LEAVE_NOT_FOUND, LEAVE_ERROR };

class LeaveResult
{
public:
    LeaveStatus status;
    int ticketId;
    int slotId;
    long long entryTime;
    long long exitTime;
    double fee;
    bool nextParked;
    string nextRegNo;
    int nextTicketId;
    int nextSlotId;

    LeaveResult()
    {
        status = LEAVE_ERROR;
        ticketId = 0; slotId = 0;
        entryTime = 0; exitTime = 0; fee = 0;
        nextParked = false; nextTicketId = 0; nextSlotId = 0;
    }
};

class ParkingLot
{
public:
    static const int TOTAL_SLOTS = 50;
    static const int HOURLY_RATE = 20;

private:
    Heap freeSlots;
    ParkingBST records;
    VehicleHashTable vehicles;
    PriorityQueue waiting;
    ParkingGraph graph;
    ParkingSlot slots[TOTAL_SLOTS + 1];
    int nextTicketId;

    ParkingLot(const ParkingLot&);
    ParkingLot& operator=(const ParkingLot&);

    string normalizeRegNo(string regNo) const
    {
        if (regNo.empty()) return "";
        for (int i = 0; i < (int)regNo.length(); i++)
        {
            unsigned char ch = regNo[i];
            if (!isalnum(ch) && ch != '-') return "";
            regNo[i] = toupper(ch);
        }
        return regNo;
    }

    double calculateFee(long long entryTime, long long exitTime) const
    {
        long long seconds = exitTime - entryTime;
        long long hours = (seconds + 3599) / 3600;
        if (hours < 1) hours = 1;
        return hours * HOURLY_RATE;
    }

    bool allocate(const string& regNo, const string& ownerName, long long now,
                  int& ticketId, int& slotId)
    {
        ParkingSlot slot;
        if (!freeSlots.extractMin(slot)) return false;
        int ticket = nextTicketId;
        if (!vehicles.put(regNo, ticket, (time_t)now))
        {
            freeSlots.insert(slot);
            return false;
        }
        records.insert(ParkingRecord(ticket, ownerName, regNo, slot.slotID, now));
        nextTicketId++;
        ticketId = ticket;
        slotId = slot.slotID;
        return true;
    }

public:
    ParkingLot()
    {
        nextTicketId = 1;
        buildDefaultLayout(graph);
        for (int i = 1; i <= TOTAL_SLOTS; i++)
        {
            slots[i] = ParkingSlot(i, graph.distanceFromEntrance(i));
            freeSlots.insert(slots[i]);
        }
    }

    ParkResult parkVehicle(string regNo, string ownerName, bool urgent, long long now)
    {
        ParkResult result;
        string reg = normalizeRegNo(regNo);
        if (reg.empty()) { result.status = PARK_INVALID; return result; }
        if (vehicles.contains(reg) || waiting.contains(reg)) { result.status = PARK_DUPLICATE; return result; }

        if (!freeSlots.isEmpty())
        {
            if (allocate(reg, ownerName, now, result.ticketId, result.slotId))
                result.status = PARK_OK;
            else
                result.status = PARK_ERROR;
            return result;
        }

        if (waiting.isFull()) { result.status = PARK_FULL; return result; }

        ParkingRequest request;
        request.vehicleNumber = reg;
        request.ownerName = ownerName;
        if (urgent) request.priority = PriorityQueue::PRIORITY_URGENT;
        else request.priority = PriorityQueue::PRIORITY_REGULAR;

        if (waiting.enqueue(request)) result.status = PARK_QUEUED;
        else result.status = PARK_ERROR;
        return result;
    }

    LeaveResult removeVehicle(string regNo, long long now)
    {
        LeaveResult result;
        string reg = normalizeRegNo(regNo);
        if (reg.empty()) { result.status = LEAVE_INVALID; return result; }

        int ticket = vehicles.get(reg);
        if (ticket == -1) { result.status = LEAVE_NOT_FOUND; return result; }

        ParkingRecord* record = records.find(ticket);
        if (record == nullptr) { result.status = LEAVE_ERROR; return result; }

        long long exitTime = now;
        if (exitTime <= record->getEntryTime()) exitTime = record->getEntryTime() + 1;

        double fee = calculateFee(record->getEntryTime(), exitTime);
        if (!record->closeRecord(exitTime, fee)) { result.status = LEAVE_ERROR; return result; }

        result.ticketId = ticket;
        result.slotId = record->getSpotId();
        result.entryTime = record->getEntryTime();
        result.exitTime = exitTime;
        result.fee = fee;

        vehicles.remove(reg);
        freeSlots.insert(slots[result.slotId]);

        ParkingRequest next;
        if (waiting.dequeue(next))
        {
            int nextTicket = 0;
            int nextSlot = 0;
            if (allocate(next.vehicleNumber, next.ownerName, now, nextTicket, nextSlot))
            {
                result.nextParked = true;
                result.nextRegNo = next.vehicleNumber;
                result.nextTicketId = nextTicket;
                result.nextSlotId = nextSlot;
            }
        }

        result.status = LEAVE_OK;
        return result;
    }

    bool cancelWaiting(string regNo)
    {
        string reg = normalizeRegNo(regNo);
        if (reg.empty()) return false;
        return waiting.remove(reg);
    }

    bool isWaiting(string regNo)
    {
        string reg = normalizeRegNo(regNo);
        if (reg.empty()) return false;
        return waiting.contains(reg);
    }

    ParkingRecord* searchVehicle(string regNo)
    {
        string reg = normalizeRegNo(regNo);
        if (reg.empty()) return nullptr;
        int ticket = vehicles.get(reg);
        if (ticket == -1) return nullptr;
        return records.find(ticket);
    }

    ParkingRecord* searchTicket(int ticketId) { return records.find(ticketId); }
    ResultNode* history() { return records.listAll(); }
    ResultNode* historyBetween(long long from, long long to) { return records.rangeQuery(from, to); }

    int freeCount() const { return freeSlots.size(); }
    int occupiedCount() const { return TOTAL_SLOTS - freeSlots.size(); }
    int waitingCount() { return waiting.size(); }
    int recordCount() { return records.size(); }

    void showFreeSlots() const { freeSlots.display(); }
    void showWaiting() { waiting.display(); }
    void showDirections(int slotId) const { graph.printPath(slotId); }

    // ---- Data accessors for a frontend (added) ----

    // Waiting request at serving position index (0 = served next).
    bool waitingAt(int index, ParkingRequest& request) { return waiting.at(index, request); }

    // Node IDs from the entrance to the slot; returns how many were written (0 = none).
    int pathTo(int slotId, int path[], int maxLen) const { return graph.getPath(slotId, path, maxLen); }

    // Distance from the entrance, or -1 for an invalid slot.
    int slotDistance(int slotId) const
    {
        if (slotId < 1 || slotId > TOTAL_SLOTS) return -1;
        return slots[slotId].distanceFromEntrance;
    }
};

#endif