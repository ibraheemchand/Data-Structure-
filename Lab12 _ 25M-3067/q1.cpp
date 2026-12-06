#include <iostream>
#include <string>
using namespace std;

class Node
{
public:
    int priority;
    string name;
    int arrivalOrder;

    Node()
    {
        priority = 0;
        name = "";
        arrivalOrder = 0;
    }
    ~Node(){

    }
};


bool higherPriority(Node a, Node b)
{
   
    if (a.priority < b.priority){
        return true;
    }

    if (a.priority == b.priority){
    return a.arrivalOrder < b.arrivalOrder;

    }
        

}

void swapNodes(Node &a, Node &b)
{
    Node temp = a;
    a = b;
    b = temp;
}


void heapify(Node arr[], int size, int i)
{
    int smallest = i;

    int left = (2*i);
    int right = (2*i)+1;

    if (left < size && higherPriority(arr[left], arr[smallest]))
    {
        smallest = left;
    }

    if (right < size && higherPriority(arr[right], arr[smallest]))
    {
        smallest = right;
    }

    if (smallest != i)
    {
        swapNodes(arr[i], arr[smallest]);

      
        heapify(arr, size, smallest);
    }
}

void buildHeap(Node arr[], int n)
{
     for (int i = n / 2 ; i >= 0; i--)
    {
        heapify(arr, n, i);
    }
}

void insertPatient(Node arr[], int &n, string name, int priority, int arrivalOrder)
{
    arr[n].name = name;
    arr[n].priority = priority;
    arr[n].arrivalOrder = arrivalOrder;

    int current = n;
    n++;

    while (current > 0)
    {
        int parent = (current - 1) / 2;

        if (higherPriority(arr[current], arr[parent]))
        {
            swapNodes(arr[current], arr[parent]);
            current = parent;
        }
        else
        {
            break;
        }
    }
}


void treatPatient(Node arr[], int &n)
{
    if (n == 0)
    {
        cout << "No patients waiting!" << endl;
        return;
    }

    cout << "Treated: " << arr[0].name << " (Perioriy Number:  " << arr[0].priority << ")" << endl;

    arr[0] = arr[n - 1];
    n--;

    
    if (n > 0)
    {
        heapify(arr, n, 0);
    }
}

int main()
{ Node heap[100];
    int n = 0;

    int operations;
    cin >> operations;

    string command;
    int arrivalOrder = 0;

    for (int i = 0; i < operations; i++)
    {
        cin >> command;

        if (command == "ARRIVE")
        {
            string name;
            int priority;
            int arrivalTime;

            cin >> name >> priority >> arrivalTime;

            insertPatient(heap, n, name, priority, arrivalOrder);

            arrivalOrder++;
        }
        else if (command == "TREAT")
        {
            treatPatient(heap, n);
        }
    }

    return 0;
}