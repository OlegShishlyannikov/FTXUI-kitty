// Copyright 2026 Arthur Sonzogni. All rights reserved.
// Use of this source code is governed by the MIT license that can be found in
// the LICENSE file.
#ifndef FTXUI_COMPONENT_TERMINAL_HPP
#define FTXUI_COMPONENT_TERMINAL_HPP

#include <functional>  // for function
#include <string>      // for string
#include <vector>      // for vector

#include "ftxui-kitty/component/component_base.hpp"  // for Component

// This is a SEPARATE, opt-in component (CMake target `ftxui-kitty-term`,
// option FTXUI_BUILD_TERMINAL). It depends on libvterm and forkpty, so it is
// kept out of the dependency-free core libraries.

namespace ftxui {

/// @brief Options for the embedded terminal component.
struct TerminalOptions {
  // The program to run and its arguments, e.g. {"htop"} or {"/bin/sh"}.
  std::vector<std::string> command = {"/bin/sh"};
  // The value of $TERM exported to the child process.
  std::string term = "xterm-256color";
  // Called on the UI thread once the child process exits (optional). A common
  // use is `[&]{ screen.Exit(); }` to close the app when the shell exits.
  std::function<void()> on_exit;
};

/// @brief A focusable component that runs `options.command` inside a PTY,
///        emulates its terminal output with libvterm, and renders the resulting
///        cell grid. Keyboard events are forwarded to the child as raw bytes.
///        The element fills the box it is given (wrap with size()/flex).
Component EmbeddedTerminal(TerminalOptions options);

/// @brief Convenience overload: run `command` with default options.
Component EmbeddedTerminal(std::vector<std::string> command);

}  // namespace ftxui

#endif  // FTXUI_COMPONENT_TERMINAL_HPP
