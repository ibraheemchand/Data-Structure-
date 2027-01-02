#include <iostream>
using namespace std;

// Kruskal's Minimum Spanning Tree - NO STL
//   1. Put every edge in an array
//   2. Sort the edges by weight (own merge sort)
//   3. Take edges from cheapest to most expensive; keep an edge only if it
//      joins two DIFFERENT components (checked with Union-Find / Disjoint Set)
//   4. Stop after V - 1 edges
// Time: O(E log E) for sorting + almost O(1) per Union-Find operation

// ---------------- one edge of the graph ----------------
class Edge
{
public:
    int source;
    int destination;
    int weight;
};

// ---------------- Union-Find (Disjoint Set) ----------------
// Every vertex starts in its own set. find() gives the set's representative (root).
class DisjointSet
{
public:
    int* parent;    // parent[v] = parent of v in its set's tree (root points to itself)
    int* rank;      // rough height of the tree, used to keep trees short
    int size;

    DisjointSet(int numberOfVertices)
    {
        size = numberOfVertices;
        parent = new int[size];
        rank = new int[size];
        for (int vertex = 0; vertex < size; vertex++)
        {
            parent[vertex] = vertex;    // each vertex is its own root
            rank[vertex] = 0;
        }
    }

    ~DisjointSet()
    {
        delete[] parent;
        delete[] rank;
    }

    // Returns the root of vertex's set.
    // Path compression: everything on the way points straight to the root afterwards.
    int find(int vertex)
    {
        if (parent[vertex] != vertex)
            parent[vertex] = find(parent[vertex]);
        return parent[vertex];
    }

    // Joins the sets of a and b. Returns false if they were already in the same set
    // (adding that edge would make a CYCLE).
    bool unionSets(int a, int b)
    {
        int rootA = find(a);
        int rootB = find(b);

        if (rootA == rootB)
            return false;

        // Union by rank: hang the shorter tree under the taller one
        if (rank[rootA] < rank[rootB])
            parent[rootA] = rootB;
        else if (rank[rootA] > rank[rootB])
            parent[rootB] = rootA;
        else
        {
            parent[rootB] = rootA;
            rank[rootA]++;
        }
        return true;
    }
};

// ---------------- Merge sort on edges, by weight ----------------
void merge(Edge edges[], int left, int middle, int right)
{
    int leftSize = middle - left + 1;
    int rightSize = right - middle;

    Edge* leftPart = new Edge[leftSize];
    Edge* rightPart = new Edge[rightSize];

    for (int i = 0; i < leftSize; i++)
        leftPart[i] = edges[left + i];
    for (int j = 0; j < rightSize; j++)
        rightPart[j] = edges[middle + 1 + j];

    int i = 0, j = 0, k = left;
    while (i < leftSize && j < rightSize)
    {
        if (leftPart[i].weight <= rightPart[j].weight)  // <= keeps equal edges in input order
            edges[k++] = leftPart[i++];
        else
            edges[k++] = rightPart[j++];
    }
    while (i < leftSize)
        edges[k++] = leftPart[i++];
    while (j < rightSize)
        edges[k++] = rightPart[j++];

    delete[] leftPart;
    delete[] rightPart;
}

void mergeSort(Edge edges[], int left, int right)
{
    if (left >= right)
        return;

    int middle = left + (right - left) / 2;
    mergeSort(edges, left, middle);
    mergeSort(edges, middle + 1, right);
    merge(edges, left, middle, right);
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
        mergeSort(edges, 0, edgeCount - 1);

        // Step 2: every vertex starts as its own component
        DisjointSet components(vertexCount);

        Edge* treeEdges = new Edge[vertexCount - 1];
        int treeEdgeCount = 0;
        int totalWeight = 0;

        cout << "Edges in sorted order:\n";

        // Step 3: go through edges from cheapest to most expensive
        for (int i = 0; i < edgeCount && treeEdgeCount < vertexCount - 1; i++)
        {
            Edge current = edges[i];
            cout << current.source << " - " << current.destination
                 << " (" << current.weight << ")  ";

            if (components.unionSets(current.source, current.destination))
            {
                treeEdges[treeEdgeCount++] = current;   // joins two components -> keep
                totalWeight += current.weight;
                cout << "ACCEPT\n";
            }
            else
            {
                cout << "REJECT (cycle)\n";             // same component -> skip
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

        delete[] treeEdges;
    }
};

int main()
{
    // Same graph as Lab 15 Prim's (PrimMST_Lab15-P1.cpp): answer should also be 11
    Graph campusGraph(6, 10);
    campusGraph.addEdge(0, 1, 4);
    campusGraph.addEdge(0, 2, 3);
    campusGraph.addEdge(1, 2, 1);
    campusGraph.addEdge(1, 3, 2);
    campusGraph.addEdge(1, 4, 5);
    campusGraph.addEdge(2, 3, 4);
    campusGraph.addEdge(2, 4, 5);
    campusGraph.addEdge(3, 4, 2);
    campusGraph.addEdge(3, 5, 6);
    campusGraph.addEdge(4, 5, 3);

    campusGraph.kruskalMST();

    return 0;
}
