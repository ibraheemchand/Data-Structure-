#include <iostream>
#include <string>
using namespace std;

class Song
{
public:
    int id;
    string title;
    string artist;
    int playCount;
    int heapIndex;

    Song(int songId, string songTitle, string songArtist)
    {
        id = songId;
        title = songTitle;
        artist = songArtist;
        playCount = 0;
        heapIndex = -1;
    }
};

void printsong(Song* song)
{
    cout << " ID: " << song->id << " | Title: " << song->title << " | Artist: " << song->artist << " | Plays: " << song->playCount << endl;
}

int biggerof(int a, int b)
{
    if (a > b)
        return a;
    return b;
}

class node
{
public:
    Song* song;
    node* leftChild;
    node* rightChild;
    int height;

    node(Song* s)
    {
        song = s;
        leftChild = NULL;
        rightChild = NULL;
        height = 1;
    }
};



class AVL
{
public:
    node* root;
    int totalSongs;

    int getheight(node* n)
    {
        if (n == NULL)
            return 0;
        return n->height;
    }

    int getBalance(node* n)
    {
        if (n == NULL)
            return 0;
        return getheight(n->leftChild) - getheight(n->rightChild);
    }



    void updateheight(node* n)
    {
        n->height = 1 + biggerof(getheight(n->leftChild), getheight(n->rightChild));
    }


    node* rotateRight(node* y)
    {
        node* x = y->leftChild;
        node* middle = x->rightChild;

        x->rightChild = y;
        y->leftChild = middle;

        updateheight(y);
        updateheight(x);
        return x;
    }

    node* rotateLeft(node* x)
    {
        node* y = x->rightChild;
        node* middle = y->leftChild;

        y->leftChild = x;
        x->rightChild = middle;

        updateheight(x);
        updateheight(y);
        return y;
    }

    node* fixbalance(node* n)
    {
        updateheight(n);
        int balance = getBalance(n);

        if (balance > 1)
        {
            if (getBalance(n->leftChild) < 0)
                n->leftChild = rotateLeft(n->leftChild);
            return rotateRight(n);
        }

        if (balance < -1)
        {
            if (getBalance(n->rightChild) > 0)
                n->rightChild = rotateRight(n->rightChild);
            return rotateLeft(n);
        }

        return n;
    }

    node* insertNode(node* n, Song* song)
    {
        if (n == NULL)
            return new node(song);

        if (song->id < n->song->id)
            n->leftChild = insertNode(n->leftChild, song);
        else
            n->rightChild = insertNode(n->rightChild, song);

        return fixbalance(n);
    }

    node* removeNode(node* n, int id)
    {
        if (n == NULL)
            return NULL;

        if (id < n->song->id)
            n->leftChild = removeNode(n->leftChild, id);
        else if (id > n->song->id)
            n->rightChild = removeNode(n->rightChild, id);
        else
        {
            if (n->leftChild == NULL || n->rightChild == NULL)
            {
                node* child = n->leftChild;
                if (child == NULL)
                    child = n->rightChild;

                delete n;
                return child;
            }

            node* successor = n->rightChild;
            while (successor->leftChild != NULL)
                successor = successor->leftChild;

            n->song = successor->song;
            n->rightChild = removeNode(n->rightChild, successor->song->id);
        }

        return fixbalance(n);
    }

    void checkNodes(node* n, int& badnodes)
    {
        if (n == NULL)
            return;

        checkNodes(n->leftChild, badnodes);

        int balance = getBalance(n);
        cout << "  ID " << n->song->id
             << "  height = " << n->height
             << "  balance = " << balance << endl;

        if (balance > 1 || balance < -1)
            badnodes++;

        checkNodes(n->rightChild, badnodes);
    }

    void destroyTree(node* n)
    {
        if (n == NULL)
            return;
        destroyTree(n->leftChild);
        destroyTree(n->rightChild);
        delete n->song;
        delete n;
    }

    AVL()
    {
        root = NULL;
        totalSongs = 0;
    }

