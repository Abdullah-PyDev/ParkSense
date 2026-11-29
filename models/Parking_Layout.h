#ifndef PARKING_LAYOUT_H
#define PARKING_LAYOUT_H

#include "../data_structures/ParkingGraph.h"

// Sample layout: 5 junctions in a row, 10 spots per junction.
//   Entrance(0) -10- J51 -10- J52 -10- J53 -10- J54 -10- J55
//   Spots: 1-10 at J51, 11-20 at J52, ..., 41-50 at J55
void buildDefaultLayout(ParkingGraph& graph)
{
    int previous = ParkingGraph::ENTRANCE;

    for (int j = 0; j < 5; j++)
    {
        int junction = 51 + j;

        graph.addNode(junction);
        graph.addEdge(previous, junction, 10);

        for (int k = 0; k < 10; k++)
        {
            int slotId = j * 10 + k + 1;

            graph.addNode(slotId);
            graph.addEdge(junction, slotId, 3 + k);
        }

        previous = junction;
    }

    graph.computeFromEntrance();
}

#endif