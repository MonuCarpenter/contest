// oj.cpp  —  Offline Online Judge (Codeforces / LeetCode style)
// ============================================================================
// A local test-runner that mimics major competitive-programming platforms:
//
//   * Compiles the solution once; reports Compile Error (CE) if it fails.
//   * Runs every test case SEPARATELY under time + memory limits.
//   * Verdict precedence: resource limits (TLE / MLE) -> exit code (RE) ->
//     output checker (WA / AC).  A killed process is never misreported as RE.
//   * Default checker is TOKEN-based (ignores whitespace / trailing newline),
//     same spirit as Codeforces' `wcmp` checker and LeetCode's trim checker.
//   * Optional "exact" (byte-for-byte) and "float" (epsilon-tolerance) checkers.
//   * Per-test animated spinner, progress bar, colored verdict badges.
//   * The first failing test's actual output is saved as actual.txt (no inline diff).
//   * FIRST, a separate local-preview flow (runs before judging, does not
//     affect it): the solution is compiled again with -DMONU_LOCAL_JUDGE and
//     run once as `code < input.txt`; an STDEXP section shows the expected
//     output (output.txt), followed by the STDOUT of the run (including any
//     log(...) / cpp-dump debug lines produced by the define).
//
// Directory layout (any folder works):
//
//   <problem>/
//     solution.cpp          (or code.cpp — whichever exists)
//     problem.conf          (optional metadata, see below)
//     tests/                (optional; numbered test pairs)
//       01.in   01.out
//       02.in   02.out
//       ...
//     input.txt / output.txt (single-test fallback when tests/ is missing)
//
// problem.conf (optional, simple key = value):
//
//   name            = Two Sum
//   time_limit      = 2000      // milliseconds per test
//   memory_limit    = 256       // megabytes per test
//   difficulty      = Easy
//   tags            = array, hash-table
//   checker         = tokens    // tokens | exact | float
//   float_tolerance = 1e-6
//
// Usage:
//   g++ -std=c++17 -O2 -Wall -Wextra -o oj oj.cpp
//   ./oj <problem_folder> [solution_file]
//   ./oj archives/two_sum
//   ./oj archives/two_sum solution.cpp
//
// Compile:  g++ -std=c++17 -O2 -Wall -Wextra -o oj oj.cpp
// ============================================================================

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>
#include <array>
#include <sys/ioctl.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <signal.h>
#include <thread>
#include <unistd.h>
#include <vector>

namespace fs = std::filesystem;

// ============================================================================
//  Path / file helpers (same behavior as run.cpp)
// ============================================================================

static bool path_exists(const std::string &p) {
  struct stat st;
  return ::stat(p.c_str(), &st) == 0;
}

static std::string join_path(const std::string &a, const std::string &b) {
  if (a.empty())
    return b;
  if (a.back() == '/')
    return a + b;
  return a + "/" + b;
}

// Strip leading http:// or https:// so a URL becomes a usable filesystem path.
// e.g. "https://codeforces.com/problemset/problem/1791/C"
//      -> "codeforces.com/problemset/problem/1791/C"
static std::string clean_url(const std::string &p) {
  std::string s = p;
  if (s.size() >= 8 && s.compare(0, 8, "https://") == 0)
    s = s.substr(8);
  else if (s.size() >= 7 && s.compare(0, 7, "http://") == 0)
    s = s.substr(7);
  return s;
}

static void create_directories(const std::string &p) {
  std::string cmd = std::string("mkdir -p \"") + p + "\"";
  std::system(cmd.c_str());
}

static std::string get_ist_datetime() {
  // IST is UTC+5:30. Adding the offset to the timestamp (instead of only
  // to the hour/minute fields) lets gmtime roll over to the correct
  // day/month/year when IST is already on the next date.
  std::time_t now = std::time(nullptr);
  std::time_t ist = now + 5 * 3600 + 30 * 60;
  auto utc = *std::gmtime(&ist);

  std::string ampm = (utc.tm_hour >= 12) ? "PM" : "AM";
  int display_hour = utc.tm_hour;
  if (display_hour == 0)
    display_hour = 12;
  else if (display_hour > 12)
    display_hour -= 12;

  static const char *months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                 "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

  // e.g. "05 Dec 2026, 02:34 PM IST"
  std::ostringstream oss;
  oss << std::setfill('0') << std::setw(2) << utc.tm_mday << ' '
      << months[utc.tm_mon] << ' ' << (utc.tm_year + 1900) << ", "
      << std::setw(2) << display_hour << ":" << std::setw(2) << utc.tm_min
      << " " << ampm << " IST";
  return oss.str();
}