    ~AVL()
    {
        destroyTree(root);
    }

    void insert(Song* song)
    {
        root = insertNode(root, song);
        totalSongs++;
    }

    Song* search(int id)
    {
        node* current = root;
        while (current != NULL)
        {
            if (id == current->song->id)
                return current->song;
            else if (id < current->song->id)
                current = current->leftChild;
            else
                current = current->rightChild;
        }
        return NULL;
    }

    void remove(int id)
    {
        root = removeNode(root, id);
        totalSongs--;
    }

    int getSize()
    {
        return totalSongs;
    }

    void showDiagnostics()
    {
        cout << endl << endl << "System Diagnostics (AVL Tree)" << endl << endl;
        cout << "  Total songs      : " << totalSongs << endl;

        if (root == NULL)
        {
            cout << "  Catalog is empty." << endl;
            return;
        }

        int bestheight = 0;
        int nodesthatfit = 0;
        while (nodesthatfit < totalSongs)
        {
            bestheight++;
            nodesthatfit = nodesthatfit * 2 + 1;
        }

        cout << "  Tree height      : " << root->height << endl;
        cout << "  Best possible    : " << bestheight << endl;
        cout << "  AVL upper limit  : " << (int)(1.44 * bestheight) + 1 << " (about 1.44 log2 N)" << endl;
        cout << "  Root             : ID " << root->song->id
             << " (balance = " << getBalance(root) << ")" << endl;

        cout << endl << "  Node details (in order of ID):" << endl << endl;
        int badnodes = 0;
        checkNodes(root, badnodes);

        if (badnodes == 0)
            cout << endl << endl << "  All balance factors are -1, 0 or 1 -> tree is balanced, operations stay O(log N)" << endl;
        else
            cout << endl << endl << "  WARNING: " << badnodes << " node(s) out of balance!" << endl;
    }
};









class BSTNode
{
public:
    Song* song;
    BSTNode* left;
    BSTNode* right;

    BSTNode(Song* s)
    {
        song = s;
        left = NULL;
        right = NULL;
    }
};

class BST
{
public:
    BSTNode* root;

    BST()
    {
        root = NULL;
    }

    int compareTitles(string a, string b)
    {
        int i = 0;
        while (i < (int)a.length() && i < (int)b.length())
        {
            char first = a[i];
            char second = b[i];

            if (first >= 'A' && first <= 'Z')
                first = first + 32;
            if (second >= 'A' && second <= 'Z')
                second = second + 32;

            if (first != second)
                return first - second;
            i++;
        }
        return (int)a.length() - (int)b.length();
    }

    BSTNode* insertNode(BSTNode* node, Song* song)
    {
        if (node == NULL)
            return new BSTNode(song);

        if (compareTitles(song->title, node->song->title) < 0)
            node->left = insertNode(node->left, song);
        else
            node->right = insertNode(node->right, song);

        return node;
    }

    BSTNode* removenode(BSTNode* node, string title, int id)
    {
        if (node == NULL)
            return NULL;

        int result = compareTitles(title, node->song->title);

        if (result < 0)
            node->left = removenode(node->left, title, id);
        else if (result > 0 || node->song->id != id)
            node->right = removenode(node->right, title, id);
        else
        {
            if (node->left == NULL)
            {
                BSTNode* rightchild = node->right;
                delete node;
                return rightchild;
            }
            if (node->right == NULL)
            {
                BSTNode* leftChild = node->left;
                delete node;
                return leftChild;
            }

            BSTNode* successor = node->right;
            while (successor->left != NULL)
                successor = successor->left;

            node->song = successor->song;
            node->right = removenode(node->right, successor->song->title, successor->song->id);
        }
        return node;
    }

    void inorder(BSTNode* node, int& count)
    {
        if (node == NULL)
            return;

        inorder(node->left, count);
        count++;
        cout << " Name " << node->song->title << " Artist -  " << node->song->artist << "  ID: " << node->song->id  << endl;
        inorder(node->right, count);
    }

