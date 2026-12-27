#include <iostream>
using namespace std;
struct node
{
    int data;
    int height;
    node *left;
    node *right;

    node(int v)
    {
        data = v;
        height = 0;
        left = NULL;
        right = NULL;
    }
};

class AVL
{
    node *root;

    int height(node *p)
    {
        if (p == NULL)
            return -1;

        return p->height;
    }

    int max(int a, int b)
    {
        if (a > b)
            return a;
        return b;
    }

    int balance(node *p)
    {
        if (p == NULL)
            return 0;

        return height(p->left) - height(p->right);
    }

    node* rightRotate(node *y)
    {
        node *x = y->left;
        node *t = x->right;

        x->right = y;
        y->left = t;

        y->height = 1 + max(height(y->left), height(y->right));
        x->height = 1 + max(height(x->left), height(x->right));

        return x;
    }

    node* leftRotate(node *x)
    {
        node *y = x->right;
        node *t = y->left;

        y->left = x;
        x->right = t;

        x->height = 1 + max(height(x->left), height(x->right));
        y->height = 1 + max(height(y->left), height(y->right));

        return y;
    }

    node* insert(node *p, int val)
    {
      
        if (p == NULL)
            return new node(val);

        if (val < p->data)
            p->left = insert(p->left, val);
        else if (val > p->data)
            p->right = insert(p->right, val);
        else
            return p;

        
        p->height = 1 + max(height(p->left), height(p->right));

        int b = balance(p);

        // LL Case
        if (b > 1 && val < p->left->data)
            return rightRotate(p);

        // RR Case
        if (b < -1 && val > p->right->data)
            return leftRotate(p);

        // LR Case
        if (b > 1 && val > p->left->data)
        {
            p->left = leftRotate(p->left);
            return rightRotate(p);
        }

        // RL Case
        if (b < -1 && val < p->right->data)
        {
            p->right = rightRotate(p->right);
            return leftRotate(p);
        }

        return p;
    }

    void inorder(node *p)
    {
        if (p == NULL)
            return;

        inorder(p->left);
        cout << p->data << " ";
        inorder(p->right);
    }

public:
    AVL()
    {
        root = NULL;
    }

    void insert(int val)
    {
        root = insert(root, val);
    }

    void display()
    {
        inorder(root);
        cout << endl;
    }
};

int main()
{
    AVL t;

    t.insert(30);
    t.insert(20);
    t.insert(10);
    t.insert(25);
    t.insert(28);

    cout << "Inorder Traversal: ";
    t.display();

    return 0;
}