static void create_default_files(const std::string &folder,
                                 const std::string &display) {
  create_directories(folder);

  std::string code_file = join_path(folder, "code.cpp");
  std::string input_file = join_path(folder, "input.txt");
  std::string output_file = join_path(folder, "output.txt");

  if (!path_exists(code_file)) {
    std::ifstream template_in("template.cpp");
    std::string code_content;

    std::string header = std::string("/*\n"
                                     " * Author: Monu Carpenter\n"
                                     " * Handle: m_o_n_u\n"
                                     " * Time: ") +
                         get_ist_datetime() +
                         "\n"
                          " * Problem: " +
                          display +
                         "\n"
                         " */\n\n";

    if (template_in) {
      std::stringstream buf;
      buf << template_in.rdbuf();
      code_content = header + buf.str();
    } else {
      code_content = header + "int solve() {\n"
                              "    return 0;\n"
                              "}\n\n"
                              "int main() {\n"
                              "    int t;\n"
                              "    std::cin >> t;\n"
                              "    while (t--) {\n"
                              "        solve();\n"
                              "    }\n"
                              "    return 0;\n"
                              "}\n";
    }

    std::ofstream out(code_file);
    out << code_content;
    out.close();
  }

  // Create input.txt if it doesn't exist
  if (!path_exists(input_file)) {
    std::ofstream out(input_file);
    out << "1\n"; // Default: 1 test case
    out.close();
  }

  // Create output.txt if it doesn't exist
  if (!path_exists(output_file)) {
    std::ofstream out(output_file);
    out << "\n"; // Empty expected output initially
    out.close();
  }
}

// ============================================================================
//  Terminal / color helpers
// ============================================================================



#define C_RESET   "\033[0m"
#define C_BOLD    "\033[1m"
#define C_DIM     "\033[2m"
#define C_RED     "\033[31m"
#define C_GREEN   "\033[32m"
#define C_YELLOW  "\033[33m"
#define C_BLUE    "\033[34m"
#define C_MAGENTA "\033[35m"
#define C_CYAN    "\033[36m"
#define C_WHITE   "\033[37m"
#define C_BG_RED    "\033[41m\033[30m"
#define C_BG_GREEN  "\033[42m\033[30m"
#define C_BG_YELLOW "\033[43m\033[30m"
#define C_BG_BLUE   "\033[44m\033[37m"
#define C_BG_MAGENTA "\033[45m\033[37m"
#define C_BG_CYAN   "\033[46m\033[30m"

// ============================================================================
//  Spinner animation (runs on its own thread while a test executes)
// ============================================================================

class Spinner {
  std::atomic<bool> running_{false};
  std::thread thread_;
  std::mutex mtx_;
  const std::vector<std::string> frames_ = {
    "-", "\\", "|", "/"};
  size_t frame_ = 0;

  void loop() {
    while (running_) {
      {
        std::lock_guard<std::mutex> lk(mtx_);
        std::cout << "\r" << C_DIM << frames_[frame_] << C_RESET << "  ";
        std::cout.flush();
      }
      frame_ = (frame_ + 1) % frames_.size();
      std::this_thread::sleep_for(std::chrono::milliseconds(80));
    }
  }

public:
  void start(const std::string& label) {
    running_ = true;
    std::cout << C_BOLD << label << C_RESET << " ";
    thread_ = std::thread(&Spinner::loop, this);
  }
  void stop() {
    if (!running_) return;
    running_ = false;
    if (thread_.joinable()) thread_.join();
    // clear the spinner line
    std::cout << "\r";
    for (int i = 0; i < 40; ++i) std::cout << ' ';
    std::cout << "\r";
    std::cout.flush();
  }
  ~Spinner() { stop(); }
};

// ============================================================================
//  Problem configuration
// ============================================================================

struct ProblemConfig {
  std::string name;
  double time_limit_sec = 2.0;     // per test
  long   memory_limit_mb = 256;    // per test
  std::string difficulty;
  std::vector<std::string> tags;
  std::string checker = "tokens";  // tokens | exact | float
  double float_tolerance = 1e-6;
};

static std::vector<std::string> split_tokens(const std::string& s) {
  std::vector<std::string> out;
  std::string cur;
  for (char c : s) {
    if (std::isspace((unsigned char)c)) {
      if (!cur.empty()) { out.push_back(cur); cur.clear(); }
    } else {
      cur += c;
    }
  }
  if (!cur.empty()) out.push_back(cur);
  return out;
}

static std::string trim(const std::string& s) {
  size_t a = 0, b = s.size();
  while (a < b && std::isspace((unsigned char)s[a])) ++a;
  while (b > a && std::isspace((unsigned char)s[b - 1])) --b;
  return s.substr(a, b - a);
}

static std::string read_text_file(const fs::path& p) {
  std::ifstream in(p);
  return std::string(std::istreambuf_iterator<char>(in),
                     std::istreambuf_iterator<char>());
}

