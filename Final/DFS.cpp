#include <iostream>
using namespace std;

// Depth-First Search, written from the course slides:
//   Version 1: Lecture 20 (Graphs III), slide 28  - stack with top()/peek
//   Version 2: Lecture 20.1 (Graph Traversal Special), slide 45 - white/gray/black + Pop
//   Version 3: Lecture 20.1, slide 68 - "DFS uses stack or recursion"
// Graph: Lecture 20, slide 29 example (vertices A..G), adjacency lists
// entered in exactly the order the slide shows them.
// Time: O(V + E) for all three versions (slide 65).   No STL used.

// ---------------- Adjacency list node (Lecture 19: SingleNode) ----------------
class AdjacencyNode
{
public:
    int neighbourVertex;        // vertex at the other end of the edge
    AdjacencyNode* nextNode;    // next neighbour in the list

    AdjacencyNode(int neighbour)
    {
        neighbourVertex = neighbour;
        nextNode = NULL;
    }
};

// ---------------- Array stack (Lecture 6: Stack ADT) ----------------
class Stack
{
public:
    int* stackArray;
    int topIndex;               // index of the top element, -1 when empty
    int capacity;

    Stack(int maximumSize)
    {
        capacity = maximumSize;
        stackArray = new int[capacity];
        topIndex = -1;
    }

    ~Stack()
    {
        delete[] stackArray;
    }

    bool isEmpty() { return topIndex == -1; }
    bool isFull()  { return topIndex == capacity - 1; }

    void push(int value)
    {
        if (isFull())
        {
            cout << "Stack overflow\n";
            return;
        }
        stackArray[++topIndex] = value;
    }

    int pop()
    {
        return stackArray[topIndex--];
    }

