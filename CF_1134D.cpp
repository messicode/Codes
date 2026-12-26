#include<bits/stdc++.h>
using namespace std;

#define ll long long

class Solution{
public:
	void S()
	{
        int n;cin>>n;
        string s;cin>>s;
        vector<int> pref(27,0);
        for(int i=0;i<n/2;i++)
        {
            int l=s[i]-'a',r=s[n-i-1]-'a';
            // if(l==r)continue;
            pref[min(l,r)]+=1;
            pref[max(l,r)]-=1;
        }
        int ans=0;
        for(int i=1;i<=27;i++)
        {
            pref[i]+=pref[i-1];
            if(pref[i-1]) ans++;
        }
        cout<<ans<<endl;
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