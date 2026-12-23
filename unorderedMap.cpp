#include <iostream>
#include <unordered_map>
#include <string>
using namespace std;


int main(){
    int arr[10]={5,1,6,8,6,1,5,2,6,8};
    unordered_map<int , int > map ;
    for (int i = 0; i < 10; i++)
    {
       if (!map.count(arr[i]))
       {
         pair<int , int> p(arr[i],0 ); //first entry creation in map
         map.insert(p);
       }
       else{
        int count = map.at(arr[i]);
        count++;
        map.erase(arr[i]);
        pair<int , int> pp(arr[i], count ); 
         map.insert(pp);
       }

       
    }
    unordered_map<int , int > :: iterator it = map.begin();
    while (it != map.end())
    {
       cout << "The key " << it->first << "has came "  << it->second << endl; 
    }
    

    return 0;
}