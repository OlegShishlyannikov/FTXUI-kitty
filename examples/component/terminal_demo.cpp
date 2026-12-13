// Copyright 2026 Arthur Sonzogni. All rights reserved.
// Use of this source code is governed by the MIT license that can be found in
// the LICENSE file.
#include <string>   // for string
#include <vector>   // for vector

#include "ftxui-kitty/component/screen_interactive.hpp"  // for ScreenInteractive
#include "ftxui-kitty/component/terminal.hpp"            // for EmbeddedTerminal

using namespace ftxui;

// Usage:
//   ftxui_example_terminal              # runs /bin/sh
//   ftxui_example_terminal htop
//   ftxui_example_terminal bash -c "echo hi; sleep 1"
//
// The FTXUI app fills the screen with the child terminal and exits when the
// child process exits (e.g. type `exit`, or `q` inside htop).
int main(int argc, char** argv) {
  std::vector<std::string> command;
  for (int i = 1; i < argc; ++i) {
    command.emplace_back(argv[i]);
  }
  if (command.empty()) {
    command = {"/bin/sh"};
  }

  auto screen = ScreenInteractive::Fullscreen();

  TerminalOptions options;
  options.command = command;
  options.on_exit = [&] { screen.Exit(); };

  screen.Loop(EmbeddedTerminal(options));
  return 0;
}
