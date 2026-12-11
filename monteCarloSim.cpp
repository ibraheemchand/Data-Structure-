#include <iostream>
#include <cstdlib>
#include <cmath>
using namespace std;
int main() {
int insideCircle = 0, outside = 0;

    long long iterations = 999900; // Number of iterations for the Monte Carlo simulation
    for (long long i = 0; i < iterations; i++) {
      double x = (double)rand() / RAND_MAX;
        double y = (double)rand() / RAND_MAX;
        
        double distance = sqrt((x * x ) + (y * y));
        if(distance <= 1) {
            insideCircle++;
        } else {
            outside++;
            
        }
        

    }
    cout << "the value of pi is: " << (4.0 * insideCircle) / (insideCircle + outside) << endl;
    return 0;
}