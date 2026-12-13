// Copyright 2025 Arthur Sonzogni. All rights reserved.
// Use of this source code is governed by the MIT license that can be found in
// the LICENSE file.
#include <ftxui-kitty/dom/elements.hpp>
#include <ftxui-kitty/screen/screen.hpp>
#include <ftxui-kitty/component/component.hpp>
#include <ftxui-kitty/component/app.hpp>

int main() {
  using namespace ftxui;
  auto screen = App::TerminalOutput();
  auto component = Button("Quit", screen.ExitLoopClosure());
  screen.Loop(component);
  return 0;
}

