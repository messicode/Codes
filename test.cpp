#include <bits/stdc++.h>
using namespace std;

class Solution {
public:
    bool checkValidString(string s) {
        int n = s.size();
        vector<vector<bool>> dp(n + 1, vector<bool>(n + 1, false));
        dp[n][0] = true;

        for (int index = n - 1; index >= 0; index--) {
            for (int openBracket = 0; openBracket <= n; openBracket++) {
                bool isValid = false;

                if (s[index] == '*') {
                    // Uncomment to observe UB behaviour
                    // if (openBracket == n) cout << dp[index + 1][2 * openBracket] << endl;

                    // ❌ Possible out-of-bounds when openBracket == n
                    isValid |= dp[index + 1][openBracket + 1];

                    if (openBracket > 0)
                        isValid |= dp[index + 1][openBracket - 1];

                    isValid |= dp[index + 1][openBracket];
                } else {
                    if (s[index] == '(') {
                        // ❌ Possible out-of-bounds when openBracket == n
                        isValid |= dp[index + 1][openBracket + 1];
                    } else if (openBracket > 0) {
                        isValid |= dp[index + 1][openBracket - 1];
                    }
                }
                dp[index][openBracket] = isValid;
            }
        }

        return dp[0][0];
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    string s(100000,'*');
    Solution sol;
    cout << boolalpha << sol.checkValidString(s) << "\n";

    // Try with AddressSanitizer or debug mode:
    // g++ -std=c++17 -fsanitize=address -g main.cpp && ./a.out
    // Or:
    // g++ -std=c++17 -D_GLIBCXX_DEBUG main.cpp && ./a.out
}
