#include<bits/stdc++.h>
using namespace std;

#define ll long long

class Solution{
public:
    void S()
    {
        int a,b,c;cin>>a>>b>>c;
        if(a>b)swap(a,b);
        if(a>c) swap(a,c);
        if(b>c)swap(b,c);
        if((b-a)==1 && (c-b)==1)cout<<"Yes\n";
        else cout<<"No\n";
    }
};



int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int t;
    cin>>t;
    while(t--)
    {

        Solution sol;
        // cout<<sol.S()<<endl;
        sol.S();
    }
    // Solution sol;
    // sol.S();
    return 0;
}