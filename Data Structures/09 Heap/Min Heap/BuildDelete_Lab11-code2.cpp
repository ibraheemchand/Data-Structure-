
#include <iostream>
using namespace std;


void heapify(int arr[], int size, int i)
{
    int parent = i;
    int left = 2*i;
    int right = (2*i)+1;

   
    if (left < size && arr[left] < arr[parent])
    {
       swap(arr[left], arr[parent]);
    }

   
    if (right < size && arr[right] < arr[parent])
    {
        swap(arr[right], arr[parent]);
    }
    
}


void buildHeap(int arr[], int n)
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

void delettion(int arr[] , int &n ){

    swap(arr[0] , arr[n-1]);
    n--;
    buildHeap(arr , n);

}

int main()
{
    int arr[] = {12,17,15,25,19,41,32,33,55,31,58,42,89,39,53,88,36};

    int n = sizeof(arr) / sizeof(arr[0]);

    cout << "Original Array: "<< endl;
    display(arr, n);
    cout << endl;

    buildHeap(arr, n);

    cout << "Min Heap: "<< endl;
    display(arr, n);
    cout << endl;

    cout << "After Deletion: "<< endl; // 12 should be deleted
    delettion(arr , n);
    display(arr, n);

    return 0;
}

