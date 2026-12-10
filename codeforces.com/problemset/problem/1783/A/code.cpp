/*
 * Author: Monu Carpenter
 * Handle: m_o_n_u
 * Date: 09-12-2026
 * Time: 11:00 AM IST
 * Problem: https://codeforces.com/problemset/problem/1783/A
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
        int n;
        std::cin >> n;

        int a[n];
        for (int i = 0; i < n; i++)
            std::cin >> a[i];

        if (a[0] == a[n - 1]) {
            std::cout << "NO" << std::endl;
            return;
        }

        std::cout << "YES" << std::endl;

        std::cout << a[n - 1] << " ";
        for (int i = 0; i < n - 1; i++) {
            std::cout << a[i] << (i == n - 2 ? "\n" : " ");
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
