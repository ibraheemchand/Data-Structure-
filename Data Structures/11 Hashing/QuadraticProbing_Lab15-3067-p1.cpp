#include <iostream>
#include <string>
using namespace std;

class ParkingSystem {
    int M;
    int key[7];
    string model[7];
    int status[7]; 

public:
    ParkingSystem(int m) {
        this->M = m;

        for (int i = 0; i < M; i++)
            status[i] = 0;
    }

    void Park(int k, string name) {
        int h = k % M;

        for (int i = 0; i < M; i++) {
            int index = (h + i * i) % M;

            if (status[index] != 1) {
                key[index] = k;
                model[index] = name;
                status[index] = 1;

                return;
            }
        }

        cout << "PARKING FULL" << endl;
    }

    void Find(int k) {
        int h = k % M;

        for (int i = 0; i < M; i++) {
            int index = (h + i * i) % M;

            if (status[index] == 0)
                break;

            if (status[index] == 1 && key[index] == k) {
                cout << index << endl;
                return;
            }
        }

        cout <<"Not Found !!"<< endl;
    }

    void Exit(int k) {
        int h = k % M;

        for (int i = 0; i < M; i++) {
            int index = (h + i * i) % M;

            if (status[index] == 0)
                break;

            if (status[index] == 1 && key[index] == k) {
                cout << "EXITED " << model[index]
                     << " FROM SLOT " << index << endl;

                status[index] = 2;
                return;
            }
        }

        cout << "Not Found !!" << endl;
    }

    void Slot(int s) {
        if (status[s] == 1)
            cout << model[s] << endl;
        else
            cout << "EMPTY !!" << endl;
    }
};

int main() {
    ParkingSystem p(7);

    p.Park(10, "Civic");
    p.Park(17, "Accord");
    p.Park(24, "Corolla");

    p.Slot(4);
    p.Find(24);
    p.Exit(17);
    p.Exit(99);
    p.Find(24);
    p.Find(17);
    p.Slot(4);

    return 0;
}