#include <iostream>
using namespace std;

// Prim's Minimum Spanning Tree
// Follows the course slides:
//   - Lecture 19 (Graphs II): weighted adjacency list (slide calls the node SingleNode)
//   - Lecture 16/17 (Binary Heap): 1-indexed min heap with
//     insert + PercolateUp_Min and deleteMin + MIN_HEAPIFY
//   - Lecture 16: "Prim's algorithm for MST uses priority queue"
// Time: O((V + E) log V)     No STL containers used.

const double INFINITE_WEIGHT = 1e18;        // "not connected to the tree yet"

// ---------------- Adjacency list node (Lecture 19, slide 10: SingleNode) ----------------
class AdjacencyNode
{
public:
    int neighbourVertex;        // vertex at the other end of the edge
    double edgeWeight;          // weight of that edge
    AdjacencyNode* nextNode;    // next neighbour in the list

    AdjacencyNode(int neighbour, double weight, AdjacencyNode* next)
    {
        neighbourVertex = neighbour;
        edgeWeight = weight;
        nextNode = next;
    }
};

// ---------------- Min heap (Lecture 16/17) ----------------
// One heap entry: a vertex and the cheapest edge found so far that joins it to the tree
class HeapEntry
{
public:
    double edgeWeight;
    int vertex;
};

class MinHeap
{
public:
    HeapEntry* heapArray;       // 1-indexed like the slides: heapArray[1] is the root
    int heapSize;               // number of entries currently in the heap

    MinHeap(int capacity)
    {
        heapArray = new HeapEntry[capacity + 1];
        heapSize = 0;
    }

    ~MinHeap()
    {
        delete[] heapArray;
    }

    bool isEmpty()
    {
        return heapSize == 0;
    }

    int parentIndex(int index)     { return index / 2; }
    int leftChildIndex(int index)  { return 2 * index; }
    int rightChildIndex(int index) { return 2 * index + 1; }

    void swapEntries(int firstIndex, int secondIndex)
    {
        HeapEntry temporary = heapArray[firstIndex];
        heapArray[firstIndex] = heapArray[secondIndex];
        heapArray[secondIndex] = temporary;
    }

    // Slide: PercolateUp_Min - move a new entry up until its parent is smaller
    void percolateUp(int index)
    {
        while (parentIndex(index) >= 1 &&
               heapArray[index].edgeWeight < heapArray[parentIndex(index)].edgeWeight)
        {
            swapEntries(index, parentIndex(index));
            index = parentIndex(index);
        }
    }

    // Slide: MIN_HEAPIFY - move an entry down until both children are bigger
    void percolateDown(int index)
    {
        int leftChild = leftChildIndex(index);
        int rightChild = rightChildIndex(index);
        int smallestIndex = index;

        if (leftChild <= heapSize &&
            heapArray[leftChild].edgeWeight < heapArray[smallestIndex].edgeWeight)
            smallestIndex = leftChild;
        if (rightChild <= heapSize &&
            heapArray[rightChild].edgeWeight < heapArray[smallestIndex].edgeWeight)
            smallestIndex = rightChild;

        if (smallestIndex != index)
        {
            swapEntries(index, smallestIndex);
            percolateDown(smallestIndex);
        }
    }

    // Slide: Insert - put the entry in the next free slot, then percolate it up
    void insert(double edgeWeight, int vertex)
    {
        heapSize = heapSize + 1;
        heapArray[heapSize].edgeWeight = edgeWeight;
        heapArray[heapSize].vertex = vertex;
        percolateUp(heapSize);
    }

    // Slide: deleteMin - take the root, move the last entry to the root, percolate down
    HeapEntry deleteMin()
    {
        HeapEntry minimumEntry = heapArray[1];
        heapArray[1] = heapArray[heapSize];
        heapSize = heapSize - 1;
        percolateDown(1);
        return minimumEntry;
    }
};

// ---------------- Graph ----------------
class Graph
{
public:
    int vertexCount;
    int edgeCount;
    AdjacencyNode** adjacencyList;  // adjacencyList[v] = head of v's neighbour list

    Graph(int numberOfVertices)
    {
        vertexCount = numberOfVertices;
        edgeCount = 0;
        adjacencyList = new AdjacencyNode*[vertexCount];
        for (int vertex = 0; vertex < vertexCount; vertex++)
            adjacencyList[vertex] = NULL;
    }

