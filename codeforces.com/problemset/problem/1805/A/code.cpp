/*
 * Author: Monu Carpenter
 * Handle: m_o_n_u
 * Date: 09-12-2026
 * Time: 09:04 PM IST
 * Problem: https://codeforces.com/problemset/problem/1805/A
 */

#include <bits/stdc++.h>

using i64 = long long;
using u64 = unsigned long long;
using u32 = unsigned;

#ifdef MONU_LOCAL_JUDGE
#include "cpp-dump/cpp-dump.hpp"
#define log(...) cpp_dump(__VA_ARGS__)
template <>
inline void cpp_dump::write_log(std::string_view output) {
    std::cout << output << '\n';
}
#else
#define log(...)
#define CPP_DUMP_SET_OPTION(...)
#define CPP_DUMP_DEFINE_EXPORT_OBJECT(...)
#define CPP_DUMP_DEFINE_EXPORT_OBJECT_GENERIC(...)
#define CPP_DUMP_DEFINE_EXPORT_ENUM(...)
#define CPP_DUMP_DEFINE_EXPORT_ENUM_GENERIC(...)
#endif

class Solution {
   public:
    void solve() {
        long long n;
        std::cin >> n;
        long long a[n];
        for (int i = 0; i < n; i++)
            std::cin >> a[i];
        // Inputs are read into the array
        long long total_xor = 0;     // Variable to store the XOR of all elements
        for (int i = 0; i < n; i++)  // Loop to calculate XOR of all elements
            total_xor ^= a[i];       // XOR operation
                                     // XOR of all elements in the array is calculated
        if (n % 2 == 1)              // Check if the number of elements is odd
        {
            std::cout << total_xor << std::endl;  // Output the XOR if n is odd

        } else  // If the number of elements is even
        {
            if (total_xor == 0)  // Check if the total XOR is zero
                std::cout
                    << total_xor << std::endl;  // Output zero if total XOR is zero
            else
                std::cout << -1 << std::endl;  // Output -1 if total XOR is not zero
        }
    }
};

int main() {
    CPP_DUMP_SET_OPTION(es_style, cpp_dump::types::es_style_t::no_es);
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int t;
    std::cin >> t;

    Solution sol;
    while (t--) {
        sol.solve();
    }

    return 0;
}
