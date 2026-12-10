#include <array>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
#include <sys/stat.h>

bool path_exists(const std::string &p) {
  struct stat st;
  return ::stat(p.c_str(), &st) == 0;
}

std::string join_path(const std::string &a, const std::string &b) {
  if (a.empty())
    return b;
  if (a.back() == '/')
    return a + b;
  return a + "/" + b;
}

std::string base_name(const std::string &p) {
  std::string s = p;
  while (s.size() > 1 && s.back() == '/')
    s.pop_back();
  size_t pos = s.find_last_of('/');
  return (pos == std::string::npos) ? s : s.substr(pos + 1);
}

void create_directories(const std::string &p) {
  // mkdir -p equivalent without shell injection risk of unquoted paths
  std::string cmd = std::string("mkdir -p \"") + p + "\"";
  // NOLINTNEXTLINE(cert-env33-c)
  std::system(cmd.c_str());
}

std::string get_ist_datetime() {
  // IST is UTC+5:30. Adding the offset to the timestamp (instead of only
  // to the hour/minute fields) lets gmtime roll over to the correct
  // day/month/year when IST is already on the next date.
  std::time_t now = std::time(nullptr);
  std::time_t ist = now + 5 * 3600 + 30 * 60;
  auto utc = *std::gmtime(&ist);

  // Convert to 12-hour format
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

bool is_effectively_empty(const std::string &file_path) {
  if (!path_exists(file_path))
    return true;
  std::ifstream file(file_path);
  std::string line;
  while (std::getline(file, line)) {
    for (char c : line) {
      if (!std::isspace(c))
        return false;
    }
  }
  return true;
}

void create_default_files(const std::string &folder) {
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
                          base_name(folder) +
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

void display_loader(std::atomic<bool> &loading) {
  std::vector<std::string> spin = {"⠋", "⠙", "⠹", "⠸", "⠼",
                                   "⠴", "⠦", "⠧", "⠇", "⠏"};
  size_t frame = 0;
  int seconds = 0;

  while (loading) {
    std::cout << "\b" << spin[frame];
    frame = (frame + 1) % spin.size();
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    seconds++;
  }
  std::cout << "\bDone! (" << seconds / 10 << "s)" << std::endl;
}

void run_tests(const std::string &folder) {
  // Only use input.txt and output.txt for single test case
  std::string input_path = join_path(folder, "input.txt");
  std::string output_path = join_path(folder, "output.txt");
  std::string input_str, result, expected, diff_str;
  std::string test_case_number = "1";

  // Compile the C++ program first
  bool use_online_judge = std::getenv("OJ") !=
                          nullptr; // Set OJ=1 in env to enable MONU_LOCAL_JUDGE
  std::string compile_command = "g++ -std=c++17 -O2 -Wall -Wextra -I. ";
  if (use_online_judge)
    compile_command += "-DMONU_LOCAL_JUDGE ";
  // Also add contest root so <bits/stdc++.h> shim resolves even with OJ=1
  // (cpp-dump include in template uses relative path, keep -I. first)
  compile_command +=
      "-o " + folder + "/code " + folder + "/code.cpp";

  std::cout << "\033[1mCompiling...\033[0m\n";
  int compile_status = std::system(compile_command.c_str());

  if (compile_status != 0) {
    std::cerr << "\033[1;31mCompilation failed for folder " << folder
              << ". Exiting.\033[0m\n";
    return;
  }

  // Read input
  std::ifstream input_file(input_path);
  std::stringstream input_buffer;
  input_buffer << input_file.rdbuf();
  input_str = input_buffer.str();

  // Run the program ONCE
  std::string run_command = folder + "/code < " + input_path;
  std::array<char, 128> buffer;
  FILE *pipe = popen(run_command.c_str(), "r");
  while (fgets(buffer.data(), 128, pipe) != nullptr) {
    result += buffer.data();
  }
  pclose(pipe);

  // Read expected output
  std::ifstream expected_file(output_path);
std::stringstream expected_buffer;
expected_buffer << expected_file.rdbuf();
expected = expected_buffer.str();

// Print full input, output, expected in vertical format before the table
auto print_vertical = [](const std::string &label, const std::string &content) {
  std::cout << "\033[1m" << label << ":\033[0m\n";
  std::istringstream iss(content);
  std::string line;
  int line_num = 1;
  while (std::getline(iss, line)) {
    std::cout << "  [" << line_num << "] " << line << "\n";
    line_num++;
  }
  if (line_num == 1)
    std::cout << "  (empty)\n";
};
print_vertical("Input", input_str);
print_vertical("Output", result);
print_vertical("Expected", expected);
std::cout << "\033[1m(Use OJ=1 ./run folder to simulate judge "
             "environment)\033[0m\n\n";

// Print summary table header
std::cout << "\033[1m=========================================================="
             "======================================================\033[0m\n";
std::cout
    << "\033[1m| Test Case | Status   | Input                | Output          "
       "     | Expected             | Diff                |\033[0m\n";
std::cout
    << "\033[1m|-----------|----------|----------------------|-----------------"
       "-----|----------------------|---------------------|\033[0m\n";

if (is_effectively_empty(input_path)) {
  input_str = "No Input";
  result = "No Output";
  expected = path_exists(output_path) ? "See file" : "No expected output file";
  diff_str = "No difference to show";
  std::string status_colored =
      "\033[1;43;30m Skipped \033[0m"; // Yellow background, black text

  auto full_content = [](const std::string &s) {
    std::string out;
    std::istringstream iss(s);
    std::string line;
    bool first = true;
    while (std::getline(iss, line)) {
      if (!first)
        out += "  ";
      out += line;
      first = false;
    }
    if (out.empty())
      out = "(empty)";
    return out;
  };

  std::cout << "| " << std::setw(9) << test_case_number << " | " << std::setw(9)
            << status_colored << " | " << full_content(input_str) << " | "
            << full_content(result) << " | " << full_content(expected) << " | "
            << full_content(diff_str) << " |\n";
} else {
  // Fix output comparison: ignore trailing whitespace and newlines
  auto trim = [](std::string s) {
    // Remove trailing whitespace
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' ||
                          s.back() == ' ' || s.back() == '\t'))
      s.pop_back();
    // Remove leading whitespace
    while (!s.empty() && (s.front() == '\n' || s.front() == '\r' ||
                          s.front() == ' ' || s.front() == '\t'))
      s.erase(0, 1);
    return s;
  };

  std::string status, status_colored;
  std::string trimmed_result = trim(result);
  std::string trimmed_expected = trim(expected);

  if (trimmed_result == trimmed_expected) {
    status = "Passed";
    status_colored =
        "\033[1;42;30m Passed \033[0m"; // Green background, black text
  } else {
    status = "Failed";
    status_colored =
        "\033[1;41;97m Failed \033[0m"; // Red background, white text
  }

  // Compare expected and actual output line by line
  std::istringstream expected_stream(expected);
  std::istringstream result_stream(result);
  std::string expected_line, result_line;
  bool difference_found = false;
  std::stringstream diff_buffer;

  while (std::getline(expected_stream, expected_line) &&
         std::getline(result_stream, result_line)) {
    if (expected_line != result_line) {
      diff_buffer << "- " << expected_line << " | + " << result_line << "\n";
      difference_found = true;
    }
  }
  while (std::getline(expected_stream, expected_line)) {
    diff_buffer << "- " << expected_line << "\n";
    difference_found = true;
  }
  while (std::getline(result_stream, result_line)) {
    diff_buffer << "+ " << result_line << "\n";
    difference_found = true;
  }
  diff_str = difference_found ? diff_buffer.str() : "No difference";

  // Print horizontal table row
  auto compact = [](const std::string &s) {
    std::string out;
    std::istringstream iss(s);
    std::string line;
    bool first = true;
    while (std::getline(iss, line)) {
      if (!first)
        out += "  ";
      out += line;
      first = false;
    }
    if (out.empty())
      out = "(empty)";
    if (out.size() > 20)
      out = out.substr(0, 17) + "...";
    return out;
  };

  std::cout << "| " << std::setw(9) << test_case_number << " | " << std::setw(9)
            << status_colored << " | " << std::setw(20) << compact(input_str)
            << " | " << std::setw(20) << compact(result) << " | "
            << std::setw(20) << compact(expected) << " | " << std::setw(19)
            << compact(diff_str) << " |\n";
}

// Print table footer
std::cout << "\033[1m=========================================================="
             "======================================================\033[0m\n";

// Clean up - remove compiled program
  std::remove(join_path(folder, "code").c_str());
}

int main(int argc, char *argv[]) {
  if (argc != 2) {
    std::cerr << "Usage: " << argv[0] << " <folder_name>\n";
    std::cerr << "(Set OJ=1 in environment to enable MONU_LOCAL_JUDGE macro "
                 "during compilation)\n";
    return 1;
  }

  std::string folder(argv[1]);
  create_default_files(folder);

  // Check if any input.txt file is present
  if (path_exists(join_path(folder, "input.txt"))) {
    std::cout << "\033[1;32mRunning tests for " << folder << "\033[0m\n";
    run_tests(folder);
  } else {
    std::cout << "\033[1;33mNo input files found in " << folder
              << ". Only creating default files.\033[0m\n";
  }

  return 0;
}