    int top()                   // peek: look at the top without removing it
    {
        return stackArray[topIndex];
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

    // Add neighbour to the END of vertex's list, so the list keeps the order we type.
    // (One direction only: main() types every list exactly like slide 29.)
    void addNeighbour(int vertex, int neighbour)
    {
        AdjacencyNode* newNode = new AdjacencyNode(neighbour);
        if (adjacencyList[vertex] == NULL)
            adjacencyList[vertex] = newNode;
        else
        {
            AdjacencyNode* lastNode = adjacencyList[vertex];
            while (lastNode->nextNode != NULL)
                lastNode = lastNode->nextNode;
            lastNode->nextNode = newNode;
        }
        edgeCount++;
    }

    // Normal undirected edge (both lists) - use this for your own graphs
    void addEdge(int firstVertex, int secondVertex)
    {
        addNeighbour(firstVertex, secondVertex);
        addNeighbour(secondVertex, firstVertex);
    }

    char vertexName(int vertex) { return 'A' + vertex; }

    void printGraph()
    {
        for (int vertex = 0; vertex < vertexCount; vertex++)
        {
            cout << vertexName(vertex) << ": ";
            for (AdjacencyNode* current = adjacencyList[vertex]; current != NULL; current = current->nextNode)
                cout << vertexName(current->neighbourVertex) << " ";
            cout << endl;
        }
    }

    // ===================== VERSION 1 (Lecture 20, slide 28) =====================
    // Create a stack S
    // Mark v as visited and push v onto S
    // while S is non-empty
    //     u <- S.top()                     // peek
    //     if u has an (unvisited) neighbour w
    //         mark w and push it onto S
    //     else
    //         pop S
    void dfsWithStack(int startVertex)
    {
        bool* isVisited = new bool[vertexCount];
        // nextUncheckedEdge[v] remembers where we stopped in v's list, so we never
        // rescan the same neighbours again -> total work O(V + E)
        AdjacencyNode** nextUncheckedEdge = new AdjacencyNode*[vertexCount];
        for (int vertex = 0; vertex < vertexCount; vertex++)
        {
            isVisited[vertex] = false;
            nextUncheckedEdge[vertex] = adjacencyList[vertex];
        }

        Stack vertexStack(vertexCount);     // a vertex is on the stack at most once

        isVisited[startVertex] = true;
        cout << vertexName(startVertex) << " ";
        vertexStack.push(startVertex);

        while (!vertexStack.isEmpty())
        {
            int currentVertex = vertexStack.top();

            // skip neighbours of currentVertex that are already visited
            while (nextUncheckedEdge[currentVertex] != NULL &&
                   isVisited[nextUncheckedEdge[currentVertex]->neighbourVertex])
                nextUncheckedEdge[currentVertex] = nextUncheckedEdge[currentVertex]->nextNode;

            if (nextUncheckedEdge[currentVertex] != NULL)   // has an unvisited neighbour
            {
                int unvisitedNeighbour = nextUncheckedEdge[currentVertex]->neighbourVertex;
                isVisited[unvisitedNeighbour] = true;
                cout << vertexName(unvisitedNeighbour) << " ";
                vertexStack.push(unvisitedNeighbour);
            }
            else                                            // dead end -> go back
            {
                vertexStack.pop();
            }
        }
        cout << endl;

        delete[] isVisited;
        delete[] nextUncheckedEdge;
    }

    // ===================== VERSION 2 (Lecture 20.1, slide 45) =====================
    // For each vertex u in V - {s}:  color[u] <- white
    // color[s] <- gray
    // S <- {s}
    // While S != empty
    // {   u = Pop(S)
    //     for each v in Adjacent[u]
    //         if color[v] = white
    //         {   color[v] <- gray
    //             Push(S, v)
    //         }
    //     color[u] <- black
    // }
    void dfsWithColours(int startVertex)
    {
        const int WHITE = 0;    // not discovered yet
        const int GRAY = 1;     // discovered, waiting on the stack
        const int BLACK = 2;    // finished
        int* vertexColour = new int[vertexCount];
        for (int vertex = 0; vertex < vertexCount; vertex++)
            vertexColour[vertex] = WHITE;

        Stack vertexStack(vertexCount);     // each vertex pushed only once (when white)

        vertexColour[startVertex] = GRAY;
        vertexStack.push(startVertex);

        while (!vertexStack.isEmpty())
        {
            int currentVertex = vertexStack.pop();
            cout << vertexName(currentVertex) << " ";   // order in which vertices are popped

            for (AdjacencyNode* edge = adjacencyList[currentVertex]; edge != NULL; edge = edge->nextNode)
            {
                int neighbour = edge->neighbourVertex;
                if (vertexColour[neighbour] == WHITE)
                {
                    vertexColour[neighbour] = GRAY;
                    vertexStack.push(neighbour);
                }
            }
            vertexColour[currentVertex] = BLACK;
        }
        cout << endl;

        delete[] vertexColour;
    }

    // ===================== VERSION 3 (recursion = system stack) =====================
    void dfsRecursiveVisit(int currentVertex, bool isVisited[])
    {
        isVisited[currentVertex] = true;
        cout << vertexName(currentVertex) << " ";

        for (AdjacencyNode* edge = adjacencyList[currentVertex]; edge != NULL; edge = edge->nextNode)
        {
            if (!isVisited[edge->neighbourVertex])
                dfsRecursiveVisit(edge->neighbourVertex, isVisited);
        }
        // returning here = the "pop S" / backtrack step
    }

    void dfsRecursive(int startVertex)
    {
        bool* isVisited = new bool[vertexCount];
        for (int vertex = 0; vertex < vertexCount; vertex++)
            isVisited[vertex] = false;

        dfsRecursiveVisit(startVertex, isVisited);
        cout << endl;

        delete[] isVisited;
    }
};

int main()
{
    enum { A, B, C, D, E, F, G };

    // Lecture 20, slide 29:
    //   A: F C B G     B: A     C: A     D: F E
    //   E: G F D       F: A E D         G: E A
    Graph slideGraph(7);
    slideGraph.addNeighbour(A, F); slideGraph.addNeighbour(A, C); slideGraph.addNeighbour(A, B); slideGraph.addNeighbour(A, G);
    slideGraph.addNeighbour(B, A);
    slideGraph.addNeighbour(C, A);
    slideGraph.addNeighbour(D, F); slideGraph.addNeighbour(D, E);
    slideGraph.addNeighbour(E, G); slideGraph.addNeighbour(E, F); slideGraph.addNeighbour(E, D);
    slideGraph.addNeighbour(F, A); slideGraph.addNeighbour(F, E); slideGraph.addNeighbour(F, D);
    slideGraph.addNeighbour(G, E); slideGraph.addNeighbour(G, A);

    cout << "Adjacency list (Lecture 20, slide 29):\n";
    slideGraph.printGraph();

    cout << "\nDFS v1  stack + top()  (slide 28): ";
    slideGraph.dfsWithStack(A);

    cout << "DFS v2  colour + Pop  (20.1 s45): ";
    slideGraph.dfsWithColours(A);

    cout << "DFS v3  recursive              : ";
    slideGraph.dfsRecursive(A);

    return 0;
}
