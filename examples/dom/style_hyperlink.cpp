// Copyright 2020 Arthur Sonzogni. All rights reserved.
// Use of this source code is governed by the MIT license that can be found in
// the LICENSE file.
#include <ftxui-kitty/dom/elements.hpp>  // for text, operator|, bold, Fit, hbox, Element
#include <ftxui-kitty/screen/screen.hpp>  // for Full, Screen
#include <memory>                   // for allocator

#include "ftxui-kitty/dom/node.hpp"      // for Render
#include "ftxui-kitty/screen/color.hpp"  // for ftxui

int main() {
  using namespace ftxui;
  auto document =  //
      hbox({
          text("This text is an "),
          text("hyperlink") | hyperlink("https://www.google.com"),
          text(". Do you like it?"),
      });
  auto screen = Screen::Create(Dimension::Full(), Dimension::Fit(document));
  Render(screen, document);
  screen.Print();

  return 0;
}
