#include <iostream>
#include <string>
using namespace std;

class Hashtag
{
public:
    string name;
    int frequency;
};

void swapHashtag(Hashtag &a, Hashtag &b)
{
    Hashtag temp = a;
    a = b;
    b = temp;
}


void heapify(Hashtag heap[], int size, int index)
{
    int smallest = index;

    int left = 2*index;
    int right = (2*index)+1;


    if (left < size &&
        heap[left].frequency < heap[smallest].frequency)
    {
        smallest = left;
    }

   
    if (right < size &&
        heap[right].frequency < heap[smallest].frequency)
    {
        smallest = right;
    }

    
    if (smallest != index)
    {
        swapHashtag(heap[index], heap[smallest]);
        heapify(heap, size, smallest);
    }
}


void buildHeap(Hashtag heap[], int size)
{
    for (int i = size / 2 -1; i >= 0; i--)
    {
        heapify(heap, size, i);
    }
}

void displayHeap(Hashtag heap[], int size)
{
    cout << "Top-" << size << " Hashtags in Heap:";

    for (int i = 0; i < size; i++)
    {
        cout << heap[i].name
             << " (" << heap[i].frequency << ")" << endl;
    }
}

int main()
{
    int K;
    int N;
    cout << "Enter K ( number of top hashtags to keep): ";
    cin >> K;

    cout << "Enter number of hashtags ( total incoming hashtags ): ";
    cin >> N;

    Hashtag *heap = new Hashtag[K];

    int heapSize = 0;

    for (int i = 0; i < N; i++)
    {
        Hashtag current;

        cout << "Enter hashtag and frequency: ";
        cin >> current.name >> current.frequency;

        if (heapSize < K)
        {
            heap[heapSize] = current;
            heapSize++;

            buildHeap(heap, heapSize);
        }

        else
        {
    
            if (current.frequency > heap[0].frequency)
            {
                heap[0] = current;

                heapify(heap, heapSize, 0);
            }
        }
    }

    displayHeap(heap, heapSize);

    delete[] heap;

    return 0;
}