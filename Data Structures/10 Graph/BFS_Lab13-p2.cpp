#include <iostream>
#include <vector>
#include <queue>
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

    
    void bfs(){

    queue<int> Q;
        vector<bool> visted(vertices , false);

        Q.push(0);
        visted[0] = true;

        while (!Q.empty())
        {
           int u = Q.front();
           Q.pop();
           
           cout << u << " ";

           for (int v : agjList[u])
           {
                if (!visted[v])
                {
                   visted[v] =true;
                   Q.push(v);

                }
                

           }
           
           
        } 
        
        }
    ~graph(){

    };
    
};




int main(){
   graph g(7);
    g.addEdges(0, 1);
    g.addEdges(0, 2);
    g.addEdges(1, 3);
    g.addEdges(2, 3);k
    g.addEdges(3, 4);
    g.addEdges(4, 5);
    g.addEdges(2, 5);

    g.PrintEdges();

    g.bfs();
}