#include<bits/stdc++.h>
using namespace std;

#define ll long long

class Solution{
public:
	string S()
	{
        ll n,x;cin>>n;
		vector<ll> diff(n,0);
        for(int i=0;i<n;i++)
            cin>>diff[i];
        for(int i=0;i<n;i++)
        {
            cin>>x;diff[i]-=x;
            // cout<<diff[i]<<" ";
        }
        ll dp=0;

        for(int i=n-1;i>=0;i--)
        {
            dp=max(dp+diff[i],-dp);
            // cout<<dp<<" ";
        }
        if(dp>0) return "Sunny";
        else if(dp<0) return "Aubrey";
        else return "Draw";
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