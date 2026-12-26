#include<bits/stdc++.h>
using namespace std;


using ll=long long;

int main()
{
	//input
	int n;
	cin>>n;
	cin.ignore();
	unordered_map<ll,ll> created;//u->tree
	unordered_map<ll,set<pair<ll,int>> > g;//u -> [(v,weight)1,(v,weight)2]
	int tn=0;
	for(int z=0;z<n;z++)
	{
		
		string line;
		getline(cin,line);
		// cout<<line.size()<<endl;
		if(line=="break") tn++;
		else
		{
			vector<int> nd;
			size_t pos=0;
			while((pos=line.find(' '))!=string::npos )
			{
				
				nd.push_back(stoi(line.substr(0,pos)));
				// cout<<line.substr(0,pos)<<endl;
				
				line.erase(0,pos+1);
			}
			nd.push_back(stoi(line));

			ll u=nd[0];
			// if(created.find(u)==created.end())created[u]=tn;
			for(size_t i=1;i<nd.size();i++)
			{
				ll v=nd[i];
				int val=0;
				if(created.find(u)==created.end())
					created[u]=tn;
				if(created.find(v)==created.end())
					created[v]=tn;

				if(created[u]!=created[v]) val=1;

				g[u].insert({v,val+1});
				g[v].insert({u,val});
			}
		}
	}

	ll src,dest;
	cin>>src>>dest;


	// for(auto const& m:created) cout<<m.first<<"-"<<m.second<<endl;
	//bfs

	queue<ll> q;
	unordered_map<ll,ll> dist;//u->dist
	dist[src]=0;
	q.push(src);

	while(!q.empty())
	{
		int u=q.front();q.pop();
		if(dist.find(u)==dist.end())dist[u]=INT_MAX;
		for(auto &s:g[u])
		{
			int v=s.first;
			if(dist.find(v)==dist.end())dist[v]=INT_MAX;
			if(dist[v]>dist[u]+s.second)
			{
				dist[v]=dist[u]+s.second;
				q.push(v);
			}
		}
	}

	cout<<dist[dest];

	return 0;


}

/*
8
1 3
3 2 4
4 5 6
break
7 9
9 4 8
4 5
break
2 8
*/


