/*
Longest Substring Without Repeating Characters
*/

#include <iostream>
#include <unordered_map>
#include <string>

int longestUniqueSubstring(const std::string& s) {
    
    std::unordered_map<char, int> frequencyMap;

    int left = 0;
    int maxLength = 0;

    for(int right = 0; right < s.size(); right++) {
        frequencyMap[s[right]]++;

        while(frequencyMap[s[right]] > 1) {
            frequencyMap[s[left]]--;
            left++;
        }

        // Print all the output substrings
        // std::cout << "Current substring: " << s.substr(left, right - left + 1) << std::endl;

        // Update the maximum length of the substring without repeating characters
        maxLength = std::max(maxLength, right - left + 1);

    }

    return maxLength;
}

int main() {
    std::string s;
    std::getline(std::cin, s);

    int maxSubstringLength = longestUniqueSubstring(s);
    std::cout << "Length of the longest substring without repeating characters: " << maxSubstringLength << std::endl;

    return 0;
}