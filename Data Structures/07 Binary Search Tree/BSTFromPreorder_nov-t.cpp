#include <iostream>
#include <climits>
using namespace std;

class Node {
public:
    int data;
    Node* left;
    Node* right;

    Node(int val) {
        data = val;
        left = NULL;
        right = NULL;
    }
};

Node* ConstructBST(int preorder[], int n,int& index, int minVal, int maxVal) {

    // Base case: All elements processed
    if (index >= n)
        return NULL;

    int value = preorder[index];

  
    // Create current node
    Node* root = new Node(value);

    // Move to next preorder element
    index++;

    // Construct left subtree
    root->left = ConstructBST(
        preorder, n, index, minVal, value
    );

    // Construct right subtree
    root->right = ConstructBST(
        preorder, n, index, value, maxVal
    );

    return root;
}

// Print inorder traversal
void Inorder(Node* root) {
    if (root == NULL)
        return;

    Inorder(root->left);
    cout << root->data << " ";
    Inorder(root->right);
}

int main() {

    int preorder[] = {7, 6, 3, 1, 4, 9};
    int n = 6;

    int index = 0;

    Node* root = ConstructBST(preorder, n, index, INT_MIN, INT_MAX);

    cout << "Inorder Traversal: ";
    Inorder(root);

    return 0;
}