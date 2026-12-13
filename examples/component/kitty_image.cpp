// Copyright 2026 Arthur Sonzogni. All rights reserved.
// Use of this source code is governed by the MIT license that can be found in
// the LICENSE file.
#include <cmath>    // for sqrt
#include <cstdint>  // for uint8_t
#include <memory>   // for shared_ptr
#include <string>   // for string
#include <vector>   // for vector

#include "ftxui-kitty/component/component.hpp"        // for Renderer, CatchEvent
#include "ftxui-kitty/component/component_base.hpp"   // for ComponentBase
#include "ftxui-kitty/component/event.hpp"            // for Event
#include "ftxui-kitty/component/screen_interactive.hpp"  // for ScreenInteractive
#include "ftxui-kitty/dom/elements.hpp"  // for vbox, hbox, text, border, ...
#include "ftxui-kitty/dom/graphics.hpp"  // for KittyImage, kittyImage, ...

using namespace ftxui;

// A 240x240 RGBA test pattern: R ramps horizontally, G ramps vertically, and a
// circular hole in the middle is fully transparent (alpha=0) to demonstrate
// that the alpha channel is honored - the terminal background shows through.
static std::shared_ptr<KittyImage> MakeGradient(int w, int h) {
  std::vector<uint8_t> px(static_cast<size_t>(w) * h * 4);
  for (int y = 0; y < h; ++y) {
    for (int x = 0; x < w; ++x) {
      const size_t i = (static_cast<size_t>(y) * w + x) * 4;
      px[i + 0] = static_cast<uint8_t>(255 * x / (w - 1));  // red
      px[i + 1] = static_cast<uint8_t>(255 * y / (h - 1));  // green
      px[i + 2] = 128;                                      // blue
      const float dx = (x - w / 2.0F) / (w / 2.0F);
      const float dy = (y - h / 2.0F) / (h / 2.0F);
      const float d = std::sqrt(dx * dx + dy * dy);
      px[i + 3] = d < 0.5F ? 0 : 255;  // transparent disk in the center
    }
  }
  return MakeKittyRGBA(w, h, std::move(px));
}

int main() {
  auto image = MakeGradient(240, 240);

  auto screen = ScreenInteractive::Fullscreen();

  auto renderer = Renderer([&] {
    const Dimensions cell = KittyCellPixelSize();
    const std::string support =
        TerminalSupportsKittyGraphics()
            ? "kitty graphics: detected"
            : "kitty graphics: NOT detected (image may not appear)";
    const std::string cellinfo =
        "cell size: " + std::to_string(cell.dimx) + "x" +
        std::to_string(cell.dimy) + " px";
    return vbox({
               text("ftxui-kitty — Kitty graphics protocol demo") | bold,
               text(support),
               text(cellinfo),
               separator(),
               hbox({
                   kittyImage(image) | border,
                   filler(),
               }),
               separator(),
               text("Press 'q' to quit."),
           }) |
           border;
  });

  renderer |= CatchEvent([&](const Event& event) {
    if (event == Event::Character('q') || event == Event::Escape) {
      screen.Exit();
      return true;
    }
    return false;
  });

  screen.Loop(renderer);
  // Transmitted images are deleted automatically on teardown.
  return 0;
}