static ProblemConfig load_config(const fs::path& folder) {
  ProblemConfig cfg;
  cfg.name = folder.filename().empty() ? folder.string() : folder.filename().string();
  // replace underscores / hyphens with spaces, title-case lightly
  for (char& c : cfg.name) if (c == '_' || c == '-') c = ' ';

  fs::path conf = folder / "problem.conf";
  if (!fs::exists(conf)) return cfg;

  std::ifstream in(conf);
  std::string line;
  while (std::getline(in, line)) {
    line = trim(line);
    if (line.empty() || line[0] == '#' || line[0] == '/') continue;
    auto eq = line.find('=');
    if (eq == std::string::npos) continue;
    std::string key = trim(line.substr(0, eq));
    std::string val = trim(line.substr(eq + 1));
    // strip surrounding quotes
    if (val.size() >= 2 && val.front() == '"' && val.back() == '"')
      val = val.substr(1, val.size() - 2);

    if (key == "name") cfg.name = val;
    else if (key == "time_limit") cfg.time_limit_sec = std::atof(val.c_str()) / 1000.0;
    else if (key == "memory_limit") cfg.memory_limit_mb = std::atol(val.c_str());
    else if (key == "difficulty") cfg.difficulty = val;
    else if (key == "tags") {
      std::stringstream ss(val);
      std::string tag;
      while (std::getline(ss, tag, ',')) {
        tag = trim(tag);
        if (!tag.empty()) cfg.tags.push_back(tag);
      }
    } else if (key == "checker") cfg.checker = val;
    else if (key == "float_tolerance") cfg.float_tolerance = std::atof(val.c_str());
  }
  return cfg;
}

// ============================================================================
//  Test-case discovery
// ============================================================================

struct TestCase {
  int index;
  fs::path input_path;
  fs::path output_path;
  std::string input;
  std::string expected;
};

static std::vector<TestCase> discover_tests(const fs::path& folder) {
  std::vector<TestCase> tests;

  fs::path tests_dir = folder / "tests";
  if (fs::is_directory(tests_dir)) {
    // collect .in files, sort numerically by stem
    std::vector<fs::path> ins;
    for (auto& entry : fs::directory_iterator(tests_dir)) {
      if (entry.is_regular_file() && entry.path().extension() == ".in")
        ins.push_back(entry.path());
    }
    std::sort(ins.begin(), ins.end(),
              [](const fs::path& a, const fs::path& b) {
                return a.stem().string() < b.stem().string();
              });
    int idx = 1;
    for (const auto& in_path : ins) {
      fs::path out_path = in_path;
      out_path.replace_extension(".out");
      TestCase tc;
      tc.index = idx++;
      tc.input_path = in_path;
      tc.output_path = out_path;
      tc.input = read_text_file(in_path);
      if (fs::exists(out_path))
        tc.expected = read_text_file(out_path);
      tests.push_back(tc);
    }
    return tests;
  }

  // single-test fallback: folder/input.txt + folder/output.txt
  fs::path in_p = folder / "input.txt";
  fs::path out_p = folder / "output.txt";
  if (fs::exists(in_p)) {
    TestCase tc;
    tc.index = 1;
    tc.input_path = in_p;
    tc.output_path = out_p;
    tc.input = read_text_file(in_p);
    if (fs::exists(out_p))
      tc.expected = read_text_file(out_p);
    tests.push_back(tc);
  }
  return tests;
}

// ============================================================================
//  Running a single test case with time + memory limits (fork/exec/rlimit)
// ============================================================================

enum class ProcStatus { Exited, Signaled, KilledByUs, TimedOut };

struct RunResult {
  ProcStatus status = ProcStatus::Exited;
  int exit_code = -1;
  int signal = 0;
  bool wall_timed_out = false;
  double cpu_time_sec = 0.0;
  double wall_time_sec = 0.0;
  long max_rss_kb = 0;          // approx; KB on Linux, bytes on macOS (reported as-is)
  std::string stdout_;
  std::string stderr_;
};

static std::string read_all(int fd) {
  std::string out;
  char buf[4096];
  ssize_t n;
  while ((n = ::read(fd, buf, sizeof(buf))) > 0)
    out.append(buf, (size_t)n);
  return out;
}

