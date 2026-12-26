#include<bits/stdc++.h>
using namespace std;

#define ll long long

class Solution{
public:
	ll S()
	{
		ll n,p,k;
        cin>>n>>k>>p;
        priority_queue<int,vector<int>,greater<int>> pq;
        int x;
        for(int i=0;i<n;i++)
        {
            cin>>x;
            pq.push(x);
        }
        ll ans=0,ca=0,c=0;
        while(!pq.empty())
        {
            c++;
            ca+=pq.top();pq.pop();
            if(c==k) {ans+=max(ca,p);c=0;ca=0;}
        }
        return (ans+ca);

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
        cout<<sol.S()<<endl;
    }
}