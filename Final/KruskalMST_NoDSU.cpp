#include <iostream>
using namespace std;

// Kruskal's Minimum Spanning Tree - NO STL, NO Disjoint Set Union
//   1. Put every edge in an array
//   2. Sort the edges by weight (insertion sort)
//   3. componentId[v] = which group (component) vertex v belongs to.
//      An edge (u, v) is kept only if componentId[u] != componentId[v].
//      When kept, every vertex of v's group is relabelled to u's group.
//   4. Stop after V - 1 edges
// Time: O(E^2) for insertion sort + O(V) per accepted edge -> O(E^2 + V^2)

// ---------------- one edge of the graph ----------------
class Edge
{
public:
    int source;
    int destination;
    int weight;
};

// ---------------- Insertion sort on edges, by weight ----------------
void sortEdgesByWeight(Edge edges[], int edgeCount)
{
    for (int i = 1; i < edgeCount; i++)
    {
        Edge current = edges[i];
        int j = i - 1;

        // shift heavier edges one place right
        while (j >= 0 && edges[j].weight > current.weight)
        {
            edges[j + 1] = edges[j];
            j--;
        }
        edges[j + 1] = current;
    }
}

// ---------------- Graph stored as an edge list ----------------
class Graph
{
public:
    int vertexCount;
    int edgeCount;
    int capacity;
    Edge* edges;

    Graph(int numberOfVertices, int maximumEdges)
    {
        vertexCount = numberOfVertices;
        edgeCount = 0;
        capacity = maximumEdges;
        edges = new Edge[capacity];
    }

    ~Graph()
    {
        delete[] edges;
    }

    void addEdge(int source, int destination, int weight)
    {
        if (edgeCount == capacity)
        {
            cout << "Edge array is full\n";
            return;
        }
        edges[edgeCount].source = source;
        edges[edgeCount].destination = destination;
        edges[edgeCount].weight = weight;
        edgeCount++;
    }

    void kruskalMST()
    {
        // Step 1: sort all edges, cheapest first
        sortEdgesByWeight(edges, edgeCount);

        // Step 2: every vertex starts in its own group
        int* componentId = new int[vertexCount];
        for (int vertex = 0; vertex < vertexCount; vertex++)
            componentId[vertex] = vertex;

        Edge* treeEdges = new Edge[vertexCount - 1];
        int treeEdgeCount = 0;
        int totalWeight = 0;

        cout << "Edges in sorted order:\n";

        // Step 3: go through edges from cheapest to most expensive
        for (int i = 0; i < edgeCount && treeEdgeCount < vertexCount - 1; i++)
        {
            Edge current = edges[i];
            int sourceGroup = componentId[current.source];
            int destinationGroup = componentId[current.destination];

            cout << current.source << " - " << current.destination
                 << " (" << current.weight << ")  ";

            if (sourceGroup == destinationGroup)
            {
                cout << "REJECT (cycle)\n";             // already connected -> skip
                continue;
            }

            // keep the edge
            treeEdges[treeEdgeCount++] = current;
            totalWeight += current.weight;
            cout << "ACCEPT\n";

            // merge the two groups: everyone in destinationGroup joins sourceGroup
            for (int vertex = 0; vertex < vertexCount; vertex++)
            {
                if (componentId[vertex] == destinationGroup)
                    componentId[vertex] = sourceGroup;
            }
        }

        // Step 4: print the result
        if (treeEdgeCount != vertexCount - 1)
        {
            cout << "\nGraph is not connected: no spanning tree\n";
        }
        else
        {
            cout << "\nEdge \tWeight\n";
            for (int i = 0; i < treeEdgeCount; i++)
                cout << treeEdges[i].source << " - " << treeEdges[i].destination
                     << "\t" << treeEdges[i].weight << endl;
            cout << "Total MST weight = " << totalWeight << endl;
        }

        delete[] componentId;
        delete[] treeEdges;
    }
};

int main()
{
    // CS 22 practice-final graph: A=0 B=1 C=2 D=3 E=4 F=5   (answer: 66)
    Graph examGraph(6, 8);
    examGraph.addEdge(0, 1, 13);    // A - B
    examGraph.addEdge(1, 2, 5);     // B - C
    examGraph.addEdge(0, 3, 10);    // A - D
    examGraph.addEdge(1, 3, 17);    // B - D
    examGraph.addEdge(1, 4, 20);    // B - E
    examGraph.addEdge(1, 5, 18);    // B - F
    examGraph.addEdge(2, 4, 22);    // C - E
    examGraph.addEdge(2, 5, 30);    // C - F

    examGraph.kruskalMST();

    return 0;
}
