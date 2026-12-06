#include <iostream>
using namespace std;


void heapify(int arr[], int size, int i)
{
    int parent = i;
    int left = 2*i ;
    int right = (2*i) + 1;

   
    if (left < size && arr[left] < arr[parent])
    {
       swap(arr[left], arr[parent]);
    }
    
    if (right < size && arr[right] < arr[parent])
    {
        swap(arr[right], arr[parent]);
    }
    
}


void buildHeap(int arr[], int n)  //check every non leaf node and maximize it wrt its  childs
{
     for (int i = n / 2 ; i >= 0; i--)
    {
        heapify(arr, n, i);
    }
}




void display(int arr[], int n)
{
    for (int i = 0; i < n; i++)
    {
        cout << arr[i] << " ";
    }
    cout << endl;
}

void insert(int arr[] , int &n , int insertingElement){
    n++;
    arr[n-1]=insertingElement;

    buildHeap(arr , n);

}

int main()
{
    int arr[20] = {23,19,72,65,15,53,59,79,30,10,90};

    int n = 11;

    cout << "Original Array:"<< endl;
    display(arr, n);
    cout << endl;

    buildHeap(arr, n);
    cout<<endl;

    cout << "Max Heap:"<< endl;
    display(arr, n);

    
    cout << endl;
    cout << endl;
    insert(arr , n , 14);

    insert(arr , n , 25);
    cout << "insert 14 ,25  in the heap " << endl;
    display(arr, n);
    cout << endl;

    return 0;
}

