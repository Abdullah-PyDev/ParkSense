
#ifndef HASHTABLE_H
#define HASHTABLE_H

#include <iostream>
#include <string>
#include <cctype>
#include <ctime>

using namespace std;

class VehicleHashTable
{
private:

    static const int CAPACITY = 101;

    enum State
    {
        EMPTY,
        OCCUPIED,
        DELETED
    };

    struct Entry
    {
        string regNo;
        int ticketId;
        time_t entryTime;
        State state;
    };

    Entry table[CAPACITY];

    string normalize(string regNo)
    {
        if (regNo.empty())
            return "";

        for (int i = 0; i < regNo.length(); i++)
        {
            unsigned char ch = regNo[i];

            if (!isalnum(ch) && ch != '-')
                return "";

            regNo[i] = toupper(ch);
        }

        return regNo;
    }

    int hashFunction(string regNo)
    {
        unsigned int hash = 0;

        for (int i = 0; i < regNo.length(); i++)
        {
            hash = hash * 31 + (unsigned char)regNo[i];
        }

        return hash % CAPACITY;
    }

    int findIndex(string regNo)
    {
        regNo = normalize(regNo);

        if (regNo.empty())
            return -1;

        int index = hashFunction(regNo);

        for (int i = 0; i < CAPACITY; i++)
        {
            if (table[index].state == EMPTY)
                return -1;

            if (table[index].state == OCCUPIED &&
                table[index].regNo == regNo)
            {
                return index;
            }

            index = (index + 1) % CAPACITY;
        }

        return -1;
    }

public:

    VehicleHashTable()
    {
        for (int i = 0; i < CAPACITY; i++)
        {
            table[i].regNo = "";
            table[i].ticketId = -1;
            table[i].entryTime = 0;
            table[i].state = EMPTY;
        }
    }

    bool put(string regNo, int ticketId, time_t entryTime)
    {
        regNo = normalize(regNo);

        if (regNo.empty() || ticketId <= 0)
            return false;

        int index = hashFunction(regNo);
        int firstDeleted = -1;

        for (int i = 0; i < CAPACITY; i++)
        {
            if (table[index].state == OCCUPIED)
            {
                if (table[index].regNo == regNo)
                    return false;
            }

            else if (table[index].state == DELETED)
            {
                if (firstDeleted == -1)
                    firstDeleted = index;
            }

            else if (table[index].state == EMPTY)
            {
                if (firstDeleted != -1)
                    index = firstDeleted;

                table[index].regNo = regNo;
                table[index].ticketId = ticketId;
                table[index].entryTime = entryTime;
                table[index].state = OCCUPIED;

                return true;
            }

            index = (index + 1) % CAPACITY;
        }

        if (firstDeleted != -1)
        {
            table[firstDeleted].regNo = regNo;
            table[firstDeleted].ticketId = ticketId;
            table[firstDeleted].entryTime = entryTime;
            table[firstDeleted].state = OCCUPIED;

            return true;
        }

        return false;
    }

    int get(string regNo)
    {
        int index = findIndex(regNo);

        if (index == -1)
            return -1;

        return table[index].ticketId;
    }

    time_t getEntryTime(string regNo)
    {
        int index = findIndex(regNo);

        if (index == -1)
            return 0;

        return table[index].entryTime;
    }

    bool contains(string regNo)
    {
        return findIndex(regNo) != -1;
    }

    void remove(string regNo)
    {
        int index = findIndex(regNo);

        if (index == -1)
            return;

        table[index].regNo = "";
        table[index].ticketId = -1;
        table[index].entryTime = 0;
        table[index].state = DELETED;
    }
};

#endif
