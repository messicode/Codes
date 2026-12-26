#include<bits/stdc++.h>
using namespace std;

#define ll long long

class Solution{


    ll chk(ll k,vector<ll> &a)
    {
        ll mn=LLONG_MAX, mx=LLONG_MIN,c=0,s=0;
        for(int i=0;i<a.size();i++)
        {
            s+=a[i];
            c++;
            if(c==k)
            {
                // cout<<s<<" ";
                mn=min(mn,s);
                mx=max(mx,s);
                s=0;
                c=0;
            }
        }
        // cout<<endl;
        return (mx-mn);
    }

public:
	void S()
	{
        int n;cin>>n;

        vector<ll> a(n);
        for(int i=0;i<n;i++)
            cin>>a[i];
        ll ans=0;
        for(int f=1;f<=(n>>1);f++)
        {
            if((n%f)==0)ans=max(chk(f,a),ans);
        }
        cout<<ans<<"\n";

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