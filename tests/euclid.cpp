#include <iostream>
using namespace std;
int main()
{
    int r;
    int a, b;
    cin >> a;
    cin >> b;
    while ( b != 0 )
    {
        r = a % b;
        a = b;
        b = r;
    }
    cout << a;
    return 0;
}
