/*
 * Author: Monu Carpenter
 * Handle: m_o_n_u
 * Time: 12 Dec 2026, 01:13 PM IST
 * Problem: https://codeforces.com/contest/2295/problem/D
 */

#include <bits/stdc++.h>

using i64 = long long;
using u64 = unsigned long long;
using u32 = unsigned;

#ifdef MONU_LOCAL_JUDGE
#include "cpp-dump/cpp-dump.hpp"
#define log(...) cpp_dump(__VA_ARGS__)
template <> inline void cpp_dump::write_log(std::string_view output) {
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
    i64 len;
    std::cin >> len;
    std::string s;
    std::cin >> s;

    i64 result = 0;
    int run_start = 0;
    auto axis = [](char c) { return (c == 'L' || c == 'R') ? 0 : 1; };

    for (int i = 0; i < len; ++i) {
      if (i == 0 || axis(s[i]) != axis(s[i - 1])) {
        run_start = i;
      } else if (s[i] != s[i - 1]) {
        result += (i - run_start);
      }
    }
    std::cout << result << std::endl;
  }
};

int main() {
  CPP_DUMP_SET_OPTION(es_style, cpp_dump::types::es_style_t::no_es);
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);

  i64 t;
  std::cin >> t;

  Solution sol;
  while (t--) {
    sol.solve();
  }

  return 0;
}
