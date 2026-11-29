#ifndef PARKING_GRAPH_H
#define PARKING_GRAPH_H

#include <iostream>

using namespace std;

// Layout of the parking lot (undirected, weighted graph).
//
// Node IDs:
//   0          = entrance
//   1 .. 50    = parking spots (node ID == slotID, so no mapping is needed)
//   51 .. 63   = junctions (lane crossings)
//
// The graph stores ONLY the layout. It knows nothing about vehicles
// or whether a spot is free. Its jobs are:
//   1. give every spot its distanceFromEntrance (used by the Heap)
//   2. give directions from the entrance to a spot
//
// Stored as an adjacency list inside fixed arrays (no STL, no new/delete).
class ParkingGraph
{
public:

    static const int MAX_NODES = 64;
    static const int ENTRANCE = 0;
    static const int LAST_SLOT_ID = 50;   // IDs above this are junctions
    static const int INF = 1000000000;    // "not reachable"

private:

    static const int MAX_EDGES = 256;     // each road uses 2 entries

    struct Edge
    {
        int to;
        int weight;
        int next;     // next edge of the same node, -1 = end of list
    };

    Edge edges[MAX_EDGES];
    int edgeCount;

    int head[MAX_NODES];      // first edge of each node, -1 = none
    bool exists[MAX_NODES];
    int nodeCount;

    // Results of the last Dijkstra run
    int dist[MAX_NODES];
    int parent[MAX_NODES];
    bool computed;

    bool validId(int id) const
    {
        return id >= 0 && id < MAX_NODES;
    }

    bool hasEdge(int a, int b) const
    {
        for (int e = head[a]; e != -1; e = edges[e].next)
        {
            if (edges[e].to == b)
            {
                return true;
            }
        }

        return false;
    }

    void addDirected(int from, int to, int weight)
    {
        edges[edgeCount].to = to;
        edges[edgeCount].weight = weight;
        edges[edgeCount].next = head[from];
        head[from] = edgeCount;
        edgeCount++;
    }

    void printNode(int id) const
    {
        if (id == ENTRANCE)
        {
            cout << "Entrance";
        }
        else if (id <= LAST_SLOT_ID)
        {
            cout << "Slot " << id;
        }
        else
        {
            cout << "Junction " << id;
        }
    }

public:

    ParkingGraph()
    {
        edgeCount = 0;
        nodeCount = 0;
        computed = false;

        for (int i = 0; i < MAX_NODES; i++)
        {
            head[i] = -1;
            exists[i] = false;
            dist[i] = INF;
            parent[i] = -1;
        }

        // The entrance always exists
        addNode(ENTRANCE);
    }

    // Register a node. False if the ID is invalid or already used.
    bool addNode(int id)
    {
        if (!validId(id) || exists[id])
        {
            return false;
        }

        exists[id] = true;
        nodeCount++;
        computed = false;

        return true;
    }

    bool hasNode(int id) const
    {
        return validId(id) && exists[id];
    }

    int size() const
    {
        return nodeCount;
    }

    // Add a two-way road. Returns false (and changes nothing) if a node
    // is missing, the weight is not positive, the road already exists,
    // or there is no space left.
    bool addEdge(int a, int b, int weight)
    {
        if (!hasNode(a) || !hasNode(b) || a == b || weight <= 0)
        {
            return false;
        }

        if (edgeCount + 2 > MAX_EDGES || hasEdge(a, b))
        {
            return false;
        }

        addDirected(a, b, weight);
        addDirected(b, a, weight);
        computed = false;

        return true;
    }

    // Dijkstra from the entrance. Simple O(V^2) version: at most 64 nodes,
    // so no priority queue is needed. Call this after the layout is built
    // and again whenever the layout changes.
    void computeFromEntrance()
    {
        bool visited[MAX_NODES];

        for (int i = 0; i < MAX_NODES; i++)
        {
            dist[i] = INF;
            parent[i] = -1;
            visited[i] = false;
        }

        dist[ENTRANCE] = 0;

        for (int round = 0; round < nodeCount; round++)
        {
            // Pick the closest node not processed yet
            int u = -1;

            for (int i = 0; i < MAX_NODES; i++)
            {
                if (exists[i] && !visited[i] && dist[i] < INF &&
                    (u == -1 || dist[i] < dist[u]))
                {
                    u = i;
                }
            }

            if (u == -1)
            {
                break;   // everything left is unreachable
            }

            visited[u] = true;

            // Try to shorten the way to each neighbour
            for (int e = head[u]; e != -1; e = edges[e].next)
            {
                int v = edges[e].to;
                int newDist = dist[u] + edges[e].weight;

                if (!visited[v] && newDist < dist[v])
                {
                    dist[v] = newDist;
                    parent[v] = u;
                }
            }
        }

        computed = true;
    }

    bool isComputed() const
    {
        return computed;
    }

    // Distance from the entrance, or -1 if the node does not exist,
    // is unreachable, or computeFromEntrance() has not been called.
    int distanceFromEntrance(int id) const
    {
        if (!computed || !hasNode(id) || dist[id] >= INF)
        {
            return -1;
        }

        return dist[id];
    }

    // Fills path[] with node IDs from the entrance to id (both included)
    // and returns how many were written. Returns 0 if there is no path
    // or maxLen is too small.
    int getPath(int id, int path[], int maxLen) const
    {
        if (distanceFromEntrance(id) == -1)
        {
            return 0;
        }

        // Walk back from id to the entrance, then reverse
        int temp[MAX_NODES];
        int length = 0;
        int current = id;

        while (current != -1 && length < MAX_NODES)
        {
            temp[length] = current;
            length++;
            current = parent[current];
        }

        if (length > maxLen)
        {
            return 0;
        }

        for (int i = 0; i < length; i++)
        {
            path[i] = temp[length - 1 - i];
        }

        return length;
    }

    // Print directions such as: Entrance -> Junction 51 -> Slot 3
    void printPath(int id) const
    {
        int path[MAX_NODES];
        int length = getPath(id, path, MAX_NODES);

        if (length == 0)
        {
            cout << "No route available." << endl;
            return;
        }

        for (int i = 0; i < length; i++)
        {
            if (i > 0)
            {
                cout << " -> ";
            }

            printNode(path[i]);
        }

        cout << "  (distance " << dist[id] << ")" << endl;
    }
};

#endif