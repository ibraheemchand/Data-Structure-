#include <iostream>
using namespace std;

// Dijkstra: shortest path from one node to another.
// Uses only arrays, a linked list and our own min heap (no STL containers).
// Weights must not be negative.
// Time: O((V + E) log V)

const int INF = 1000000000;     // "not reached yet"

// One edge in a node's adjacency list
class Edge
{
public:
    int to;
    int weight;
    Edge* next;

    Edge(int t, int w, Edge* n)
    {
        to = t;
        weight = w;
        next = n;
    }
};

class HeapNode
{
public:
    int dist;
    int node;
};

// Smallest distance is always at arr[0]
class MinHeap
{
public:
    HeapNode* arr;
    int n;

    MinHeap(int capacity)
    {
        arr = new HeapNode[capacity];
        n = 0;
    }

    ~MinHeap()
    {
        delete[] arr;
    }

    bool isEmpty()
    {
        return n == 0;
    }

    void swapNodes(int i, int j)
    {
        HeapNode temp = arr[i];
        arr[i] = arr[j];
        arr[j] = temp;
    }

    void heapifyUp(int i)
    {
        int parent = (i - 1) / 2;

        if (i > 0 && arr[i].dist < arr[parent].dist)
        {
            swapNodes(i, parent);
            heapifyUp(parent);
        }
    }

    void heapify(int i)
    {
        int smallest = i;
        int left = 2 * i + 1;
        int right = 2 * i + 2;

        if (left < n && arr[left].dist < arr[smallest].dist)
        {
            smallest = left;
        }
        if (right < n && arr[right].dist < arr[smallest].dist)
        {
            smallest = right;
        }
        if (smallest != i)
        {
            swapNodes(i, smallest);
            heapify(smallest);
        }
    }

    void push(int dist, int node)
    {
        arr[n].dist = dist;
        arr[n].node = node;
        n++;
        heapifyUp(n - 1);
    }

    HeapNode pop()
    {
        HeapNode top = arr[0];
        arr[0] = arr[n - 1];
        n--;
        heapify(0);
        return top;
    }
};

class graph
{
public:
    int vertices;
    int edges;
    Edge** adjList;             // adjList[u] = head of u's list of edges

    graph(int v)
    {
        vertices = v;
        edges = 0;
        adjList = new Edge*[v];
        for (int i = 0; i < v; i++)
        {
            adjList[i] = NULL;
        }
    }

    ~graph()
    {
        for (int i = 0; i < vertices; i++)
        {
            while (adjList[i] != NULL)
            {
                Edge* temp = adjList[i];
                adjList[i] = temp->next;
                delete temp;
            }
        }
        delete[] adjList;
    }

    void addEdge(int a, int b, int weight)    // undirected
    {
        adjList[a] = new Edge(b, weight, adjList[a]);   // insert at head
        adjList[b] = new Edge(a, weight, adjList[b]);
        edges++;
    }

    void PrintEdges()
    {
        for (int i = 0; i < vertices; i++)
        {
            cout << i << " -> ";
            for (Edge* e = adjList[i]; e != NULL; e = e->next)
            {
                cout << e->to << "(" << e->weight << ") ";
            }
            cout << endl;
        }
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

        // Each edge is pushed at most once per direction, plus the start node
        MinHeap Q(2 * edges + 1);

        dist[S] = 0;
        Q.push(0, S);

        while (!Q.isEmpty())
        {
            int u = Q.pop().node;             // closest node not finished yet

            if (visited[u])                   // old entry, already finished
            {
                continue;
            }
            visited[u] = true;

            if (u == D)                       // shortest path to D is final
            {
                break;
            }

            // Relax: is going through u shorter for each neighbour?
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

        cout << "From " << S << " to " << D << ": ";
        if (dist[D] == INF)
        {
            cout << "UNREACHABLE" << endl;
        }
        else
        {
            cout << "distance " << dist[D] << ", route ";
            printPath(parent, D);
            cout << endl;
        }

        delete[] dist;
        delete[] parent;
        delete[] visited;
    }
};

int main()
{
    graph g(7);
    g.addEdge(0, 1, 4);
    g.addEdge(0, 2, 1);
    g.addEdge(2, 1, 2);
    g.addEdge(1, 3, 5);
    g.addEdge(2, 3, 8);
    g.addEdge(3, 4, 3);
    g.addEdge(4, 5, 1);
    g.addEdge(2, 5, 20);
    // node 6 has no edges

    g.PrintEdges();
    cout << endl;

    g.Dijkstra(0, 1);   // 3:  0 -> 2 -> 1 (cheaper than the direct edge, 4)
    g.Dijkstra(0, 5);   // 12: 0 -> 2 -> 1 -> 3 -> 4 -> 5
    g.Dijkstra(0, 0);   // 0
    g.Dijkstra(0, 6);   // UNREACHABLE

    return 0;
}
