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





        void Dijkstra(int S, int D){

        int int__MAX = INTMAX_MAX;
        priority_queue<pair<int, int>> Q;
        vector<int> dist(vertices,int__MAX );
        vector<int> parent(vertices, -1);
        vector<bool> visted(vertices, false);

        dist[S] = 0;
        Q.push({0, S});

        while (!Q.empty())
        {
            int u = Q.top();
            Q.pop();

            if (visted[u])
            {
                continue;
            }
            visted[u] = true;

            if (u == D)
            {
                break;
            }

        
        }

        if (dist[D] == int__MAX)
        {
            cout << "UNREACHABLE" << endl;
            return;
        }

        cout << "Minimum Time: " << dist[D] << " mins" << endl;
        cout << "Route: ";
        printPath(parent, D);
        cout << endl;
    }

    ~graph(){
        delete[] agjList;
    };

};

    ~graph(){

    };
    
};




int main(){
   graph g(7);
    g.addEdges(0, 1);
    g.addEdges(0, 2);
    g.addEdges(1, 3);
    g.addEdges(2, 3);
    g.addEdges(3, 4);
    g.addEdges(4, 5);
    g.addEdges(2, 5);

    g.PrintEdges();
    g.Dijkstra(0,5);

    
}