    void searchall(BSTNode* node, string title, int& found)
    {
        if (node == NULL){
            return;
        }

        int result = compareTitles(title, node->song->title);

        if (result < 0)
            searchall(node->left, title, found);
        
        else
        {
            if (result == 0)
            {
                printsong(node->song);
                found++;
            }
            searchall(node->right, title, found);
        }
    }

    void destroyTree(BSTNode* node)
    {
        if (node == NULL)
            return;
        destroyTree(node->left);
        destroyTree(node->right);
        delete node;
    }

    

    ~BST()
    {
        destroyTree(root);
    }

    void insert(Song* song)
    {
        root = insertNode(root, song);
    }

    void remove(Song* song)
    {
        root = removenode(root, song->title, song->id);
    }

    void searchByTitle(string title)
    {
        int found = 0;
        searchall(root, title, found);
        if (found == 0)
        cout << "  No song found with title ( " << title << ") " << endl;
    }

    void displayAll()
    {
        if (root == NULL)
        {
            cout << "  Library is empty." << endl;
            return;
        }
        int count = 0;
        inorder(root, count);
    }
};

class MaxHeap
{
public:
    Song** arr;
    int n;
    int capacity;

    MaxHeap()
    {
        capacity = 10;
        n = 0;
        arr = new Song*[capacity];
    }

    ~MaxHeap()
    {
        delete[] arr;
    }

    void swap(int i, int j)
    {
        Song* temp = arr[i];
        
        arr[i] = arr[j];
        arr[j] = temp;

        arr[i]->heapIndex = i;
        arr[j]->heapIndex = j;
    }

    void heapify(int i)
    {
        int largest = i;
        int left = (2 * i) + 1;
        int right = (2 * i) + 2;

        if (left < n && arr[left]->playCount > arr[largest]->playCount)
        {
            largest = left;
        }

        if (right < n && arr[right]->playCount > arr[largest]->playCount)
        {
            largest = right;
        }

        if (largest != i)
        {
            swap(i, largest);
            heapify(largest);
        }
    }

    void heapifyUp(int i)
    {
        int parent = (i - 1) / 2;

        if (i > 0 && arr[i]->playCount > arr[parent]->playCount)
        {
            swap(i, parent);
            heapifyUp(parent);
        }
    }

    void growarray()
    {
        capacity = capacity * 2;
        Song** bigger = new Song*[capacity];
        for (int i = 0; i < n; i++)
        {
            bigger[i] = arr[i];
        }

        delete[] arr;
        arr = bigger;
    }

    void insert(Song* song)
    {
        if (n == capacity)
        {
            growarray();
        }

        n++;
        arr[n - 1] = song;
        song->heapIndex = n - 1;

        heapifyUp(n - 1);
    }

    void increasePlayCount(Song* song)
    {
        song->playCount++;
        heapifyUp(song->heapIndex);
    }

    void remove(Song* song)
    {
        int i = song->heapIndex;
        swap(i, n - 1);
        n--;
        song->heapIndex = -1;

        if (i < n)
        {
            if (i > 0 && arr[i]->playCount > arr[(i - 1) / 2]->playCount)
            {
                heapifyUp(i);
            }

            else
            {
                heapify(i);
            }
        }
    }

    Song* getTop()
    {
        if (n == 0)
        {
            return NULL;
        }
        return arr[0];
    }

    void display()
    {
        cout << "  Heap (play counts): ";
        for (int i = 0; i < n; i++)
        {
            cout << arr[i]->playCount << " ";
        }
        cout << endl;
    }
};

class MelodyTree
{
public:

    AVL avltree; //
    BST bsttree; // For 
    MaxHeap maxheap;

    void addSong(int id, string title, string artist)
    {
        if (avltree.search(id) != NULL)
        {
            cout << "  A song with ID " << id << " already exists." << endl;
            return;
        }

        Song* newsong = new Song(id, title, artist);
        avltree.insert(newsong);
        bsttree.insert(newsong);
        maxheap.insert(newsong);

        cout   << " added successfully." << title<< endl;
    }

