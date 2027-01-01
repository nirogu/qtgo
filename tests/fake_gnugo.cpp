// Standalone process so tests can run it even with an empty PATH.
#include <chrono>
#include <csignal>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>
#ifdef _WIN32
#include <windows.h>
#endif

int main(int argc, char **argv) {
#ifdef _WIN32
  wchar_t path[32768];
  if (!GetModuleFileNameW(nullptr, path, 32768))
    return 1;
  const auto dir = std::filesystem::path(path).parent_path();
#else
  const auto dir = std::filesystem::canonical(argv[0]).parent_path();
#endif
  std::ifstream config(dir / "override");
  std::string target, reply;
  std::getline(config, target);
  std::getline(config, reply);
  if (argc == 2 && std::string(argv[1]) == "--version") {
    if (target == "timeout")
      std::getline(std::cin, reply);
    if (target == "invalid")
      std::cout << "GNU Go 3.8 /private\n";
    else if (target == "extra")
      std::cout << "GNU Go 3.8.1\n/private\n";
    else
      std::cout << "GNU Go 3.8\n";
    return target == "failure";
  }
  std::ofstream args(dir / "args", std::ios::binary);
  for (int i = 1; i < argc; ++i)
    args << argv[i] << '\n';
  args.close();
  std::string black = "=";
  for (std::string command; std::getline(std::cin, command);) {
    std::string value;
    if (command == target) {
      if (reply.empty())
        return 0;
      if (reply == "crash") {
#ifdef _WIN32
        ExitProcess(0xc0000005);
#else
        std::raise(SIGTERM);
#endif
      }
      value = reply;
      if (reply == "= pass") {
        std::cout << "= pa" << std::flush;
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        value = "ss";
      }
    } else if (command == "clear_board" || command == "play black PASS" ||
               command == "play white PASS" || command == "gg-undo 1" ||
               command == "gg-undo 2" || command == "list_stones white" ||
               command == "final_status_list dead")
      value = "=";
    else if (command == "play black D4") {
      black = "= D4";
      value = "=";
    } else if (command == "fixed_handicap 2")
      value = black = "= G7 C3";
    else if (command == "estimate_score")
      value = "= W+4.2 (upper bound: 5.0, lower: 3.4)";
    else if (command == "final_score")
      value = "= B+12.5";
    else if (command == "final_status_list black_territory")
      value = "= A1";
    else if (command == "final_status_list white_territory")
      value = "= J9";
    else if (command == "genmove black")
      value = black = "= D4";
    else if (command == "list_stones black")
      value = black;
    else
      return 1;
    std::cout << value << "\n\n" << std::flush;
  }
}
