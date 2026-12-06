#include <iostream>
#include <string>
using namespace std;

class Node {
public:
    int key;
    string zone;
    Node* next;

    Node(int k, string z) {
        key = k;
        zone = z;
        next = NULL;
    }
};

class SensorRegistry {
    public:
    int M;
    Node** table;

    int hashFn(int k) {
        return k % M;
    }


    SensorRegistry(int m) {
        this->M = m;
        table = new Node*[M];

        for (int i = 0; i < M; i++)
            table[i] = NULL;
    }

    void Register(int k, string zone) {
        int h = hashFn(k);

        Node* n = new Node(k, zone);
        n->next = table[h];
        table[h] = n;
    }

    void Trace(int k) {
        int h = hashFn(k);
        Node* cur = table[h];
        int pos = 1;

        while (cur != NULL) {
            if (cur->key == k) {
                cout << "HUB " << h << " POS " << pos << endl;
                return;
            }

            cur = cur->next;
            pos++;
        }

        cout << "NOT FOUND" << endl;
    }

    void Decommission(int k) {
        int h = hashFn(k);

        Node* cur = table[h];
        Node* prev = NULL;

        while (cur != NULL && cur->key != k) {
            prev = cur;
            cur = cur->next;
        }

        if (cur == NULL) {
            cout << "NOT FOUND" << endl;
            return;
        }

        if (prev == NULL)
            table[h] = cur->next;
        else
            prev->next = cur->next;

        cout << "REMOVED " << cur->zone << " FROM HUB " << h << endl;

        delete cur;
    }

    void Inspect(int h) {
        if (table[h] == NULL) {
            cout << "EMPTY" << endl;
            return;
        }

        Node* cur = table[h];

        while (cur != NULL) {
            cout << cur->zone;

            if (cur->next != NULL)
                cout << " -> ";

            cur = cur->next;
        }

        cout << endl;
    }
};

int main() {
    SensorRegistry reg(5);

    reg.Register(12, "North");
    reg.Register(22, "East");
    reg.Register(7, "West");

    reg.Inspect(2);
    reg.Trace(12);
    reg.Decommission(22);
    reg.Decommission(50);
    reg.Trace(12);
    reg.Inspect(2);

    return 0;
}