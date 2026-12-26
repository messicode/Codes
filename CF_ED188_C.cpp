#include<bits/stdc++.h>
using namespace std;

class Solution{
public:
	int S()
	{
		int n,x;
		cin>>n;
        stack<int> st;
        for(int i=0;i<n;i++)
        {
            cin>>x;
            if(st.empty() || st.top()<=x)st.push(x);
        }

		return st.size();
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