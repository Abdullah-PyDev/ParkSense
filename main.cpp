// ParkSense terminal menu.
// All parking logic is in ParkingLot. This file only reads input,
// prints results, and saves to the file after every change.
//
// Build:  g++ -std=c++11 -o parksense main.cpp data_structures/ParkingBST.cpp
// Run:    ./parksense

#include <iostream>
#include <string>
#include <ctime>

#include "managers/Parking_Lot.h"
#include "managers/FileManager.h"

using namespace std;

// ---------- small helpers ----------

// Ask for a line of text (can contain spaces).
string askText(string question)
{
    string answer;
    cout << question;
    getline(cin, answer);
    return answer;
}

// Ask for a number. Returns -1 if the user typed something else.
int askNumber(string question)
{
    int number;
    cout << question;
    if (!(cin >> number))
    {
        cin.clear();                // clear the error
        number = -1;
    }
    cin.ignore(1000, '\n');         // throw away the rest of the line
    return number;
}

// Ask a yes/no question.
bool askYes(string question)
{
    string answer = askText(question);
    return answer == "y" || answer == "Y";
}

// Turn a time number into readable text.
string showTime(long long t)
{
    if (t == 0) return "-";
    time_t tt = (time_t)t;
    string text = ctime(&tt);
    text.erase(text.size() - 1);    // remove the new line at the end
    return text;
}

void printRecord(ParkingRecord r)
{
    cout << "Ticket " << r.getTicketId()
         << " | " << r.getRegNo()
         << " | owner: " << r.getOwnerName()
         << " | slot " << r.getSpotId() << endl;
    cout << "   in: " << showTime(r.getEntryTime()) << endl;

    if (r.isActive())
        cout << "   still parked" << endl;
    else
        cout << "   out: " << showTime(r.getExitTime())
             << " | fee: " << r.getFee() << endl;
}

void printList(ResultNode* list)
{
    if (list == NULL) cout << "No records." << endl;

    for (ResultNode* p = list; p != NULL; p = p->next)
        printRecord(p->data);

    freeResults(list);
}

void saveData(FileManager& fm, ParkingLot& lot)
{
    if (!fm.save(lot))
        cout << "WARNING: could not save to " << fm.filePath() << endl;
}

// ---------- menu ----------

void showMenu()
{
    cout << endl;
    cout << "===== ParkSense =====" << endl;
    cout << " 1. Park a vehicle" << endl;
    cout << " 2. Vehicle leaves" << endl;
    cout << " 3. Search by registration number" << endl;
    cout << " 4. Search by ticket number" << endl;
    cout << " 5. Show all history" << endl;
    cout << " 6. Show history of the last N hours" << endl;
    cout << " 7. Show free slots" << endl;
    cout << " 8. Show waiting list" << endl;
    cout << " 9. Cancel a waiting vehicle" << endl;
    cout << "10. Directions to a slot" << endl;
    cout << "11. Show status" << endl;
    cout << " 0. Exit" << endl;
}

// ---------- actions ----------

void parkVehicle(ParkingLot& lot, FileManager& fm)
{
    string reg = askText("Registration number: ");
    string owner = askText("Owner name: ");
    bool urgent = askYes("Urgent user? (y/n): ");

    ParkResult r = lot.parkVehicle(reg, owner, urgent, time(NULL));

    if (r.status == PARK_OK)
    {
        cout << "Parked. Ticket " << r.ticketId << ", slot " << r.slotId << endl;
        lot.showDirections(r.slotId);
        saveData(fm, lot);
    }
    else if (r.status == PARK_QUEUED)
    {
        cout << "Lot is full. Added to the waiting list." << endl;
        saveData(fm, lot);
    }
    else if (r.status == PARK_INVALID)
        cout << "Invalid registration number (3-10 characters: letters, digits and -, with at least one letter and one digit)." << endl;
    else if (r.status == PARK_INVALID_OWNER)
        cout << "Invalid owner name (1-50 characters, no control characters)." << endl;
    else if (r.status == PARK_DUPLICATE)
        cout << "This vehicle is already parked or waiting." << endl;
    else if (r.status == PARK_FULL)
        cout << "Lot and waiting list are full. Vehicle rejected." << endl;
    else
        cout << "Something went wrong." << endl;
}

