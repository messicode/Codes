#include<bits/stdc++.h>
using namespace std;

#define ll long long

class Solution{
public:
	void S()
	{
        int n,ans=0;cin>>n;
        string s;cin>>s;
        for(int i=0;i<n-1;i++)
            if(s[i]==s[i+1])ans++;
        ans+=(s[0]=='B');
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