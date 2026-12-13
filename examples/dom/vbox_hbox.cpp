// Copyright 2020 Arthur Sonzogni. All rights reserved.
// Use of this source code is governed by the MIT license that can be found in
// the LICENSE file.
#include <stdio.h>                  // for getchar
#include <ftxui-kitty/dom/elements.hpp>   // for filler, text, hbox, vbox
#include <ftxui-kitty/screen/screen.hpp>  // for Full, Screen
#include <memory>                   // for allocator

#include "ftxui-kitty/dom/node.hpp"      // for Render
#include "ftxui-kitty/screen/color.hpp"  // for ftxui

int main() {
  using namespace ftxui;
  auto document =  //
      vbox({
          hbox({
              text("north-west"),
              filler(),
              text("north-east"),
          }),
          filler(),
          hbox({
              filler(),
              text("center"),
              filler(),
          }),
          filler(),
          hbox({
              text("south-west"),
              filler(),
              text("south-east"),
          }),
      });
  auto screen = Screen::Create(Dimension::Full());
  Render(screen, document);
  screen.Print();
  getchar();

  return 0;
}