void vehicleLeaves(ParkingLot& lot, FileManager& fm)
{
    string reg = askText("Registration number: ");

    LeaveResult r = lot.removeVehicle(reg, time(NULL));

    if (r.status == LEAVE_OK)
    {
        cout << "Checked out. Slot " << r.slotId << " is free." << endl;
        cout << "Fee: " << r.fee << endl;

        if (r.nextParked)
            cout << "Waiting vehicle " << r.nextRegNo
                 << " now has slot " << r.nextSlotId << endl;

        saveData(fm, lot);
    }
    else if (r.status == LEAVE_NOT_FOUND)
        cout << "No parked vehicle with this registration number." << endl;
    else if (r.status == LEAVE_INVALID)
        cout << "Invalid registration number." << endl;
    else
        cout << "Something went wrong." << endl;
}

void searchByReg(ParkingLot& lot)
{
    string reg = askText("Registration number: ");

    ParkingRecord* r = lot.searchVehicle(reg);
    if (r != NULL)
        printRecord(*r);
    else if (lot.isWaiting(reg))
        cout << "This vehicle is on the waiting list." << endl;
    else
        cout << "Not found." << endl;
}

void searchByTicket(ParkingLot& lot)
{
    int id = askNumber("Ticket number: ");

    ParkingRecord* r = lot.searchTicket(id);
    if (r != NULL)
        printRecord(*r);
    else
        cout << "No such ticket." << endl;
}

void historyLastHours(ParkingLot& lot)
{
    int hours = askNumber("How many hours back? ");
    if (hours < 1)
    {
        cout << "Please enter a number of 1 or more." << endl;
        return;
    }

    long long now = time(NULL);
    long long from = now - (long long)hours * 3600;
    printList(lot.historyBetween(from, now));
}

void cancelWaiting(ParkingLot& lot, FileManager& fm)
{
    string reg = askText("Registration number to cancel: ");

    if (lot.cancelWaiting(reg))
    {
        cout << "Removed from the waiting list." << endl;
        saveData(fm, lot);
    }
    else
        cout << "This vehicle is not on the waiting list." << endl;
}

void directions(ParkingLot& lot)
{
    int slot = askNumber("Slot number (1-50): ");

    if (lot.slotDistance(slot) < 0)
        cout << "Invalid slot." << endl;
    else
        lot.showDirections(slot);
}

void showStatus(ParkingLot& lot)
{
    cout << "Free slots:     " << lot.freeCount() << endl;
    cout << "Occupied slots: " << lot.occupiedCount() << endl;
    cout << "Waiting:        " << lot.waitingCount() << endl;
    cout << "Total records:  " << lot.recordCount() << endl;
}

// ---------- main ----------

int main()
{
    FileManager fm("parksense.txt");
    ParkingLot* lot = new ParkingLot();

    // Try to load the saved data. If it fails, start with an empty lot.
    if (fm.load(*lot))
    {
        cout << "Saved data loaded." << endl;
    }
    else
    {
        delete lot;                 // it may be half filled, so start again
        lot = new ParkingLot();
        cout << "No saved data. Starting with an empty lot." << endl;
    }

    int choice = -1;
    while (choice != 0)
    {
        showMenu();
        choice = askNumber("Choose: ");

        if (cin.eof()) break;       // input ended

        if (choice == 1) parkVehicle(*lot, fm);
        else if (choice == 2) vehicleLeaves(*lot, fm);
        else if (choice == 3) searchByReg(*lot);
        else if (choice == 4) searchByTicket(*lot);
        else if (choice == 5) printList(lot->history());
        else if (choice == 6) historyLastHours(*lot);
        else if (choice == 7) lot->showFreeSlots();
        else if (choice == 8) lot->showWaiting();
        else if (choice == 9) cancelWaiting(*lot, fm);
        else if (choice == 10) directions(*lot);
        else if (choice == 11) showStatus(*lot);
        else if (choice != 0) cout << "Please choose a number from the menu." << endl;
    }

    saveData(fm, *lot);
    delete lot;
    cout << "Goodbye." << endl;
    return 0;
}
