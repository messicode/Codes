#include <iostream>
#include <bits/stdc++.h>

using namespace std;

// Function to compute the distances 
vector<int> delta(int y, const set<int>& X) {
    vector<int> distances;
    
    for (int x : X) {
        distances.push_back(abs(y - x)); // Absolute difference
    }
    return distances; 
}

// Function to check if we can place a set of distances 
bool canPlace(const vector<int>& deltas, map<int, int>& L) {
    map<int, int> temp = L; 
    for (int d : deltas) {
        if (temp[d] == 0) {
            return false;  // If there's no available distance, return false
        }
        temp[d]--; // Decrease the count of the distance in the temporary counter
    }
    return true; 
}

// Function to update the counter
void updC(const vector<int>& deltas, map<int, int>& L, bool add) {
    
    for (int d : deltas) {
        if (add) {
            L[d]++; 
        } else {
            L[d]--; 
        }
    }
}

// Recursive function to solve the Partial Digest Problem
void place(map<int, int>& L, set<int>& X, int width, set<vector<int>>& solutions, int& solution_count) {
    
    if (accumulate(L.begin(), L.end(), 0, 
        [](int sum, const pair<int, int>& p) { return sum + p.second; }) == 0) {                                                                                        
        vector<int> solution(X.begin(), X.end());
        sort(solution.begin(), solution.end());
        
        if (solutions.size() < 3) {
            solutions.insert(solution);  // Add to solutions if unique
        }

        solution_count++;  // Increment the solution count
        return; // Return to exit the recursion
    }

    // Try placing the largest remaining distance
    int y = 0;
    for (const auto& p : L) {
        if (p.second > 0) {
            y = max(y, p.first); // Get the largest available distance
        }
    }

    if (y == 0) return;  // No valid element left, return

    // Compute the distances for placing y
    vector<int> deltas_y = delta(y, X);

    // Try placing y if possible
    if (canPlace(deltas_y, L)) {
        X.insert(y); // Add y to X
        updC(deltas_y, L, false);  
        place(L, X, width, solutions, solution_count);  
        updC(deltas_y, L, true);  
        X.erase(y);  
    }

    // Try placing width - y
    int y_prime = width - y;
    vector<int> deltas_y_prime = delta(y_prime, X);

    if (canPlace(deltas_y_prime, L)) {
        X.insert(y_prime); // Add y_prime to X
        updC(deltas_y_prime, L, false);  
        place(L, X, width, solutions, solution_count);  
        updC(deltas_y_prime, L, true);  
        X.erase(y_prime);  // Remove y_prime from X
    }
}

// Main function to run the Partial Digest Problem 
void partialDigest(vector<int>& L) {
    int width = *max_element(L.begin(), L.end());  // Get the maximum element (width)
    L.erase(remove(L.begin(), L.end(), width), L.end());  // Remove width from L
    map<int, int> L_counter;  // Create a counter for the distances
    for (int d : L) {
        L_counter[d]++;  
    }
    set<int> X = {0, width};  // Initialize X with 0 and width
    set<vector<int>> solutions;  // Set to store unique solutions
    int solution_count = 0; 
    place(L_counter, X, width, solutions, solution_count);  

    // Print the number of distinct solutions and up to 3 of those solutions
    cout << "Number of distinct solutions: " << solutions.size() << endl;

    int printed = 0;
    for (const auto& solution : solutions) {
        if (printed < 3) {
            for (int val : solution) {
                cout << val << " ";  // Print the solution
            }
            cout << endl;
            printed++;  // Stop after printing 3 solutions
        }
    }
}

// Main function to test the Partial Digest Problem on example datasets
int main() {
    // Test datasets 
    vector<int> L1 = {1,1,1,1,1,1,1,1,1,2,2,2,2,2,2,2,2,3,3,3,3,3,3,3,4,4,4,4,4,4,5,5,5,5,5,6,6,6,6,7,7,7,8,8,9};
    vector<int> L2 = {1, 2, 3, 3, 4, 5, 5, 6, 7, 9, 9, 10, 12, 14, 15};
    vector<int> L3 = {1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 5, 5, 5, 5, 6, 6, 6, 7, 7, 7, 8, 8, 8, 9, 9, 10, 10, 10, 11, 11, 12, 13, 14, 15, 16, 17, 18};

    // Run the partial digest algorithm on each test dataset and display results
    cout << "Solutions for L1:" << endl;
    partialDigest(L1);
    cout << "\nSolutions for L2:" << endl;
    partialDigest(L2);
    cout << "\nSolutions for L3:" << endl;
    partialDigest(L3);

    return 0;
}