    ~Graph()
    {
        for (int vertex = 0; vertex < vertexCount; vertex++)
        {
            while (adjacencyList[vertex] != NULL)
            {
                AdjacencyNode* nodeToDelete = adjacencyList[vertex];
                adjacencyList[vertex] = nodeToDelete->nextNode;
                delete nodeToDelete;
            }
        }
        delete[] adjacencyList;
    }

    // Undirected: put the edge in BOTH lists (insert at head)
    void addEdge(int firstVertex, int secondVertex, double weight)
    {
        adjacencyList[firstVertex] = new AdjacencyNode(secondVertex, weight, adjacencyList[firstVertex]);
        adjacencyList[secondVertex] = new AdjacencyNode(firstVertex, weight, adjacencyList[secondVertex]);
        edgeCount++;
    }

    void printGraph()
    {
        for (int vertex = 0; vertex < vertexCount; vertex++)
        {
            cout << vertex << " -> ";
            for (AdjacencyNode* current = adjacencyList[vertex]; current != NULL; current = current->nextNode)
                cout << current->neighbourVertex << "(" << current->edgeWeight << ") ";
            cout << endl;
        }
    }

    void primMinimumSpanningTree(int startVertex)
    {
        double* cheapestEdgeWeight = new double[vertexCount];  // cheapest edge joining v to the tree
        int* parentVertex = new int[vertexCount];               // tree edge is (parentVertex[v], v)
        bool* isInTree = new bool[vertexCount];                 // already added to the tree?

        // Step 1: nothing is connected yet
        for (int vertex = 0; vertex < vertexCount; vertex++)
        {
            cheapestEdgeWeight[vertex] = INFINITE_WEIGHT;
            parentVertex[vertex] = -1;
            isInTree[vertex] = false;
        }

        // Each edge can be inserted at most twice (once per direction) + the start vertex
        MinHeap priorityQueue(2 * edgeCount + 1);

        // Step 2: start vertex joins first, for free
        cheapestEdgeWeight[startVertex] = 0;
        priorityQueue.insert(0, startVertex);

        double totalWeight = 0;

        // Step 3: repeatedly take the cheapest vertex that is not in the tree yet
        while (!priorityQueue.isEmpty())
        {
            int currentVertex = priorityQueue.deleteMin().vertex;

            if (isInTree[currentVertex])    // old copy (a cheaper one came out earlier) -> skip
                continue;

            isInTree[currentVertex] = true; // joins using edge (parentVertex, currentVertex)
            totalWeight += cheapestEdgeWeight[currentVertex];

            // Step 4: a neighbour may now have a cheaper edge into the tree
            for (AdjacencyNode* edge = adjacencyList[currentVertex]; edge != NULL; edge = edge->nextNode)
            {
                int neighbour = edge->neighbourVertex;

                // DIFFERENCE from Dijkstra: compare the edge weight alone, NOT distance + weight
                if (!isInTree[neighbour] && edge->edgeWeight < cheapestEdgeWeight[neighbour])
                {
                    cheapestEdgeWeight[neighbour] = edge->edgeWeight;
                    parentVertex[neighbour] = currentVertex;
                    priorityQueue.insert(cheapestEdgeWeight[neighbour], neighbour);
                }
            }
        }

        // Step 5: print the tree edges
        cout << "\nEdge \tWeight\n";
        for (int vertex = 0; vertex < vertexCount; vertex++)
        {
            if (parentVertex[vertex] != -1)
                cout << parentVertex[vertex] << " - " << vertex << " \t" << cheapestEdgeWeight[vertex] << endl;
        }
        cout << "Total MST weight = " << totalWeight << endl;

        delete[] cheapestEdgeWeight;
        delete[] parentVertex;
        delete[] isInTree;
    }
};

int main()
{
    // Same graph as Lab 15 (PrimMST_Lab15-P1.cpp), as an adjacency list
    Graph campusGraph(6);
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

    cout << "Adjacency list:\n";
    campusGraph.printGraph();

    int startVertex = 0;
    campusGraph.primMinimumSpanningTree(startVertex);

    return 0;
}
