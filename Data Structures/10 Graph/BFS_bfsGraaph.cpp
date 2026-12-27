#include <iostream>
#include <vector>
#include <queue>
#include <stack>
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
    void BFS(){
        int v = vertices;
        bool visted[v] = {false};
        queue<int> Q ;
        Q.push(0);
        visted[0] = true;
        while (!Q.empty())
        {  int i = Q.front();
            
            for (int n : agjList[i])
            {
                if (!visted[n])
                {
                    Q.push(n);
                    visted[n] = true;
                }
                
               
                i++;
            }
            cout << Q.front() << " ";
            Q.pop();
        }
        

    }
  

    


    ~graph(){

    };
    
};




int main(){
   graph g(5);

    g.addEdges(0, 1);
    g.addEdges(0, 2);
    g.addEdges(1, 3);
    g.addEdges(3, 4);
    g.addEdges(4, 2);
     
    g.PrintEdges();

    cout << endl;
    cout << endl;
    cout << endl;

    g.BFS();
    
    

}