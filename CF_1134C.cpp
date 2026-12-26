#include<bits/stdc++.h>
using namespace std;

#define ll long long

class Solution{
public:
	void S()
	{
        int x,n,ans=0;cin>>n;
        vector<int> arr(n);
        
        for(int i=0;i<n;i++)
        {
            cin>>arr[i];
            // arr[i]=x;
            // freq[x]++;
            // if(freq[x]<3)ans++;
        }
        // cout<<"asd";
        sort(arr.begin(),arr.end());
        
        for(int i=0;i<n;i++)
            if(i<2||arr[i]!=arr[i-2])ans++;
        cout<<ans<<endl;
        for(int i=0;i<n;i++)
            if(i==0 || arr[i]!=arr[i-1]) cout<<arr[i]<<" ";

        for(int i=n-1;i>0;i--)
            if(arr[i]==arr[i-1]) cout<<arr[i]<<" ";
        cout<<endl;

	}
};

//1 2 2 3 3 3 -> 1 2 3 3 3 2    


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