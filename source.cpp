#include <iostream>
#include <fstream>
#include <unordered_map>
#include <set>
#include <string>
#include <sstream>

using namespace std;

void count5Mers(const string& str) {
    unordered_map<string, int> countMap;

    // Iterate through the string, extracting 5-mers
    for (size_t i = 0; i <= str.length() - 5; ++i) {3
        string fiveMer = str.substr(i, 5);
        countMap[fiveMer]++;
    }

    // Output the result
    for (const auto& entry : countMap) {
        cout << entry.first << ": " << entry.second << endl;
    }
}

int main() {
    ifstream inputFile("inputf.in");  // Open the input file
    string line;
    stringstream concatenatedStr;  // To store the concatenated string

    if (!inputFile.is_open()) {
        cerr << "Error: Could not open the file." << endl;
        return 1;
    }

    // Read the file line by line and concatenate it
    while (getline(inputFile, line)) {
        concatenatedStr << line;  // Add each line to the stringstream
    }

    // Close the file
    inputFile.close();


    // Get the complete string from the stringstream
    string fullString = concatenatedStr.str();
    

    // set<char> s;
    // for(char a:fullString) s.insert(a);
    // for(char a:s) cout<<a;
    // cout<<endl;
    // cout<<fullString.size()<<endl;
    
    // Call function to count 5-mers
    
    count5Mers(fullString);

    return 0;
}
