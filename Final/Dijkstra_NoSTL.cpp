#include <iostream>
using namespace std;

// Same program as Dijkstra_Fixed.cpp, but with NO STL:
//   vector       -> new[] arrays
//   vector<pair> -> linked list of Edge nodes (adjacency list)
//   queue        -> own circular array Queue (for BFS)
//   priority_queue -> own array MinHeap (for Dijkstra)

const int INF = 1000000000;     // "not reached yet"

// ---------------- one edge in a vertex's adjacency list ----------------
class Edge
{
public:
    int to;             // neighbour vertex
    int weight;         // weight of the edge
    Edge* next;         // next edge in the list

    Edge(int t, int w, Edge* n)
    {
        to = t;
        weight = w;
        next = n;
    }
};

// ---------------- circular array queue (for BFS) ----------------
class Queue
{
public:
    int* arr;
    int front;
    int rear;
    int count;
    int capacity;

    Queue(int size)
    {
        capacity = size;
        arr = new int[capacity];
        front = 0;
        rear = -1;
        count = 0;
    }

    ~Queue()
    {
        delete[] arr;
    }

    bool isEmpty()
    {
        return count == 0;
    }

    void enqueue(int x)
    {
        rear = (rear + 1) % capacity;
        arr[rear] = x;
        count++;
    }

    int dequeue()
    {
        int x = arr[front];
        front = (front + 1) % capacity;
        count--;
        return x;
    }
};

// ---------------- min heap (replaces priority_queue) ----------------
class HeapNode
{
public:
    int dist;           // distance (the heap is ordered by this)
    int vertex;
};

class MinHeap
{
public:
    HeapNode* arr;
    int size;

    MinHeap(int capacity)
    {
        arr = new HeapNode[capacity];
        size = 0;
    }

    ~MinHeap()
    {
        delete[] arr;
    }

    bool isEmpty()
    {
        return size == 0;
    }

    void swapNodes(int i, int j)
    {
        HeapNode temp = arr[i];
        arr[i] = arr[j];
        arr[j] = temp;
    }

    // new node goes to the end, then moves up while smaller than its parent
    void push(int dist, int vertex)
    {
        arr[size].dist = dist;
        arr[size].vertex = vertex;
        int i = size;
        size++;

        while (i > 0 && arr[i].dist < arr[(i - 1) / 2].dist)
        {
            swapNodes(i, (i - 1) / 2);
            i = (i - 1) / 2;
        }
    }

    // take the root (smallest), move last node to root, then move it down
    HeapNode pop()
    {
        HeapNode top = arr[0];
        size--;
        arr[0] = arr[size];

        int i = 0;
        while (true)
        {
            int left = 2 * i + 1;
            int right = 2 * i + 2;
            int smallest = i;

            if (left < size && arr[left].dist < arr[smallest].dist)
                smallest = left;
            if (right < size && arr[right].dist < arr[smallest].dist)
                smallest = right;

            if (smallest == i)
                break;

            swapNodes(i, smallest);
            i = smallest;
        }
        return top;
    }
};

// ---------------- graph ----------------
class graph
{
public:
    int vertices;
    int edges;
    Edge** adjList;     // adjList[u] = head of u's list of edges

    graph(int v)
    {
        vertices = v;
        edges = 0;
        adjList = new Edge*[vertices];
        for (int i = 0; i < vertices; i++)
        {
            adjList[i] = NULL;
        }
    }

    void addEdges(int a, int b, int weight)     // undirected
    {
        adjList[a] = new Edge(b, weight, adjList[a]);   // insert at head
        adjList[b] = new Edge(a, weight, adjList[b]);
        edges++;
    }

    void PrintEdges()
    {
        for (int i = 0; i < vertices; i++)
        {
            cout << i << "->";
            for (Edge* e = adjList[i]; e != NULL; e = e->next)
            {
                cout << e->to << "(" << e->weight << ") ";
            }
            cout << endl;
        }
    }

    void bfs()
    {
        Queue Q(vertices);                      // each vertex enqueued once
        bool* visited = new bool[vertices];
        for (int i = 0; i < vertices; i++)
        {
            visited[i] = false;
        }

        Q.enqueue(0);
        visited[0] = true;

        while (!Q.isEmpty())
        {
            int u = Q.dequeue();
            cout << u << " ";

            for (Edge* e = adjList[u]; e != NULL; e = e->next)
            {
                int v = e->to;
                if (!visited[v])
                {
                    visited[v] = true;
                    Q.enqueue(v);
                }
            }
        }
        cout << endl;

        delete[] visited;
    }

    // parent[] goes backwards from D to S, so print the parent first
    void printPath(int parent[], int node)
    {
        if (parent[node] != -1)
        {
            printPath(parent, parent[node]);
            cout << " -> ";
        }
        cout << node;
    }

    void Dijkstra(int S, int D)
    {
        int* dist = new int[vertices];
        int* parent = new int[vertices];
        bool* visited = new bool[vertices];

        for (int i = 0; i < vertices; i++)
        {
            dist[i] = INF;
            parent[i] = -1;
            visited[i] = false;
        }

        // every edge pushes at most twice (both directions) + the start
        MinHeap Q(2 * edges + 1);

        dist[S] = 0;
        Q.push(0, S);

        while (!Q.isEmpty())
        {
            int u = Q.pop().vertex;

            if (visited[u])                     // old entry, already finished
            {
                continue;
            }
            visited[u] = true;

            if (u == D)                         // shortest path to D is final
            {
                break;
            }

            // relax every edge (u, v)
            for (Edge* e = adjList[u]; e != NULL; e = e->next)
            {
                int v = e->to;

                if (!visited[v] && dist[u] + e->weight < dist[v])
                {
                    dist[v] = dist[u] + e->weight;
                    parent[v] = u;
                    Q.push(dist[v], v);
                }
            }
        }

        if (dist[D] == INF)
        {
            cout << "UNREACHABLE" << endl;
        }
        else
        {
            cout << "Minimum Time: " << dist[D] << " mins" << endl;
            cout << "Route: ";
            printPath(parent, D);
            cout << endl;
        }

        delete[] dist;
        delete[] parent;
        delete[] visited;
    }

    ~graph()
    {
        for (int i = 0; i < vertices; i++)
        {
            while (adjList[i] != NULL)          // delete every edge node
            {
                Edge* temp = adjList[i];
                adjList[i] = temp->next;
                delete temp;
            }
        }
        delete[] adjList;
    }
};

int main()
{
    graph g(7);
    g.addEdges(0, 1, 4);
    g.addEdges(0, 2, 1);
    g.addEdges(1, 3, 5);
    g.addEdges(2, 3, 7);
    g.addEdges(3, 4, 3);
    g.addEdges(4, 5, 1);
    g.addEdges(2, 5, 20);

    g.PrintEdges();

    cout << "BFS: ";
    g.bfs();

    g.Dijkstra(0, 5);
    g.Dijkstra(0, 6);      // vertex 6 has no edges

    return 0;
}
