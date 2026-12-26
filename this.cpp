#include <iostream>
using namespace std;
int main(){
    int a =15;
    int b = 20;


    a = a^b;
    b = a^b;
    a = a^b;

    a = a+b;
    b = a-b;
    a = a-b;
    cout << "a = " << a <<"\n"<<"b = " << b << endl;
}