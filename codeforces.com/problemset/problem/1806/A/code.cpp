/*
 * Author: Monu Carpenter
 * Handle: m_o_n_u
 * Date: 09-12-2026
 * Time: 06:32 PM IST
 * Problem: https://codeforces.com/problemset/problem/1806/A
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

//-1 0 -1 2

class Solution {
   public:
    void solve() {
        i64 x1, y1, x2, y2;
        std::cin >> x1 >> y1 >> x2 >> y2;

        i64 dy = y2 - y1;
        if (dy < 0 || x2 - x1 > dy) {
            std::cout << -1 << '\n';
            return;
        }

        i64 moves = dy + ((x1 + dy) - x2);
        std::cout << moves << '\n';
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
