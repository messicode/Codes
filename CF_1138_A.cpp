#include<bits/stdc++.h>
using namespace std;

int gcd(int a,int b)
{
    if(!b)return a;
    return gcd(b,a%b);
}


class Solution{
public:
	int S()
	{
		int l,a,b,ha=0,hb=0;
        cin>>l>>a>>b;
        vector<int> ans(l,0);
        int n=a,c=0;
        while(ans[n%l]==0)
        {
            ans[n%l]++;
            n+=a;
        }
        n=0;
        while(ans[n%l]!=2)
        {
            ans[n%l]++;
            
            if(ans[n%l]==2)c++;
            n+=b;
        }

        return c;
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