static RunResult run_binary(const fs::path& binary, const std::string& input,
                            double time_limit_sec, long memory_limit_mb) {
  RunResult r;

  // temp files for this run
  std::string tmp_prefix = "/tmp/oj_" + std::to_string(getpid());
  fs::path in_file = tmp_prefix + ".in";
  fs::path out_file = tmp_prefix + ".out";
  fs::path err_file = tmp_prefix + ".err";

  {
    std::ofstream o(in_file);
    o << input;
  }
  // create empty out/err so redirection works even if program writes nothing
  std::ofstream(out_file).close();
  std::ofstream(err_file).close();

  int fin = open(in_file.c_str(), O_RDONLY);
  int fout = open(out_file.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
  int ferr = open(err_file.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);

  pid_t pid = fork();
  if (pid == -1) {
    r.status = ProcStatus::Exited;
    r.exit_code = -1;
    r.stderr_ = "fork failed";
    return r;
  }

  if (pid == 0) {
    // ---- child ----
    dup2(fin, STDIN_FILENO);
    dup2(fout, STDOUT_FILENO);
    dup2(ferr, STDERR_FILENO);
    close(fin); close(fout); close(ferr);

    // close extra fds
    for (int fd = 3; fd < 256; ++fd) close(fd);

    // resource limits
    struct rlimit rl;
    // CPU time limit (seconds, hard ceiling = limit + 1)
    rl.rlim_cur = (rlim_t)std::ceil(time_limit_sec);
    rl.rlim_max = rl.rlim_cur + 1;
    setrlimit(RLIMIT_CPU, &rl);
    // address-space (virtual memory) limit
    rlim_t mem_bytes = (rlim_t)memory_limit_mb * 1024 * 1024;
    rl.rlim_cur = mem_bytes;
    rl.rlim_max = mem_bytes;
    setrlimit(RLIMIT_AS, &rl);
    // output size ceiling so a runaway program can't fill the disk
    rl.rlim_cur = 64L * 1024 * 1024;
    rl.rlim_max = rl.rlim_cur;
    setrlimit(RLIMIT_FSIZE, &rl);
    // no core dumps
    rl.rlim_cur = 0; rl.rlim_max = 0;
    setrlimit(RLIMIT_CORE, &rl);

    execl(binary.c_str(), binary.c_str(), (char*)nullptr);
    _exit(127);  // exec failed
  }

  // ---- parent ----
  close(fin);
  close(fout);
  close(ferr);

  auto wall_start = std::chrono::steady_clock::now();
  double wall_timeout = time_limit_sec + 5.0;  // generous watchdog backstop
  int status = 0;
  struct rusage ru;
  pid_t waited = 0;

  while (true) {
    auto now = std::chrono::steady_clock::now();
    double elapsed =
        std::chrono::duration<double>(now - wall_start).count();
    if (elapsed > wall_timeout) {
      ::kill(pid, SIGKILL);
      r.wall_timed_out = true;
    }
    waited = wait4(pid, &status, WNOHANG, &ru);
    if (waited == pid) break;          // reaped; ru is valid
    if (waited == -1) {                // error (ECHILD etc.)
      break;
    }
    // still running
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
  }

  auto wall_end = std::chrono::steady_clock::now();
  r.wall_time_sec =
      std::chrono::duration<double>(wall_end - wall_start).count();

  if (WIFEXITED(status)) {
    r.status = ProcStatus::Exited;
    r.exit_code = WEXITSTATUS(status);
  } else if (WIFSIGNALED(status)) {
    r.status = ProcStatus::Signaled;
    r.signal = WTERMSIG(status);
    if (r.wall_timed_out || r.signal == SIGKILL)
      r.status = ProcStatus::KilledByUs;
  } else {
    r.status = ProcStatus::Exited;
    r.exit_code = -1;
  }

  // CPU time from rusage (user + system), in seconds
  r.cpu_time_sec = ru.ru_utime.tv_sec + ru.ru_stime.tv_sec +
                   (ru.ru_utime.tv_usec + ru.ru_stime.tv_usec) / 1e6;
  // ru_maxrss is in KB on Linux, bytes on macOS — normalize to KB.
#ifdef __APPLE__
  r.max_rss_kb = ru.ru_maxrss / 1024L;
#else
  r.max_rss_kb = ru.ru_maxrss;
#endif

  r.stdout_ = read_all(open(out_file.c_str(), O_RDONLY));
  r.stderr_ = read_all(open(err_file.c_str(), O_RDONLY));

  // cleanup temp files
  std::remove(in_file.c_str());
  std::remove(out_file.c_str());
  std::remove(err_file.c_str());

  return r;
}

// ============================================================================
//  Output comparison (checkers)
// ============================================================================

struct CompareResult {
  bool ok;
  std::string comment;
};

static CompareResult compare_tokens(const std::string& expected,
                                    const std::string& actual) {
  CompareResult res;
  auto e = split_tokens(expected);
  auto a = split_tokens(actual);
  if (e == a) {
    res.ok = true;
    res.comment = "Output matches";
    return res;
  }

  res.ok = false;
  res.comment = "Wrong answer";
  return res;
}

static bool try_parse_double(const std::string& s, double& out) {
  try {
    size_t pos = 0;
    out = std::stod(s, &pos);
    // allow trailing non-numeric? No—require full consumption after trimming
    std::string rest = trim(s.substr(pos));
    return rest.empty();
  } catch (...) {
    return false;
  }
}

static CompareResult compare_float(const std::string& expected,
                                   const std::string& actual,
                                   double tol) {
  CompareResult res;
  auto e = split_tokens(expected);
  auto a = split_tokens(actual);
  if (e.size() != a.size()) {
    res.ok = false;
    res.comment = "Wrong answer (token count differs)";
    return res;
  }
  for (size_t i = 0; i < e.size(); ++i) {
    double ev, av;
    if (!try_parse_double(e[i], ev) || !try_parse_double(a[i], av)) {
      // non-numeric token: compare as string
      if (e[i] != a[i]) {
        res.ok = false;
        res.comment = "Wrong answer (token " + std::to_string(i + 1) + " differs)";
        return res;
      }
      continue;
    }
    double diff = std::abs(ev - av);
    double scale = std::max(1.0, std::abs(ev));
    if (diff > tol * scale) {
      res.ok = false;
      res.comment = "Wrong answer (numeric tolerance exceeded at token " +
                    std::to_string(i + 1) + ")";
      return res;
    }
  }
  res.ok = true;
  res.comment = "Output matches (within tolerance)";
  return res;
}

static CompareResult compare_exact(const std::string& expected,
                                   const std::string& actual) {
  CompareResult res;
  if (expected == actual) {
    res.ok = true;
    res.comment = "Output matches exactly";
    return res;
  }
  res.ok = false;
  res.comment = "Wrong answer (exact)";
  return res;
}

static CompareResult run_checker(const std::string& expected,
                                 const std::string& actual,
                                 const ProblemConfig& cfg) {
  if (cfg.checker == "exact")
    return compare_exact(expected, actual);
  if (cfg.checker == "float")
    return compare_float(expected, actual, cfg.float_tolerance);
  // default: tokens
  return compare_tokens(expected, actual);
}

// ============================================================================
//  Verdict helpers
// ============================================================================

enum class Verdict { AC, WA, TLE, MLE, RE, CE, OLE, SKIP };

static const char* verdict_label(Verdict v) {
  switch (v) {
    case Verdict::AC:  return "Accepted";
    case Verdict::WA:  return "Wrong Answer";
    case Verdict::TLE: return "Time Limit Exceeded";
    case Verdict::MLE: return "Memory Limit Exceeded";
    case Verdict::RE:  return "Runtime Error";
    case Verdict::CE:  return "Compilation Error";
    case Verdict::OLE: return "Output Limit Exceeded";
    case Verdict::SKIP:return "Skipped";
  }
  return "Unknown";
}

static const char* verdict_badge(Verdict v) {
  switch (v) {
    case Verdict::AC:  return "[AC]";
    case Verdict::WA:  return "[WA]";
    case Verdict::TLE: return "[TLE]";
    case Verdict::MLE: return "[MLE]";
    case Verdict::RE:  return "[RE]";
    case Verdict::CE:  return "[CE]";
    case Verdict::OLE: return "[OLE]";
    case Verdict::SKIP:return "[SKIP]";
  }
  return "[?]";
}

static const char* verdict_color_code(Verdict v) {
  switch (v) {
    case Verdict::AC:  return C_BG_GREEN;
    case Verdict::WA:  return C_BG_RED;
    case Verdict::TLE: return C_BG_YELLOW;
    case Verdict::MLE: return C_BG_YELLOW;
    case Verdict::RE:  return C_BG_MAGENTA;
    case Verdict::CE:  return C_BG_RED;
    case Verdict::OLE: return C_BG_YELLOW;
    case Verdict::SKIP:return C_BG_CYAN;
  }
  return C_RESET;
}

struct TestResult {
  int index;
  Verdict verdict;
  double time_ms;
  double memory_mb;
  std::string input_preview;
  std::string actual;
  std::string expected;
  std::string checker_comment;
};

static Verdict decide_verdict(const RunResult& run,
                              const CompareResult& cmp,
                              double time_limit_sec,
                              long memory_limit_mb) {
  // Precedence: resource limits first (a killed/OOM process also exits != 0)
  if (run.wall_timed_out || run.status == ProcStatus::KilledByUs ||
      run.cpu_time_sec >= time_limit_sec - 0.05)
    return Verdict::TLE;

  // Memory limit exceeded: RSS over limit (approx). ru_maxrss units differ by
  // OS; treat value > limit MB as exceeded (compare in KB: limit*1024).
  long limit_kb = memory_limit_mb * 1024L;
  if (run.max_rss_kb > 0 && run.max_rss_kb > limit_kb)
    return Verdict::MLE;

  if (run.status == ProcStatus::Signaled ||
      (run.status == ProcStatus::Exited && run.exit_code != 0))
    return Verdict::RE;

  if (!cmp.ok) return Verdict::WA;
  return Verdict::AC;
}

// ============================================================================
//  Compilation
// ============================================================================

static bool compile_solution(const fs::path& source, const fs::path& binary,
                             std::string& error_out,
                             bool local_judge = false) {
  std::string cmd = "g++ -std=c++17 -O2 -Wall -Wextra -I.";
  // Local-preview flow only (see run_local_preview): adds -DMONU_LOCAL_JUDGE
  // so log(...) / cpp-dump debug output is enabled. The judge flow below
  // calls this with local_judge=false (the default) and is unchanged.
  if (local_judge)
    cmd += " -DMONU_LOCAL_JUDGE";
  cmd += " -o \"";
  cmd += binary.string();
  cmd += "\" \"";
  cmd += source.string();
  cmd += "\" 2>&1";
  std::array<char, 1024> buffer;
  std::string result;
  FILE* pipe = popen(cmd.c_str(), "r");
  if (!pipe) {
    error_out = "popen failed";
    return false;
  }
  while (fgets(buffer.data(), (int)buffer.size(), pipe) != nullptr)
    result += buffer.data();
  int status = pclose(pipe);
  if (status != 0) {
    error_out = result.empty() ? "compilation failed (exit " +
                                     std::to_string(status) + ")" : result;
    return false;
  }
  return true;
}

// ============================================================================
//  Local-preview flow (new, separate from judging — runs first, at the top)
// ============================================================================
//
// Runs the solution ONCE more, with -DMONU_LOCAL_JUDGE and stdin redirected
// from input.txt:
//
//     g++ -std=c++17 -O2 -Wall -Wextra -I. -DMONU_LOCAL_JUDGE -o code_local code.cpp
//     code_local < input.txt
//
// then prints an "STDEXP" section (the expected output, output.txt) followed
// by the "STDOUT" of the run — which, with the define, includes any log(...)
// / cpp-dump debug lines (see template.cpp).
//
// This is purely additive: it builds its own `*_local` binary, plays no part
// in judging, and a preview failure (e.g. cpp-dump not resolvable for this
// folder) only prints a warning — the judge flow continues exactly as before.

static void print_numbered_section(const std::string& label,
                                   const std::string& content) {
  std::cout << C_BOLD << label << C_RESET << ":\n";
  std::istringstream iss(content);
  std::string line;
  int line_num = 1;
  while (std::getline(iss, line)) {
    std::cout << "  [" << line_num << "] " << line << "\n";
    ++line_num;
  }
  if (line_num == 1)
    std::cout << "  (empty)\n";
}

static void run_local_preview(const fs::path& source, const fs::path& binary,
                              const fs::path& input_file,
                              const fs::path& expected_file,
                              double time_limit_sec, long memory_limit_mb) {
  if (!fs::exists(input_file)) {
    std::cout << C_YELLOW << "local preview:" << C_RESET
              << " no input.txt in " << input_file.parent_path()
              << " — skipping (judging continues)\n";
    return;
  }

  // separate binary so the judged binary above stays untouched
  fs::path local_binary = fs::path(binary.string() + "_local");

  Spinner spin;
  spin.start("Local preview");
  std::string compile_error;
  bool ok = compile_solution(source, local_binary, compile_error,
                             /*local_judge=*/true);
  spin.stop();
  if (!ok) {
    std::cout << C_YELLOW << "warning:" << C_RESET
              << " local-preview build with -DMONU_LOCAL_JUDGE failed"
                 " (continuing with judging):\n"
              << C_RED << compile_error << C_RESET << "\n";
    std::remove(local_binary.c_str());
    return;
  }

  // code < input.txt  (same time/memory limits, single run)
  std::string input = read_text_file(input_file);
  std::string expected = fs::exists(expected_file)
                             ? read_text_file(expected_file)
                             : std::string("(no output.txt)");
  RunResult run = run_binary(local_binary, input, time_limit_sec,
                             memory_limit_mb);
  std::remove(local_binary.c_str());

  std::cout << C_BOLD << C_CYAN << "local preview" << C_RESET << C_DIM
            << "  (compiled with -DMONU_LOCAL_JUDGE, run as: code < input.txt)"
            << C_RESET << "\n";
  print_numbered_section("STDEXP", expected);
  print_numbered_section("STDOUT", run.stdout_);
  if (!trim(run.stderr_).empty())
    print_numbered_section("Stderr", run.stderr_);
  if (run.wall_timed_out)
    std::cout << C_YELLOW << "  (preview run timed out)" << C_RESET << "\n";
  else if (run.status == ProcStatus::Signaled)
    std::cout << C_YELLOW << "  (preview run killed by signal "
              << run.signal << ")" << C_RESET << "\n";
  else if (run.status == ProcStatus::Exited && run.exit_code != 0)
    std::cout << C_YELLOW << "  (preview run exited with code "
              << run.exit_code << ")" << C_RESET << "\n";
}

// ============================================================================
//  Rendering
// ============================================================================

static std::string progress_bar(double fraction, int width = 26) {
  fraction = std::clamp(fraction, 0.0, 1.0);
  int filled = (int)(fraction * width);
  std::string bar;
  bar += std::string(C_BOLD) + C_BLUE + "[" + C_RESET;
  for (int i = 0; i < width; ++i) {
    if (i < filled)
      bar += std::string(C_GREEN) + "=" + C_RESET;
    else if (i == filled)
      bar += std::string(C_YELLOW) + ">" + C_RESET;
    else
      bar += std::string(C_DIM) + "." + C_RESET;
  }
  bar += std::string(C_BOLD) + C_BLUE + "]" + C_RESET;
  return bar;
}

static std::string fmt_ms(double ms) {
  if (ms < 1.0) return std::to_string((int)(ms * 1000)) + " us";
  if (ms < 1000.0) {
    std::ostringstream os;
    os << std::fixed << std::setprecision(2) << ms << " ms";
    return os.str();
  }
  std::ostringstream os;
  os << std::fixed << std::setprecision(2) << (ms / 1000.0) << " s";
  return os.str();
}

static std::string fmt_mem(long kb) {
  if (kb <= 0) return "-";
  double mb = kb / 1024.0;
  std::ostringstream os;
  os << std::fixed << std::setprecision(1) << mb << " MB";
  return os.str();
}

// ============================================================================
//  Main judge flow
// ============================================================================

int main(int argc, char* argv[]) {

  if (argc < 2) {
    std::cerr << C_BOLD << "oj — offline online judge" << C_RESET << "\n";
    std::cerr << "Usage: " << argv[0] << " <problem_folder> [solution_file]\n";
    std::cerr << "  example: ./oj archives/two_sum\n";
    std::cerr << "  example: ./oj archives/two_sum solution.cpp\n";
    return 1;
  }

  std::string raw_arg = argv[1];
  // Strip http:// or https:// so a URL becomes a usable filesystem path.
  // e.g. "https://codeforces.com/.../1791/C" -> "codeforces.com/.../1791/C"
  std::string cleaned_arg = clean_url(raw_arg);
  fs::path folder = fs::absolute(cleaned_arg);
  fs::path solution_file;
  if (argc >= 3) solution_file = argv[2];

  // Always ensure the folder and default files exist (same as run.cpp).
  // This also handles URLs / paths passed directly, e.g.
  //   ./oj https://codeforces.com/problemset/problem/1791/C
  create_default_files(folder.string(), raw_arg);

  if (solution_file.empty()) {
    fs::path cand1 = folder / "solution.cpp";
    fs::path cand2 = folder / "code.cpp";
    if (fs::exists(cand1)) solution_file = cand1;
    else if (fs::exists(cand2)) solution_file = cand2;
  }
  if (solution_file.empty() || !fs::exists(solution_file)) {
    std::cerr << C_RED << "error:" << C_RESET
              << " no solution file found in " << folder
              << " (looked for solution.cpp / code.cpp)\n";
    return 1;
  }

  // config + tests
  ProblemConfig cfg = load_config(folder);
  std::vector<TestCase> tests = discover_tests(folder);
  if (tests.empty()) {
    std::cerr << C_YELLOW << "warning:" << C_RESET
              << " no test cases found in " << folder << "\n";
    return 0;
  }

  fs::path binary = folder / ("solution_" + std::to_string(getpid()));

  std::cout << C_BOLD << C_CYAN << "oj" << C_RESET << "  ";
  std::cout << C_BOLD << cfg.name << C_RESET << "\n";
  if (!cfg.difficulty.empty()) {
    std::cout << C_DIM << "difficulty: " << cfg.difficulty;
    if (!cfg.tags.empty()) {
      std::cout << "  |  tags:";
      for (size_t ti = 0; ti < cfg.tags.size(); ++ti) {
        if (ti) std::cout << ",";
        std::cout << " " << C_MAGENTA << cfg.tags[ti] << C_RESET;
      }
    }
    std::cout << "\n";
  }
  std::cout << C_DIM << "solution: " << raw_arg << C_RESET << "\n";
  std::cout << C_DIM << "time limit: " << cfg.time_limit_sec * 1000 << " ms  |  "
            << "memory limit: " << cfg.memory_limit_mb << " MB  |  "
            << "checker: " << cfg.checker << C_RESET << "\n";
  std::cout << C_DIM << "tests: " << tests.size() << C_RESET << "\n\n";

  // ---- compile ----
  {
    Spinner spin;
    spin.start("Compiling");
    std::string compile_error;
    bool ok = compile_solution(solution_file, binary, compile_error);
    spin.stop();
    if (!ok) {
      std::cout << C_BG_RED << " " << verdict_badge(Verdict::CE) << " "
                << C_RESET << " Compilation Error\n";
      std::cout << C_RED << compile_error << C_RESET << "\n";
      std::remove(binary.c_str());
      return 1;
    }
    std::cout << C_BG_GREEN << " " << verdict_badge(Verdict::AC) << " "
              << C_RESET << " Compiled successfully\n\n";
  }

  // ---- local preview (new flow, at the top): compiled with
  //      -DMONU_LOCAL_JUDGE, run as `code < input.txt`, shows the STDEXP
  //      (output.txt) section and the STDOUT of the run (incl. logs).
  //      Judging below is unaffected. ----
  run_local_preview(solution_file, binary, folder / "input.txt",
                    folder / "output.txt", cfg.time_limit_sec,
                    cfg.memory_limit_mb);
  std::cout << "\n";

  // ---- run tests ----
  std::vector<TestResult> results;
  results.reserve(tests.size());

  int total = (int)tests.size();
  int passed = 0;
  double max_time_ms = 0.0;
  long max_mem_kb = 0;
  int first_failure = -1;

  for (int i = 0; i < total; ++i) {
    const auto& tc = tests[i];

    Spinner spin;
    std::string label = "test " + std::to_string(tc.index) + "  " +
                        tc.input_path.filename().string();
    spin.start(label);

    RunResult run = run_binary(binary, tc.input,
                               cfg.time_limit_sec, cfg.memory_limit_mb);
    CompareResult cmp = run_checker(tc.expected, run.stdout_, cfg);
    Verdict v = decide_verdict(run, cmp, cfg.time_limit_sec,
                               cfg.memory_limit_mb);

    spin.stop();

    TestResult tr;
    tr.index = tc.index;
    tr.verdict = v;
    tr.time_ms = run.wall_time_sec * 1000.0;
    tr.memory_mb = (double)run.max_rss_kb / 1024.0;
    tr.input_preview = trim(tc.input);
    if (tr.input_preview.size() > 40)
      tr.input_preview = tr.input_preview.substr(0, 37) + "…";
    tr.actual = run.stdout_;
    tr.expected = tc.expected;
    tr.checker_comment = cmp.comment;
    results.push_back(tr);

    if (v == Verdict::AC) {
      ++passed;
    } else if (first_failure == -1) {
      first_failure = i;
    }
    max_time_ms = std::max(max_time_ms, tr.time_ms);
    max_mem_kb = std::max(max_mem_kb, run.max_rss_kb);

    // print one-line result for this test
    const char* vcol = verdict_color_code(v);
    std::cout << C_DIM << std::setw(3) << tc.index << C_RESET << "  "
              << vcol << " " << verdict_badge(v) << " " << verdict_label(v)
              << C_RESET << "  "
              << C_DIM << fmt_ms(tr.time_ms) << "  " << fmt_mem(run.max_rss_kb)
              << C_RESET << "  " << tr.checker_comment << "\n";

  }

  // final progress bar at 100%
  std::cout << "\r" << progress_bar(1.0) << "  "
            << C_BOLD << total << "/" << total << C_RESET << "\n\n";

  // store the actual output of the first test in <problem_folder>/actual.txt
  // (inspect with delta, git diff, or any diff tool)
  std::string actual_output;
  if (!results.empty()) actual_output = results[0].actual;
  {
    std::ofstream hist((folder / "actual.txt").string(), std::ios::trunc);
    hist << actual_output;
  }

  // Run delta between the expected output (output.txt) and the actual output
  // (actual.txt), if delta is installed and both files exist.
  {
    fs::path exp_file = folder / "output.txt";
    fs::path act_file = folder / "actual.txt";
    if (path_exists(exp_file.string()) && path_exists(act_file.string())) {
      std::string cmd = "delta --side-by-side \"" + exp_file.string() +
                        "\" \"" + act_file.string() + "\"";
      std::system(cmd.c_str());
    }
  }

  // ---- summary panel ----
  Verdict overall = (passed == total) ? Verdict::AC : results[first_failure].verdict;
  const char* ocol = verdict_color_code(overall);

  std::cout << C_BOLD << "────────────────────────────────────────────────" << C_RESET << "\n";
  std::cout << ocol << " " << verdict_badge(overall) << " " << verdict_label(overall)
            << C_RESET << "  ";
  std::cout << C_BOLD << passed << "/" << total << C_RESET << " tests passed";
  if (first_failure != -1)
    std::cout << C_DIM << "  (first failure: test " << results[first_failure].index << ")"
              << C_RESET;
  std::cout << "\n";
  std::cout << C_DIM << "max time: " << fmt_ms(max_time_ms)
            << "  |  max memory: " << fmt_mem(max_mem_kb) << C_RESET << "\n";

  // per-test detail table (compact)
  std::cout << "\n" << C_BOLD << "Test-by-test results:" << C_RESET << "\n";
  std::cout << C_DIM << std::setw(6) << std::left << "Test"
            << std::setw(14) << std::left << "Verdict"
            << std::setw(10) << std::left << "Time"
            << std::setw(10) << std::left << "Memory" << C_RESET << "\n";
  for (const auto& tr : results) {
    const char* vcol = verdict_color_code(tr.verdict);
    std::cout << std::setw(6) << std::left << tr.index << "  "
              << vcol << std::setw(12) << std::left << verdict_label(tr.verdict)
              << C_RESET << "  "
              << C_DIM << std::setw(9) << std::left << fmt_ms(tr.time_ms)
              << C_RESET << "  "
              << C_DIM << std::setw(9) << std::left << fmt_mem((long)tr.memory_mb * 1024)
              << C_RESET << "\n";
  }

  // cleanup compiled binary
  std::remove(binary.c_str());

  std::cout << "\n";
  return (overall == Verdict::AC) ? 0 : 1;
}
