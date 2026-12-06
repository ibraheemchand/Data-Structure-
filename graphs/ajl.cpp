
#include <iostream>
using namespace std;

class Node
{
public:
    int vertex;
    Node* next;

    Node(int v)
    {
        vertex = v;
        next = NULL;
    }
};

class graph
{
public:
    int vertices;
    Node** adjList;

    graph(int v)
    {
        vertices = v;

        // Allocate array of pointers
        adjList = new Node*[vertices];

        // Initially, every linked list is empty
        for (int i = 0; i < vertices; i++)
        {
            adjList[i] = NULL;
        }
    }

    void addEdges(int a, int b)
    {
        // Add b to a's adjacency list
        Node* newNode = new Node(b);
        newNode->next = adjList[a];
        adjList[a] = newNode;

        // Add a to b's adjacency list (undirected graph)
        newNode = new Node(a);
        newNode->next = adjList[b];
        adjList[b] = newNode;
    }

    void display()
    {
        for (int i = 0; i < vertices; i++)
        {
            cout << i << " -> ";

            Node* temp = adjList[i];

            while (temp != NULL)
            {
                cout << temp->vertex << " -> ";
                temp = temp->next;
            }

            cout << "NULL" << endl;
        }
    }

    ~graph()
    {
        for (int i = 0; i < vertices; i++)
        {
            Node* temp = adjList[i];

            while (temp != NULL)
            {
                Node* del = temp;
                temp = temp->next;
                delete del;
            }
        }

        delete[] adjList;
    }
};

int main()
{
    graph g(5);

    g.addEdges(0, 1);
    g.addEdges(0, 2);
    g.addEdges(1, 3);
    g.addEdges(2, 4);

    g.display();

    return 0;
}
