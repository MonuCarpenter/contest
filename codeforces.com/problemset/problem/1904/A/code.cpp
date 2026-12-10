/*
 * Author: Monu Carpenter
 * Handle: m_o_n_u
 * Time: 03:39 PM IST
 * Problem: A
 */

#include <bits/stdc++.h>

using i64 = long long;
using u64 = unsigned long long;
using u32 = unsigned;

#ifdef MONU_LOCAL_JUDGE
#include "../cpp-dump/cpp-dump.hpp"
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
    long long a, b, kx, ky, qx, qy;
    std::cin >> a >> b >> kx >> ky >> qx >> qy;

    std::vector<std::pair<long long, long long>> dirs = {
        {a, b}, {a, -b}, {-a, b}, {-a, -b}, {b, a}, {b, -a}, {-b, a}, {-b, -a}};

    std::set<std::pair<long long, long long>> king, queen;

    for (auto [dx, dy] : dirs) {
      king.insert({kx + dx, ky + dy});
      queen.insert({qx + dx, qy + dy});
    }

    long long answer = 0;
    for (auto [x, y] : king) {
      if (queen.find({x, y}) != queen.end()) {
        answer++;
      }
    }
    std::cout << answer << '\n';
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
