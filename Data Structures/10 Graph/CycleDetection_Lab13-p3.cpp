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

    bool hasCycle(){

        queue<int> Q;
        vector<int> inDegree(vertices, 0);

        for (int u = 0; u < vertices; u++)
        {
            for (int v : agjList[u])
            {
                inDegree[v]++;
            }
        }

        for (int i = 0; i < vertices; i++)
        {
            if (inDegree[i] == 0)
            {
                Q.push(i);
            }
        }

        int count = 0;

        while (!Q.empty())
        {
            int u = Q.front();
            Q.pop();
            count++;

            for (int v : agjList[u])
            {
                inDegree[v]--;
                if (inDegree[v] == 0)
                {
                    Q.push(v);
                }
            }
        }

        if (count != vertices)
        {
            return true;
        }
        else {
            return false;
        }
        
    }

    ~graph(){
        delete[] agjList;
    };

};


int main(){
    int n, m;
    cout << "Enter n And m " << endl;
    cin >> n >> m;

    graph g(n);

    for (int i = 0; i < m; i++)
    {
        int a, b;
        cin >> a >> b;
        g.addEdges(a, b);
    }

    if (g.hasCycle())
    {
        cout << "! BUILD FAILD Cycle detected." << endl;
    }
    else
    {
        cout << "BUILD SUCCESS: graph is valid." << endl;
    }

    return 0;
}