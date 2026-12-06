#include <iostream>
using namespace std;

const int M = 7;

const int EMPTY = 0;
const int FILLED = 1;
const int REMOVED = 2;

struct Shelf {
    int key;
    char title[50];
    int state;
};

Shelf table[M];
int R;

bool isPrime(int n) {
    if (n < 2)
        return false;
    for (int i = 2; i * i <= n; i++) {
        if (n % i == 0)
            return false;
    }
    return true;
}

int h1(int key) {
    return key % M;
}

int h2(int key) {
    return R - (key % R);
}

void copyTitle(char dest[], char src[]) {
    int j = 0;
    while (src[j] != '\0') {
        dest[j] = src[j];
        j++;
    }
    dest[j] = '\0';
}

int findBook(int key) {

    for (int i = 0; i < M; i++) {

        int index = (h1(key) + i * h2(key)) % M;

        if (table[index].state == EMPTY)
            return -1;

        if (table[index].state == FILLED && table[index].key == key)
            return index;
    }

    return -1;
}

void addBook(int key, char title[]) {

    for (int i = 0; i < M; i++) {

        int index = (h1(key) + i * h2(key)) % M;

        if (table[index].state != FILLED) {
            table[index].key = key;
            copyTitle(table[index].title, title);
            table[index].state = FILLED;
            return;
        }
    }

    cout << "CATALOG FULL\n";
}

void locate(int key) {

    int index = findBook(key);

    if (index == -1)
        cout << "NOT FOUND\n";
    else
        cout << index << endl;
}

void checkout(int key) {

    int index = findBook(key);

    if (index == -1) {
        cout << "NOT FOUND\n";
        return;
    }

    cout << "CHECKED OUT "
         << table[index].title
         << " FROM SHELF "
         << index << endl;

    table[index].state = REMOVED;
}

void shelf(int s) {

    if (s < 0 || s >= M || table[s].state != FILLED) {
        cout << "EMPTY\n";
        return;
    }

    cout << table[s].title << endl;
}

int main() {

    R = M - 1;
    while (R > 1 && !isPrime(R))
        R--;

    for (int i = 0; i < M; i++)
        table[i].state = EMPTY;

    char command[20];
    char title[50];

    int key, s;

    while (cin >> command) {

        if (command[0] == 'A') {
            cin >> key >> title;
            addBook(key, title);
        }
        else if (command[0] == 'L') {
            cin >> key;
            locate(key);
        }
        else if (command[0] == 'C') {
            cin >> key;
            checkout(key);
        }
        else if (command[0] == 'S') {
            cin >> s;
            shelf(s);
        }
    }

    return 0;
}