    void searchById(int id)
    {
        Song* song = avltree.search(id);
        if (song == NULL)
            cout << "  No song found with ID " << id << endl;
        else
            printsong(song);
    }

    void searchByTitle(string title)
    {
        bsttree.searchByTitle(title);
    }

    void displayLibrary()
    {
        cout << endl << endl << "Alphabetical Library" << endl << endl;
        bsttree.displayAll();
    }

    void playSong(int id)
    {
        Song* song = avltree.search(id);
        if (song == NULL)
        {
            cout << "  No song found with ID " << id << endl;
            return;
        }

        maxheap.increasePlayCount(song);
        cout << "  Now playing: " << song->title << " by " << song->artist
             << " (plays: " << song->playCount << ")" << endl;
    }

    void showTopHit()
    {
        Song* top = maxheap.getTop();
        if (top == NULL)
        {
            cout << "  No songs in the system yet." << endl;
            return;
        }
        cout << endl << endl << "#1 Top Hit" << endl << endl;
        printsong(top);
    }

    void removeSong(int id)
    {
        Song* song = avltree.search(id);
        if (song == NULL)
        {
            cout << "  No song found with ID " << id << endl;
            return;
        }

        string title = song->title;
        maxheap.remove(song);
        bsttree.remove(song);
        avltree.remove(id);
        delete song;

        cout << "  \"" << title << "\" removed." << endl;
    }

    void diagnostics()
    {
        avltree.showDiagnostics();
        cout << endl;
        maxheap.display();
    }
};

int readNumber(string message)
{
    int number;
    cout << message;
    cin >> number;

    while (cin.fail())
    {
        cin.clear();
        cin.ignore(1000, '\n');
        cout << "  Please enter a valid number: ";
        cin >> number;
    }
    cin.ignore(1000, '\n');
    return number;
}

string readtext(string message)
{
    string text;
    cout << message;
    getline(cin, text);

    while (text.length() == 0)
    {
        cout << "  This cannot be empty, try again: ";
        getline(cin, text);
    }
    return text;
}

void showmenu()
{
    cout << endl << endl << "MelodyTree Menu" << endl << endl;
    cout << " 1) Add Song" << endl;
    cout << " 2) Search by ID" << endl;
    cout << " 3) Display Alphabetical Library" << endl;
    cout << " 4) Play Song" << endl;
    cout << " 5) View #1 Top Hit" << endl;
    cout << " 6) System Diagnostics" << endl;
    cout << " 7) Search by Title" << endl;
    cout << " 8) Remove Song" << endl;
    cout << " 0) Exit" << endl;
    cout << endl;
}

int main()
{
    MelodyTree player;
    int choice = -1;

    while (choice != 0)
    {
        showmenu();
        choice = readNumber("Enter your choice: ");

        if (choice == 1)
        {
            int id = readNumber("  Song ID: ");
            string title = readtext("  Title: ");
            string artist = readtext("  Artist: ");
            player.addSong(id, title, artist);
        }
        else if (choice == 2)
        {
            int id = readNumber("  Enter Song ID: ");
            player.searchById(id);
        }
        else if (choice == 3)
        {
            player.displayLibrary();
        }
        else if (choice == 4)
        {
            int id = readNumber("  Enter Song ID to play: ");
            player.playSong(id);
        }
        else if (choice == 5)
        {
            player.showTopHit();
        }
        else if (choice == 6)
        {
            player.diagnostics();
        }
        else if (choice == 7)
        {
            string title = readtext("  Enter title: ");
            player.searchByTitle(title);
        }
        else if (choice == 8)
        {
            int id = readNumber("  Enter Song ID to remove: ");
            player.removeSong(id);
        }
        else if (choice == 0)
        {
            cout << "Goodbye!" << endl;

        }
        else
        {
            cout << "  Invalid choice, try again." << endl;
        }
    }

    return 0;
}