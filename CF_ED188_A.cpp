#include<bits/stdc++.h>
using namespace std;

class Solution{
public:
	int S()
	{
		int n;
		cin>>n;
        string s;
        cin>>s;int i=0;
        while(i<n&&s[i]=='R')
        i++;
		return min(i+1,n);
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