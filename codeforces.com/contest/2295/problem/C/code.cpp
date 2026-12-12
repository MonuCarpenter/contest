/*
 * Author: Monu Carpenter
 * Handle: m_o_n_u
 * Time: 12 Dec 2026, 10:41 AM IST
 * Problem: https://codeforces.com/contest/2295/problem/C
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
    i64 n, k;
    std::cin >> n >> k;

    std::vector<i64> a(n);
    for (i64 i = 0; i < n; i++) {
      std::cin >> a[i];
    }

    i64 max = a[0];
    log(max);
    std::vector<char> result;

    i64 flag = 0;
    for (i64 ele : a) {
      log("checking for the element", ele);
      // 2 <= 2
      if (max <= ele) {
        result.push_back('-');
        max = ele;
        // 2 <= 1 + 1
      } else if (max <= ele + k && ((ele + k) <= (ele * k))) {
        result.push_back('+');
        max = ele + k;
      } else if (max <= ele * k) {
        result.push_back('*');
        max = ele * k;
      } else if (max <= ele + k) {
        result.push_back('+');
        max = ele + k;
      } else {
        flag = -1;
        break;
      }
      log(result);
    }

    if (flag == -1)
      std::cout << -1;
    else
      for (char ele : result) {
        std::cout << ele;
      }
    std::cout << std::endl;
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
