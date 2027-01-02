#include <iostream>
#include <vector>
#include <queue>
#include <climits>
using namespace std;

class graph
{
public:
    int vertices;
    vector<pair<int, int>>* adjList;      // adjList[u] = list of {neighbour, weight}

    graph(int v)
    {
        vertices = v;
        adjList = new vector<pair<int, int>>[vertices];
    }

    void addEdges(int a, int b, int weight)
    {
        adjList[a].push_back({b, weight});
        adjList[b].push_back({a, weight});
    }

    void PrintEdges()
    {
        for (int i = 0; i < vertices; i++)
        {
            cout << i << "->";
            for (pair<int, int> edge : adjList[i])
            {
                cout << edge.first << "(" << edge.second << ") ";
            }
            cout << endl;
        }
    }

    void bfs()
    {
        queue<int> Q;
        vector<bool> visited(vertices, false);

        Q.push(0);
        visited[0] = true;

        while (!Q.empty())
        {
            int u = Q.front();
            Q.pop();
            cout << u << " ";

            for (pair<int, int> edge : adjList[u])
            {
                int v = edge.first;
                if (!visited[v])
                {
                    visited[v] = true;
                    Q.push(v);
                }
            }
        }
        cout << endl;
    }

    // parent[] goes backwards from D to S, so print the parent first
    void printPath(vector<int>& parent, int node)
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
        // min-heap of {distance, vertex}: smallest distance on top
        priority_queue<pair<int, int>, vector<pair<int, int>>, greater<pair<int, int>>> Q;
        vector<int> dist(vertices, INT_MAX);
        vector<int> parent(vertices, -1);
        vector<bool> visited(vertices, false);

        dist[S] = 0;
        Q.push({0, S});

        while (!Q.empty())
        {
            int u = Q.top().second;       // .first = distance, .second = vertex
            Q.pop();

            if (visited[u])               // old entry, already finished
            {
                continue;
            }
            visited[u] = true;

            if (u == D)                   // shortest path to D is final
            {
                break;
            }

            // relax every edge (u, v)
            for (pair<int, int> edge : adjList[u])
            {
                int v = edge.first;
                int weight = edge.second;

                if (!visited[v] && dist[u] + weight < dist[v])
                {
                    dist[v] = dist[u] + weight;
                    parent[v] = u;
                    Q.push({dist[v], v});
                }
            }
        }

        if (dist[D] == INT_MAX)
        {
            cout << "UNREACHABLE" << endl;
            return;
        }

        cout << "Minimum Time: " << dist[D] << " mins" << endl;
        cout << "Route: ";
        printPath(parent, D);
        cout << endl;
    }

    ~graph()
    {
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
    g.Dijkstra(0, 5);
    g.Dijkstra(0, 6);      // vertex 6 has no edges

    return 0;
}
