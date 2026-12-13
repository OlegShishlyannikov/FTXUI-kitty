// Copyright 2026 Arthur Sonzogni. All rights reserved.
// Use of this source code is governed by the MIT license that can be found in
// the LICENSE file.
//
// htop embedded in a regular FTXUI layout: a resizable split with an ordinary
// FTXUI side panel. Dragging the separator live-resizes the child's PTY.
// Click inside htop to focus it; keyboard/mouse/wheel are forwarded there.
#include <string>  // for string, to_string
#include <vector>  // for vector

#include "ftxui-kitty/component/component.hpp"  // for Button, Renderer, ResizableSplitLeft
#include "ftxui-kitty/component/component_base.hpp"      // for ComponentBase
#include "ftxui-kitty/component/screen_interactive.hpp"  // for ScreenInteractive
#include "ftxui-kitty/component/terminal.hpp"            // for EmbeddedTerminal
#include "ftxui-kitty/dom/elements.hpp"  // for text, vbox, border, gauge, ...

using namespace ftxui;

int main(int argc, char** argv) {
  std::vector<std::string> command;
  for (int i = 1; i < argc; ++i) {
    command.emplace_back(argv[i]);
  }
  if (command.empty()) {
    command = {"htop"};
  }

  auto screen = ScreenInteractive::Fullscreen();

  TerminalOptions options;
  options.command = command;
  options.on_exit = [&] { screen.Exit(); };
  auto terminal = EmbeddedTerminal(options);

  // Wrap the terminal in an FTXUI window titled with the program name.
  std::string title;
  for (const std::string& arg : command) {
    title += (title.empty() ? "" : " ") + arg;
  }
  auto terminal_window = Renderer(terminal, [&, title] {
    return window(text(" " + title + " ") | bold, terminal->Render());
  });

  // A plain FTXUI side panel, to show the terminal is just another component.
  int frame = 0;
  auto quit = Button("  Quit demo  ", screen.ExitLoopClosure());
  auto side_panel = Renderer(quit, [&] {
    const float progress = float(frame % 200) / 200.0F;
    return vbox({
               text("ftxui-kitty") | bold | center,
               text("embedded terminal demo") | center,
               separator(),
               paragraph("The left pane runs a real program in a PTY. "
                         "Click inside it to focus it; keys, clicks and the "
                         "mouse wheel are forwarded."),
               separator(),
               paragraph("Drag the separator: the PTY is live-resized "
                         "(TIOCSWINSZ + SIGWINCH)."),
               separator(),
               text("some live ftxui content:"),
               gauge(progress) | color(Color::Green),
               text("frame " + std::to_string(frame)) | dim,
               separator(),
               quit->Render() | center,
               filler(),
           }) |
           border;
  });

  // htop on the left, side panel on the right; separator is draggable.
  int left_size = 100;
  auto layout = ResizableSplitLeft(terminal_window, side_panel, &left_size);

  auto root = Renderer(layout, [&] {
    ++frame;
    screen.RequestAnimationFrame();  // keep the gauge moving
    return layout->Render();
  });

  screen.Loop(root);
  return 0;
}
