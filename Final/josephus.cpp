#include <iostream>
using namespace std;

class node {
public:
    int data;
    node* next;
    node(int d) {
        data = d;
        next = NULL;
    }
};

// Circular linked list: the last node points back to the first.
class josephus {
    node* tail;     // last person; tail->next is the first person

public:
    josephus(int n) {
        tail = NULL;
        for (int i = 1; i <= n; i++) {
            insertAtEnd(i);
        }
    }

    ~josephus() {
        while (tail != NULL) {
            removeAfter(tail);
        }
    }

    void insertAtEnd(int d) {
        node* n = new node(d);
        if (tail == NULL) {
            n->next = n;            // one person points to itself
        }
        else {
            n->next = tail->next;   // new node points to the first
            tail->next = n;
        }
        tail = n;
    }

    // Removes the node after prev and returns its data.
    int removeAfter(node* prev) {
        node* del = prev->next;
        int d = del->data;
        if (del == prev) {          // only one node left
            tail = NULL;
        }
        else {
            prev->next = del->next;
            if (del == tail) {
                tail = prev;
            }
        }
        delete del;
        return d;
    }

    // Removes every k-th person and returns the survivor.
    int solve(int k) {
        node* prev = tail;          // the node just before person 1
        cout << "Removed: ";
        while (tail->next != tail) {            // more than one person left
            for (int i = 1; i < k; i++) {       // move k-1 steps
                prev = prev->next;
            }
            cout << removeAfter(prev) << " ";   // the k-th person is prev->next
        }
        cout << endl;
        return tail->data;
    }
};

int main() {
    int n, k;
    cout << "Enter number of people (n): ";
    cin >> n;
    cout << "Enter step (k): ";
    cin >> k;

    if (!cin || n < 1 || k < 1) {
        cout << "n and k must be at least 1" << endl;
        return 1;
    }

    josephus j(n);
    int winner = j.solve(k);
    cout << "Survivor: " << winner << endl;
    return 0;
}
