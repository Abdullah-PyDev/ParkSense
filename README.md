# ParkSense: Smart Parking Management System

A C++ data structures and algorithms project that manages a 50-slot parking lot. It combines five classic data structures, each with one clear job: a priority queue, a binary search tree, a min-heap, a hash table and a graph.

The project starts as a terminal application. The core logic is separated from input and output, so a frontend can replace the terminal later without changing it.

> **Project status:** the core logic is implemented and tested. File persistence and the terminal menu are still in progress. See [Roadmap](#roadmap).

---

## Table of contents

- [What it does](#what-it-does)
- [How allocation works](#how-allocation-works)
- [Data structures](#data-structures)
- [Architecture](#architecture)
- [Project structure](#project-structure)
- [Building and testing](#building-and-testing)
- [Usage from code](#usage-from-code)
- [Design decisions](#design-decisions)
- [Known limitations](#known-limitations)
- [Roadmap](#roadmap)

---

## What it does

- **Parks vehicles** in the nearest free slot to the entrance.
- **Rejects invalid and duplicate vehicles.** A registration number may contain letters, digits and `-`, and is stored in upper case. A vehicle that is already parked or already waiting is rejected.
- **Queues vehicles when the lot is full.** Up to 10 vehicles can wait.
- **Serves urgent users first.** There are two kinds of users, regular and urgent. Regular users who wait too long are promoted, so nobody waits forever.
- **Assigns freed slots automatically.** When a vehicle leaves, the next waiting vehicle takes its slot immediately.
- **Calculates fees** at a flat hourly rate, rounded up to the next hour, with a minimum of one hour.
- **Keeps a history** of every visit, active or finished, and can search it by ticket, by registration number or by time range.
- **Gives directions** from the entrance to a slot using the shortest path through the lot layout.
- **Lets a waiting vehicle cancel** without losing the place of the others.

---

## How allocation works

ParkSense uses a **hybrid allocation strategy**: two mechanisms decide the outcome, and each does one thing.

| Question | Decided by |
|---|---|
| **Who** gets the next free slot? | The priority queue (urgent first, with aging) |
| **Which** slot do they get? | The min-heap (nearest free slot to the entrance) |

All 50 slots form one shared pool. Urgent and regular users differ only in how they wait, not in which slots they may use.

**Aging:** a waiting regular request becomes urgent after 3 later accepted arrivals and joins the end of the urgent queue. Rejected arrivals, such as duplicates, do not age anyone.

**Invariant:** the waiting list is non-empty only while no slot is free. Whenever a slot is freed, the next waiting vehicle takes it at once.

---

## Data structures

| Structure | Stores | Responsibility |
|---|---|---|
| **Priority queue** (two FIFO queues with aging) | Waiting requests: registration number, owner name, priority, age | Decides who is served next. Max 10 waiting |
| **Binary search tree** | Every `ParkingRecord`, keyed by `ticketId` | Master record store, search, history, range queries by entry time |
| **Min-heap** | Free slots only, ordered by distance (ties broken by smaller slot ID) | Gives the nearest free slot in O(log n) |
| **Hash table** (open addressing) | Registration number to ticket ID, parked vehicles only | O(1) lookup and duplicate detection |
| **Graph** (weighted, undirected, adjacency list) | Entrance, junctions and slots with distances | Computes each slot's distance with Dijkstra and returns the path to a slot |

**No duplicated data:** the BST holds the only copy of each parking record. The other structures store only IDs that point to it.

---

## Architecture

### Components

```mermaid
flowchart LR
    CLI["CLI / future frontend"] --> PL["ParkingLot<br/>(central controller)"]

    PL --> PQ["PriorityQueue<br/>who is served next"]
    PL --> H["Heap<br/>nearest free slot"]
    PL --> HT["VehicleHashTable<br/>regNo to ticketId"]
    PL --> BST["ParkingBST<br/>all parking records"]
    PL --> G["ParkingGraph<br/>layout and directions"]
    PL -.-> FM["FileManager<br/>(planned)"]

    G -- "distance of each slot" --> H
    HT -- "ticketId" --> BST
    PQ -- "next request gets a slot from" --> H
```

### Parking a vehicle

```mermaid
flowchart TD
    A([Vehicle arrives]) --> B{Valid registration?}
    B -- No --> B1[Reject: invalid]
    B -- Yes --> C{Already parked or waiting?}
    C -- Yes --> C1[Reject: duplicate]
    C -- No --> D{Free slot?}
    D -- Yes --> E[Take nearest slot from heap]
    E --> F[Create record in BST]
    F --> G[Index in hash table]
    G --> H([Parked: ticket and slot returned])
    D -- No --> I{Waiting list full?}
    I -- Yes --> I1[Reject: lot full]
    I -- No --> J[Join priority queue]
    J --> K([Queued])
```

### Vehicle leaving

```mermaid
flowchart TD
    A([Vehicle departs]) --> B[Find ticket via hash table]
    B --> C{Found?}
    C -- No --> C1[Reject: not parked]
    C -- Yes --> D[Close record in BST: exit time and fee]
    D --> E[Remove from hash table]
    E --> F[Return slot to heap]
    F --> G{Anyone waiting?}
    G -- No --> H([Done: fee returned])
    G -- Yes --> I[Dequeue next request]
    I --> J[Give it the freed slot]
    J --> H
```

### Layout of the sample lot

```
Entrance(0) --10-- J51 --10-- J52 --10-- J53 --10-- J54 --10-- J55
                    |          |          |          |          |
                 slots 1-10  11-20      21-30      31-40      41-50
```

Slot IDs equal graph node IDs (1 to 50), so no mapping table is needed. Junctions use IDs 51 and above. A slot's distance from its junction is `3 + k`, so slot 1 is the closest at distance 13 and slot 50 the furthest at distance 62.

The layout is **static**. It is rebuilt at every start and is never saved to disk.

---

## Project structure

The folder names below are a suggestion. Only the include paths in the code (for example `ParkingBST.h` including `../models/ParkingRecord.h`) matter, so adjust them to your own layout.

```
ParkSense/
├── docs/
│   └── architecture.md
├── models/
│   ├── ParkingRecord.h      one visit: ticket, owner, regNo, slot, times, fee
│   └── ParkingRequest.h     one waiting vehicle
├── structures/
│   ├── Heap.h               min-heap of free slots
│   ├── ParkingSlot.h        slot ID and distance from the entrance
│   ├── ParkingBST.h/.cpp    binary search tree of records
│   ├── HashTable.h          VehicleHashTable
│   ├── Queue.h              plain FIFO queue
│   ├── PriorityQueue.h      urgent/regular queues with aging
│   ├── ParkingGraph.h       layout graph and Dijkstra
│   └── ParkingLayout.h      sample lot layout
├── ParkingLot.h             central controller
└── tests/
    ├── test_graph.cpp
    ├── test_heap.cpp
    └── test_parkinglot.cpp
```

---

## Building and testing

**Requirements:** a C++11 compiler (tested with `g++`). There are no external libraries and no STL containers.

Tests use a small built-in `CHECK` macro instead of a framework. A check prints its line number only when it fails, and each program exits with code 1 if anything failed.

```bash
# Graph and sample layout
g++ -std=c++11 -Wall -o test_graph test_graph.cpp && ./test_graph

# Heap, including graph-to-heap ordering
g++ -std=c++11 -Wall -o test_heap test_heap.cpp && ./test_heap

# ParkingLot (also exercises the priority queue, BST and hash table)
g++ -std=c++11 -Wall -I models -I structures \
    test_parkinglot.cpp structures/ParkingBST.cpp -o test_parkinglot && ./test_parkinglot
```

Adjust the `-I` folders to your layout.

| Test file | Checks | Covers |
|---|---|---|
| `test_graph.cpp` | 274 | Graph rules, Dijkstra, unreachable nodes, stale results, sample layout |
| `test_heap.cpp` | 222 | Heap order, tie-breaking, capacity, graph-to-heap ordering |
| `test_parkinglot.cpp` | 165 | Parking, duplicates, queueing, urgent priority, aging, cancel, fees, history |

`test_parkinglot.cpp` also ran cleanly under AddressSanitizer and UBSan. The `ParkingLot` tests use stand-in versions of `Queue` and `ParkingRequest`, so run them again against the real files.

There are no standalone tests yet for the BST, hash table, record class or priority queue. They are exercised only through `ParkingLot`.

---

## Usage from code

`ParkingLot` never reads input or prints results. It returns small result structs. The current time is passed in as seconds, for example `time(NULL)`, which also makes it easy to test.

```cpp
ParkingLot lot;

ParkResult p = lot.parkVehicle("abc-123", "Ali", false, time(NULL));
// p.status: PARK_OK, PARK_QUEUED, PARK_INVALID, PARK_DUPLICATE, PARK_FULL
// p.ticketId, p.slotId are set when p.status == PARK_OK

LeaveResult l = lot.removeVehicle("ABC-123", time(NULL));
// l.status, l.fee, l.slotId, and l.nextParked / l.nextRegNo
// if a waiting vehicle took the freed slot
```

| Method | Purpose |
|---|---|
| `parkVehicle(regNo, owner, urgent, now)` | Park, queue, or reject a vehicle |
| `removeVehicle(regNo, now)` | Check a vehicle out and serve the next waiting one |
| `cancelWaiting(regNo)`, `isWaiting(regNo)` | Manage the waiting list |
| `searchVehicle(regNo)`, `searchTicket(id)` | Find a record |
| `history()`, `historyBetween(from, to)` | List records. The caller must call `freeResults()` |
| `freeCount()`, `occupiedCount()`, `waitingCount()`, `recordCount()` | Status |
| `showFreeSlots()`, `showWaiting()`, `showDirections(slotId)` | Display helpers |

---

## Design decisions

| Topic | Decision |
|---|---|
| Capacity | 50 slots, all in one shared pool |
| User types | Regular and urgent. They differ only in the waiting queue |
| Waiting list | Max 10 vehicles, urgent first, regular promoted after 3 later arrivals |
| BST key | `ticketId` (auto-increment). The tree is not balanced |
| Entry time of a queued vehicle | Starts when it receives a slot, not when it joined the queue |
| Fee | 20 per hour (placeholder), rounded up, minimum 1 hour |
| Same-second exit | The exit time moves forward one second, and the fee is the 1-hour minimum |
| Registration numbers | Letters, digits and `-`, stored in upper case |
| Persistence plan | Save the records, the waiting queue (with priority and age) and the next ticket ID. Rebuild the graph, heap and hash table at startup |
| Graph | Static layout. Not persisted |

---

## Known limitations

- **The BST is not balanced.** Ticket IDs only increase, so the tree behaves like a linked list. Lookups are O(n). Records are never deleted, so the tree also grows past 50 entries over time.
- **The hourly rate is a placeholder.**
- **Registration normalization lives in two places:** `ParkingLot` and `VehicleHashTable`. They must stay in sync.
- **The hash table stores `entryTime`,** which duplicates the value in `ParkingRecord`.
- **`PriorityQueue` needs each internal `Queue` to hold at least 10 requests.** Otherwise a promotion could fail silently.
- **`history()` returns newest first,** not oldest first.

---

## Roadmap

- [x] Min-heap of free slots
- [x] Binary search tree of records
- [x] Hash table of parked vehicles
- [x] Graph, Dijkstra and sample layout
- [x] Priority queue with aging, waiting limit, contains and remove
- [ ] `ParkingLot` controller
- [ ] `FileManager`: save and load records, the waiting queue and the next ticket ID
  - needs hooks in `ParkingLot` and `PriorityQueue` (read the queue in order, restore a record, set the next ticket ID)
- [ ] Terminal menu (CLI)
- [ ] Standalone tests for the BST, hash table, record class and priority queue
- [ ] Update `docs/architecture.md` to match the code
- [ ] Optional: read the lot layout from a file
- [ ] Optional: balance the BST
- [ ] Optional: frontend

---

