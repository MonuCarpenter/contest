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
    int len;
    std::cin >> len;
    std::string s;
    std::cin >> s;

    std::set<std::pair<int, int>> store = {{0, 0}};
    std::pair<int, int> prev = {0, 0}, next = {0, 0};

    int result = 0;
    int power = 0;
    for (char c : s) {
      prev = next;
      if (c == 'L') {
        next.second -= std::pow(2, power);
      } else if (c == 'R') {
        next.second += std::pow(2, power);
      } else if (c == 'U') {
        next.first += std::pow(2, power);
      } else {
        next.first -= std::pow(2, power);
      }
      power++;
      store.insert(next);

      int element_matched = 0;
      for (auto &[x, y] : store) {
        if (prev.first == next.first && next.first == x) {
          if ((prev.second < y && y < next.second) ||
              (next.second < y && y < prev.second)) {
            element_matched++;
          }
        } else if (prev.second == next.second && next.second == y) {
          if ((prev.first < x && x < next.first) ||
              (next.first < x && x < prev.first)) {
            element_matched++;
          }
        }
      }
      result += element_matched;
    }

    std::cout << result << std::endl;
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
