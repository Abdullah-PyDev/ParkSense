# ParkSense: Smart Parking Management System

A C++ data structures and algorithms project that manages a 50-slot parking lot. It combines five classic data structures, each with one clear job: a priority queue, a binary search tree, a min-heap, a hash table and a graph.

The project runs as a terminal application and also has a web frontend. The core logic is separated from input and output, so both interfaces use the same `ParkingLot` class without changing it. Data is saved to a plain text file, so nothing is lost when the program closes.

> **Project status:** the core logic, file persistence, the terminal menu and a redesigned web dashboard are implemented. See [Roadmap](#roadmap) for what is left.

---

## Table of contents

- [What it does](#what-it-does)
- [Screenshots](#screenshots)
- [Web dashboard](#web-dashboard)
- [How allocation works](#how-allocation-works)
- [Data structures](#data-structures)
- [Architecture](#architecture)
- [Project structure](#project-structure)
- [Running the project](#running-the-project)
- [Data persistence](#data-persistence)
- [Web API](#web-api)
- [Building and testing](#building-and-testing)
- [Usage from code](#usage-from-code)
- [Design decisions](#design-decisions)
- [Known limitations](#known-limitations)
- [Roadmap](#roadmap)

---

## What it does

- **Parks vehicles** in the nearest free slot to the entrance.
- **Rejects invalid and duplicate vehicles.** A registration number must be 3 to 10 characters of letters, digits and `-`, with at least one letter and one digit, and is stored in upper case. An owner name must be 1 to 50 characters with no control characters. A vehicle that is already parked or already waiting is rejected.
- **Queues vehicles when the lot is full.** Up to 10 vehicles can wait.
- **Serves urgent users first.** There are two kinds of users, regular and urgent. Regular users who wait too long are promoted, so nobody waits forever.
- **Assigns freed slots automatically.** When a vehicle leaves, the next waiting vehicle takes its slot immediately.
- **Calculates fees** at a flat hourly rate, rounded up to the next hour, with a minimum of one hour.
- **Keeps a history** of every visit, active or finished, and can search it by ticket, by registration number or by time range.
- **Gives directions** from the entrance to a slot using the shortest path through the lot layout.
- **Lets a waiting vehicle cancel** without losing the place of the others.
- **Saves its state to a text file** after every change and loads it again at startup, so parked vehicles, the waiting list and the history survive a restart.
- **Offers two interfaces:** a terminal menu and a web frontend (React) served by a small C++ HTTP server.

---

## Screenshots

**Dashboard.** Pick a zone tab to see its slots. The highlighted slot shows the route from the entrance. The side panels handle parking and check-out.

![Dashboard](docs/screenshots/01-dashboard.png)

**Parking a vehicle.** After a successful park, a banner shows the slot and ticket number, and the "Current parked" card starts a live duration timer and estimated fee.

![Park success](docs/screenshots/03-park-success.png)

**Records.** Search by registration or ticket, or load the full history.

![Records](docs/screenshots/05-records.png)

<details>
<summary>More screenshots (zone view and mobile)</summary>

![Zone C](docs/screenshots/02-zone-c.png)

<p>
  <img src="docs/screenshots/06-mobile-dashboard.png" alt="Mobile dashboard" width="300">
  <img src="docs/screenshots/07-mobile-top.png" alt="Mobile slot grid" width="300">
</p>

</details>

---

**3D vehicle view.** Click a parked car to inspect it in 3D. Drag to rotate, scroll to zoom, and pick a paint colour. The dialog also shows the owner, the live duration and the estimated fee, and has a check-out button.

![3D view, light](docs/screenshots/3d-view-light.png)

**Dark theme.** The sun/moon button in the top bar switches themes. The choice is remembered, and the first visit follows your system setting.

![3D view, dark](docs/screenshots/3d-view-dark.png)

---

## Web dashboard

The React frontend has three tabs:

| Tab | What it shows |
|---|---|
| **Dashboard** | Slot grid by zone, route to the selected slot, parking overview meter, "Book your parking" form, lot info (occupancy and waiting list), "Current parked" card with a live timer and estimated fee, and a check-out form |
| **Waiting** | The waiting list in serving order, with a cancel button for each vehicle |
| **Records** | Search by registration or ticket, or load the full history |

Things worth knowing:

- **Zones A to D are only a display grouping.** The frontend sorts the 50 slots by ID and cuts them into four groups (A1, A2, ... then B1, ...). The C++ side has no zones: all 50 slots are one shared pool and the nearest free slot always wins.
- **3D vehicle view:** clicking an occupied slot (or the "3D view" button on the Current parked card) opens a dialog with a 3D model of the car. The model is built in code with three.js, so there are no model files. It shows the real registration number on the plates. The colour is picked from the plate and can be changed with the swatches, but it is not saved. The viewer is loaded only when first opened, so it does not slow down the dashboard. If the browser has no WebGL, the dialog falls back to the flat car drawing.
- **Light and dark theme:** the toggle in the top bar stores the choice in the browser. Colours are CSS variables, so a new theme only needs a new set of values in `styles.css`.
- **Urgent user** is a switch on the booking form. It sends `urgent: true` to the waiting queue.
- **Live data:** the page refreshes from the API every 3 seconds, and the parked-duration timer ticks every second.
- **The bell** shows the number of waiting vehicles and opens the Waiting tab. The magnifier opens Records.
- **Responsive:** the layout stacks into a single column on phones.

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
    CLI["CLI (main.cpp)"] --> PL["ParkingLot<br/>(central controller)"]
    WEB["Web frontend<br/>via server.cpp"] --> PL

    PL --> PQ["PriorityQueue<br/>who is served next"]
    PL --> H["Heap<br/>nearest free slot"]
    PL --> HT["VehicleHashTable<br/>regNo to ticketId"]
    PL --> BST["ParkingBST<br/>all parking records"]
    PL --> G["ParkingGraph<br/>layout and directions"]
    PL -.-> FM["FileManager<br/>parksense.txt"]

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

```
ParkSense/
├── main.cpp                   terminal menu (CLI)
├── data_structures/
│   ├── heap.h                 min-heap of free slots
│   ├── hashtable.h            VehicleHashTable
│   ├── Queue.h                plain FIFO queue
│   ├── Priority_Queue.h       urgent/regular queues with aging
│   ├── ParkingGraph.h         layout graph and Dijkstra
│   └── ParkingBST.h/.cpp      binary search tree of records
├── models/
│   ├── ParkingRecord.h        one visit: ticket, owner, regNo, slot, times, fee
│   ├── ParkingRequest.h       one waiting vehicle
│   ├── ParkingSLot.h          slot ID and distance from the entrance
│   └── Parking_Layout.h       sample lot layout
├── managers/
│   ├── Parking_Lot.h          central controller
│   ├── PriorityScheduler.h    wrapper around the priority queue
│   └── FileManager.h          save and load parksense.txt
├── server/
│   ├── server.cpp             HTTP bridge: ParkingLot as a JSON API
│   ├── Makefile               build shortcut: make -C server
│   └── httplib.h              single-header HTTP library
├── docs/
│   └── screenshots/           images used in this README
└── frontend/                  React + Vite web interface (TypeScript)
    └── src/                   App.tsx, api.ts, styles.css, theme.ts, Icons.tsx
                               Car.tsx (flat car), Car3D.tsx (three.js model),
                               VehicleModal.tsx (3D dialog), paints.ts
```

The `tests/` folder is listed in `.gitignore`, so the test programs described below are not part of the repository.

---

## Running the project

**Requirements:** a C++11 compiler (`g++`). The web version also needs a C++17 compiler for the server and Node.js for the frontend.

### Terminal version

From the project root:

```bash
g++ -std=c++11 -o parksense main.cpp data_structures/ParkingBST.cpp
./parksense
```

On Windows run `parksense.exe`. The menu offers: park a vehicle, check out, search by registration or ticket, history (all, or the last N hours), free slots, waiting list, cancel a waiting vehicle, directions to a slot, and status. Choose `0` to exit.

### Web version

Build the server (Linux / macOS):

```bash
cd server
g++ -std=c++17 -O2 -I.. -I../data_structures -I../models -I../managers \
    server.cpp ../data_structures/ParkingBST.cpp -o parksense -pthread
```

On Windows, replace `-pthread` with `-lws2_32 -lwsock32`, and name the output `parksense.exe`. A `make -C server` shortcut also exists.

Build the frontend once (needs Node.js; `npm install` also downloads three.js for the 3D view):

```bash
cd frontend
npm install
npm run build
```

Start the server from the `server` folder and open <http://localhost:8080>:

```bash
./parksense 8080
```

Optional arguments: `./parksense <port> <frontend-folder> <data-file>`.

While editing the UI you can instead keep the server running and use `npm run dev` in `frontend/`. It proxies `/api` to port 8080.

---

## Data persistence

`FileManager` saves the state that cannot be rebuilt and loads it back at startup. The graph, the free-slot heap and the hash table are **not** saved. They are rebuilt from the saved records:

- a record that is still active (exit time 0) puts its slot out of the heap and its vehicle into the hash table;
- every other slot goes back into the heap.

**When it saves:** after every park, check-out and cancel, and once more when the terminal version exits.

**When it loads:** at startup. If the file is missing or damaged, the program starts with an empty lot.

**File format** (`parksense.txt`, plain text, values separated by spaces):

```
51                                         next ticket number
2                                          number of records
2 CAR-2 2 1796461092 0 0 Owner 2           ticket regNo slot entryTime exitTime fee owner
1 CAR-1 1 1796461092 0 0 Owner 1
1                                          number of waiting vehicles
W-1 0 1 Smith, John                        regNo priority aging owner
```

An exit time of `0` means the vehicle is still parked. The owner name is last on its line, so it may contain spaces and commas.

`ParkingLot` has a few methods that exist only for loading: `nextTicketNumber()`, `setNextTicketId()`, `restoreRecord()` and `restoreWaiting()`. They reject data that does not fit, for example a duplicate ticket or a slot that is already taken.

The data file is created in the folder the program is started from. The terminal version and the server share data only when both use the same file. Do not run both at the same time on one file.

---

## Web API

`server.cpp` exposes `ParkingLot` as JSON. It only translates HTTP to `ParkingLot` calls. A mutex serializes every call because `ParkingLot` is not thread-safe.

| Method | Path | Purpose |
|---|---|---|
| GET | `/api/status` | Free, occupied, waiting and record counts, hourly rate |
| GET | `/api/slots` | All 50 slots with distance and the parked vehicle, if any |
| GET | `/api/waiting` | The waiting list in serving order |
| GET | `/api/history?from=&to=` | Records, optionally limited by unix time range |
| GET | `/api/search?reg=` or `?ticket=` | Find records by registration number or ticket |
| GET | `/api/directions/{slot}` | Shortest path from the entrance to a slot |
| POST | `/api/park` | Body: `regNo`, `ownerName`, `urgent` |
| POST | `/api/leave` | Body: `regNo` |
| DELETE | `/api/waiting/{regNo}` | Cancel a waiting vehicle |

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

`FileManager`, the terminal menu and the server were checked by hand: fill the lot, queue vehicles, check out, restart, and confirm that the state comes back.

---

## Usage from code

`ParkingLot` never reads input or prints results. It returns small result structs. The current time is passed in as seconds, for example `time(NULL)`, which also makes it easy to test.

```cpp
ParkingLot lot;

ParkResult p = lot.parkVehicle("abc-123", "Ali", false, time(NULL));
// p.status: PARK_OK, PARK_QUEUED, PARK_INVALID, PARK_INVALID_OWNER,
//           PARK_DUPLICATE, PARK_FULL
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
| `nextTicketNumber()`, `setNextTicketId()`, `restoreRecord()`, `restoreWaiting()` | Used by `FileManager` when loading |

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
| Registration numbers | 3 to 10 characters, letters, digits and `-`, at least one letter and one digit, stored in upper case. Checked for new vehicles only, so older saved data still loads |
| Owner names | 1 to 50 characters after trimming, no control characters (a newline would corrupt the save file) |
| Persistence | Plain text file `parksense.txt`. Saves the records, the waiting queue (with priority and age) and the next ticket ID. The graph, heap and hash table are rebuilt at startup |
| Graph | Static layout. Not persisted |

---

## Known limitations

- **The BST is not balanced.** Ticket IDs only increase, so the tree behaves like a linked list. Lookups are O(n). Records are never deleted, so the tree also grows past 50 entries over time.
- **The hourly rate is a placeholder.**
- **The 3D car is one generic model.** Every vehicle is the same hatchback in a different colour, because the system does not record the vehicle type or make.
- **Registration normalization lives in two places:** `ParkingLot` and `VehicleHashTable`. They must stay in sync.
- **The hash table stores `entryTime`,** which duplicates the value in `ParkingRecord`.
- **`PriorityQueue` needs each internal `Queue` to hold at least 10 requests.** Otherwise a promotion could fail silently.
- **`history()` returns newest first,** not oldest first.
- **Saving is simple.** The file is rewritten in place, so a crash in the middle of a save could damage it. A damaged file is ignored and the program starts empty.
- **One data file, one program.** The terminal version and the server do not know about each other's changes. Run only one at a time on the same file.
- **Registration numbers cannot contain spaces,** because the file format separates values with spaces. The validation already rejects them.
- **The registration rule is a sanity check, not a plate format.** It blocks inputs such as `-` or `1` but does not check that a number matches a real plate pattern.

---

## Roadmap

- [x] Min-heap of free slots
- [x] Binary search tree of records
- [x] Hash table of parked vehicles
- [x] Graph, Dijkstra and sample layout
- [x] Priority queue with aging, waiting limit, contains and remove
- [x] `ParkingLot` controller
- [x] `FileManager`: save and load records, the waiting queue and the next ticket ID
- [x] Terminal menu (CLI)
- [x] Standalone tests for the BST, hash table, record class and priority queue
- [ ] Add `docs/architecture.md` (the diagrams currently live in this README)
- [ ] Optional: read the lot layout from a file
- [ ] Optional: balance the BST
- [x] Web frontend and HTTP server
- [x] Redesigned dashboard (zone tabs, live timer, mobile layout)
- [x] 3D vehicle view and light/dark theme

---