#include <iostream>
using namespace std;

// Dijkstra's Shortest Path (single source -> every vertex)
// Follows the course slides:
//   - Lecture 19 (Graphs II): weighted adjacency list (slide calls the node SingleNode)
//   - Lecture 16/17 (Binary Heap): 1-indexed min heap with
//     insert + PercolateUp_Min and deleteMin + MIN_HEAPIFY
//   - Lecture 16: "Dijkstra algorithm ... use priority queue"
// Weights must NOT be negative.
// Time: O((V + E) log V)     No STL containers used.

const double INFINITE_DISTANCE = 1e18;      // "not reached yet"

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
// One heap entry: a vertex and the shortest distance found so far for it
class HeapEntry
{
public:
    double distance;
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
               heapArray[index].distance < heapArray[parentIndex(index)].distance)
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
            heapArray[leftChild].distance < heapArray[smallestIndex].distance)
            smallestIndex = leftChild;
        if (rightChild <= heapSize &&
            heapArray[rightChild].distance < heapArray[smallestIndex].distance)
            smallestIndex = rightChild;

        if (smallestIndex != index)
        {
            swapEntries(index, smallestIndex);
            percolateDown(smallestIndex);
        }
    }

    // Slide: Insert - put the entry in the next free slot, then percolate it up
    void insert(double distance, int vertex)
    {
        heapSize = heapSize + 1;
        heapArray[heapSize].distance = distance;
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

    // Undirected: put the edge in BOTH lists (insert at head).
    // For a DIRECTED graph delete the second line.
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

    // previousVertex[] goes backwards (target -> source), so print the earlier part first
    void printPath(int previousVertex[], int targetVertex)
    {
        if (previousVertex[targetVertex] != -1)
        {
            printPath(previousVertex, previousVertex[targetVertex]);
            cout << " -> ";
        }
        cout << targetVertex;
    }

    void dijkstraShortestPaths(int sourceVertex)
    {
        double* shortestDistance = new double[vertexCount];    // best distance found so far
        int* previousVertex = new int[vertexCount];             // vertex before v on that path
        bool* isFinalized = new bool[vertexCount];              // distance can no longer change?

        // Step 1: every distance = infinity, nothing finalized
        for (int vertex = 0; vertex < vertexCount; vertex++)
        {
            shortestDistance[vertex] = INFINITE_DISTANCE;
            previousVertex[vertex] = -1;
            isFinalized[vertex] = false;
        }

        // Each edge can be inserted at most twice (once per direction) + the source
        MinHeap priorityQueue(2 * edgeCount + 1);

        // Step 2: source is 0 away from itself
        shortestDistance[sourceVertex] = 0;
        priorityQueue.insert(0, sourceVertex);

        // Step 3: repeatedly take the closest vertex that is not finalized yet
        while (!priorityQueue.isEmpty())
        {
            int currentVertex = priorityQueue.deleteMin().vertex;

            if (isFinalized[currentVertex])     // old copy (a shorter one came out earlier) -> skip
                continue;

            isFinalized[currentVertex] = true;  // shortestDistance[currentVertex] is now FINAL

            // Step 4: RELAX every edge (currentVertex, neighbour)
            for (AdjacencyNode* edge = adjacencyList[currentVertex]; edge != NULL; edge = edge->nextNode)
            {
                int neighbour = edge->neighbourVertex;
                double distanceThroughCurrent = shortestDistance[currentVertex] + edge->edgeWeight;

                // Is  source -> ... -> currentVertex -> neighbour  shorter than what neighbour has?
                if (!isFinalized[neighbour] && distanceThroughCurrent < shortestDistance[neighbour])
                {
                    shortestDistance[neighbour] = distanceThroughCurrent;
                    previousVertex[neighbour] = currentVertex;
                    priorityQueue.insert(shortestDistance[neighbour], neighbour);
                }
            }
        }

        // Step 5: print distance + path for every vertex
        cout << "\nFrom source " << sourceVertex << ":\n";
        cout << "Vertex\tDist\tPath\n";
        for (int vertex = 0; vertex < vertexCount; vertex++)
        {
            cout << vertex << "\t";
            if (shortestDistance[vertex] == INFINITE_DISTANCE)
                cout << "INF\tUNREACHABLE";
            else
            {
                cout << shortestDistance[vertex] << "\t";
                printPath(previousVertex, vertex);
            }
            cout << endl;
        }

        delete[] shortestDistance;
        delete[] previousVertex;
        delete[] isFinalized;
    }
};

int main()
{
    // Same graph as Dijkstra_MinHeap.cpp (vertex 6 has no edges)
    Graph roadGraph(7);
    roadGraph.addEdge(0, 1, 4);
    roadGraph.addEdge(0, 2, 1);
    roadGraph.addEdge(2, 1, 2);
    roadGraph.addEdge(1, 3, 5);
    roadGraph.addEdge(2, 3, 8);
    roadGraph.addEdge(3, 4, 3);
    roadGraph.addEdge(4, 5, 1);
    roadGraph.addEdge(2, 5, 20);

    cout << "Adjacency list:\n";
    roadGraph.printGraph();

    int sourceVertex = 0;
    roadGraph.dijkstraShortestPaths(sourceVertex);

    return 0;
}
