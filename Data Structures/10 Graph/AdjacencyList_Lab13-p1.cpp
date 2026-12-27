#include <iostream>
#include <vector>
using namespace std;
class graph
{
    public:
    int vertices;
    vector<int>* agjList;

    graph(int v){
        vertices = v;
       this->agjList = new vector<int>[vertices];
    };  

    void addEdges(int a , int b){
        agjList[a].push_back(b);

        agjList[b].push_back(a);
    }

    void PrintEdges(){
        for (int i = 0; i < vertices; i++)
        {
            cout << i ;
            cout <<"->";

           for (int n : agjList[i] )
           {
            cout << n ;
            cout << " ";
           }
           cout << endl;
            
        }
        
    }
    ~graph(){

    };
    
};




int main(){
   graph g(7);
    g.addEdges(5, 6);
    g.addEdges(0, 1);
    g.addEdges(0, 4);
    g.addEdges(1, 2);
    g.addEdges(1, 3);
    g.addEdges(1, 4);
    g.addEdges(3, 4);

    g.PrintEdges();
}