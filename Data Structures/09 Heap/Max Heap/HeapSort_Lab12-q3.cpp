
#include <iostream>
using namespace std;


void heapify(int arr[], int size, int i)
{
    int parent = i;
   int left = 2*i ;
    int right = (2*i) + 1;

   
    if (left < size && arr[left] > arr[parent])
    {
       swap(arr[left], arr[parent]);
    }

   
    if (right < size && arr[right] > arr[parent])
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


void heapSort(int arr[], int n)
{
    
    buildHeap(arr, n);
    
    for (int i = n - 1; i > 0; i--)
    {
        
        swap(arr[0], arr[i]);

        
        heapify(arr, i, 0);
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

int main()
{
   
    return 0;
}

