#include <iostream>
using namespace std;

// Prim's Minimum Spanning Tree using a weighted adjacency matrix
// (Lecture 19, slide 4: weight stored in the matrix, 0 means "no edge").
// Time: O(V^2)

const int VERTEX_COUNT = 6;
const int INFINITE_WEIGHT = 1000000000;     // "not connected to the tree yet"

// Returns the vertex outside the tree with the cheapest connecting edge,
// or -1 if every vertex is already in the tree.
int findCheapestVertex(int cheapestEdgeWeight[], bool isInTree[])
{
    int cheapestVertex = -1;

    for (int vertex = 0; vertex < VERTEX_COUNT; vertex++)
    {
        if (!isInTree[vertex] &&
            (cheapestVertex == -1 || cheapestEdgeWeight[vertex] < cheapestEdgeWeight[cheapestVertex]))
        {
            cheapestVertex = vertex;
        }
    }
    return cheapestVertex;
}

// Prints every tree edge as (parent - vertex) with its weight, then the total.
void printSpanningTree(int parentVertex[], int cheapestEdgeWeight[])
{
    int totalWeight = 0;

    cout << "Edge \tWeight\n";
    for (int vertex = 0; vertex < VERTEX_COUNT; vertex++)
    {
        if (parentVertex[vertex] != -1)
        {
            cout << parentVertex[vertex] << " - " << vertex << "\t"
                 << cheapestEdgeWeight[vertex] << endl;
            totalWeight += cheapestEdgeWeight[vertex];
        }
    }
    cout << "Total MST weight = " << totalWeight << endl;
}

// Builds the minimum spanning tree starting from startVertex.
void primMinimumSpanningTree(int adjacencyMatrix[VERTEX_COUNT][VERTEX_COUNT], int startVertex)
{
    int cheapestEdgeWeight[VERTEX_COUNT];   // cheapest edge joining this vertex to the tree
    int parentVertex[VERTEX_COUNT];         // tree edge is (parentVertex[v], v)
    bool isInTree[VERTEX_COUNT];            // already added to the tree?

    // Step 1: nothing is connected yet
    for (int vertex = 0; vertex < VERTEX_COUNT; vertex++)
    {
        cheapestEdgeWeight[vertex] = INFINITE_WEIGHT;
        parentVertex[vertex] = -1;
        isInTree[vertex] = false;
    }
    cheapestEdgeWeight[startVertex] = 0;    // start vertex joins first, for free

    // Step 2: add one vertex to the tree in each round
    for (int round = 0; round < VERTEX_COUNT; round++)
    {
        int currentVertex = findCheapestVertex(cheapestEdgeWeight, isInTree);

        // remaining vertices cannot be reached (graph is not connected)
        if (currentVertex == -1 || cheapestEdgeWeight[currentVertex] == INFINITE_WEIGHT)
            break;

        isInTree[currentVertex] = true;

        // Step 3: a neighbour may now have a cheaper edge into the tree
        for (int neighbour = 0; neighbour < VERTEX_COUNT; neighbour++)
        {
            int edgeWeight = adjacencyMatrix[currentVertex][neighbour];

            bool edgeExists = (edgeWeight != 0);
            if (edgeExists && !isInTree[neighbour] && edgeWeight < cheapestEdgeWeight[neighbour])
            {
                cheapestEdgeWeight[neighbour] = edgeWeight;
                parentVertex[neighbour] = currentVertex;
            }
        }
    }

    // Step 4: show the result
    printSpanningTree(parentVertex, cheapestEdgeWeight);
}

int main()
{
    // 0 = no edge between the two vertices
    int adjacencyMatrix[VERTEX_COUNT][VERTEX_COUNT] = {
        { 0, 4, 3, 0, 0, 0 },
        { 4, 0, 1, 2, 5, 0 },
        { 3, 1, 0, 4, 5, 0 },
        { 0, 2, 4, 0, 2, 6 },
        { 0, 5, 5, 2, 0, 3 },
        { 0, 0, 0, 6, 3, 0 }
    };

    int startVertex = 0;
    primMinimumSpanningTree(adjacencyMatrix, startVertex);

    return 0;
}
