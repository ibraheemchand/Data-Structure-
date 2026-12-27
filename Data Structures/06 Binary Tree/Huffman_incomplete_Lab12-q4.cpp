
#include <iostream>
#include <string>
using namespace std;

struct Node
{
    char ch;
    int freq;
    Node* left;
    Node* right;

    Node(char c, int f)
    {
        ch = c;
        freq = f;
        left = right = NULL;
    }
};

struct Compare
{
    bool operator()(Node* a, Node* b)
    {
        return a->freq > b->freq;
    }
};

void generateCodes(Node* root, string code, string codes[])
{
    if (root == NULL)
        return;

    if (root->left == NULL && root->right == NULL)
    { return;
    }

    generateCodes(root->left, code + "0", codes);  //STRING CONCARTINATION
    generateCodes(root->right, code + "1", codes);
}



 
void displayFrequencies(int freq[])
{
    cout << "Frequencies:" << endl;

    for (int i = 0; i < 256; i++)
    {
        if (freq[i] > 0)
        {
            cout << (char)i << ":" << freq[i] << endl;
        }
    }
}



int main()
{
   
    cout << "Enter text: ";
    

    return 0;
}
