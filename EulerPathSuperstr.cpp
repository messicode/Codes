#include <bits/stdc++.h>
using namespace std;

// Function to calculate the overlap between two strings
int calcOverlap(string a, string b) {
    for (int i = 1; i < a.length(); i++) {
        if (b.find(a.substr(i)) == 0) {
            return b.length() - a.length() + i;
        }
    }
    return b.length();
}

// Function to calculate the shortest superstring
string shortestSuperstring(vector<string> A) {
    int n = A.size();
    vector<vector<int>> graph(n, vector<int>(n));

    // Build the graph
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            graph[i][j] = calcOverlap(A[i], A[j]);
            graph[j][i] = calcOverlap(A[j], A[i]);
        }
    }

    // Create dp and path arrays
    vector<vector<int>> dp(1 << n, vector<int>(n));
    vector<vector<int>> path(1 << n, vector<int>(n));
    int last = -1, minVal = INT_MAX;

    // Start TSP DP
    for (int i = 1; i < (1 << n); i++) {
        fill(dp[i].begin(), dp[i].end(), INT_MAX);
        for (int j = 0; j < n; j++) {
            if ((i & (1 << j)) > 0) {
                int prev = i - (1 << j);
                if (prev == 0) {
                    dp[i][j] = A[j].length();
                } else {
                    for (int k = 0; k < n; k++) {
                        if (dp[prev][k] < INT_MAX && dp[prev][k] + graph[k][j] < dp[i][j]) {
                            dp[i][j] = dp[prev][k] + graph[k][j];
                            path[i][j] = k;
                        }
                    }
                }
            }
            if (i == (1 << n) - 1 && dp[i][j] < minVal) {
                minVal = dp[i][j];
                last = j;
            }
        }
    }

    // Build the path
    string res;
    int cur = (1 << n) - 1;
    stack<int> s;
    while (cur > 0) {
        s.push(last);
        int temp = cur;
        cur -= (1 << last);
        last = path[temp][last];
    }

    // Build the result
    int i = s.top();
    s.pop();
    res += A[i];
    while (!s.empty()) {
        int j = s.top();
        s.pop();
        res += A[j].substr(A[j].length() - graph[i][j]);
        i = j;
    }
    
    return res;
}

int main() {
    vector<string> arr{"0000","0001","0010","0011","0100","0101","0110","0111","1000","1001","1010","1011","1100","1101","1110","1111"};
    
    cout << "The Shortest Superstring is " << shortestSuperstring(arr) << endl;
    
   return 0;
}
