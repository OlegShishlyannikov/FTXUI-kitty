// Copyright 2026 Arthur Sonzogni. All rights reserved.
// Use of this source code is governed by the MIT license that can be found in
// the LICENSE file.
#include <cstdint>  // for uint8_t
#include <memory>   // for shared_ptr
#include <string>   // for string, to_string
#include <vector>   // for vector

#include "ftxui-kitty/component/component.hpp"           // for Renderer, CatchEvent
#include "ftxui-kitty/component/component_base.hpp"      // for ComponentBase
#include "ftxui-kitty/component/event.hpp"               // for Event
#include "ftxui-kitty/component/screen_interactive.hpp"  // for ScreenInteractive
#include "ftxui-kitty/dom/elements.hpp"  // for vbox, dbox, text, border, ...
#include "ftxui-kitty/dom/graphics.hpp"  // for KittyImage, kittyOverlay, ...

using namespace ftxui;

// A semi-transparent RGBA wash: diagonal color gradient at constant alpha, so
// the real ftxui text beneath shows through (~alpha/255).
static std::shared_ptr<KittyImage> MakeTranslucent(int w, int h, uint8_t alpha) {
  std::vector<uint8_t> px(static_cast<size_t>(w) * h * 4);
  for (int y = 0; y < h; ++y) {
    for (int x = 0; x < w; ++x) {
      const size_t i = (static_cast<size_t>(y) * w + x) * 4;
      px[i + 0] = static_cast<uint8_t>(255 * x / (w - 1));        // red
      px[i + 1] = static_cast<uint8_t>(255 * y / (h - 1));        // green
      px[i + 2] = static_cast<uint8_t>(255 - 255 * x / (w - 1));  // blue
      px[i + 3] = alpha;                                          // constant alpha
    }
  }
  return MakeKittyRGBA(w, h, std::move(px));
}

int main() {
  auto image = MakeTranslucent(480, 320, /*alpha=*/120);
  int z = 1;  // >=0 over text, <0 under text

  auto screen = ScreenInteractive::Fullscreen();

  auto renderer = Renderer([&] {
    Elements lines;
    for (int i = 0; i < 12; ++i) {
      lines.push_back(text("  Row " + std::to_string(i) +
                           ": real ftxui text, fully selectable & styled, "
                           "with a translucent image composited on top."));
    }
    auto text_layer = vbox(std::move(lines)) | flex;

    return vbox({
               text("ftxui-kitty — kittyOverlay (semi-transparent OVER text)") |
                   bold,
               text(TerminalSupportsKittyGraphics()
                        ? "kitty graphics: detected"
                        : "kitty graphics: NOT detected"),
               text(std::string("z = ") + std::to_string(z) + "  (" +
                    (z >= 0 ? "image OVER text" : "image UNDER text") +
                    ")  — press SPACE to toggle"),
               separator(),
               dbox({
                   text_layer,
                   kittyOverlay(image, z),
               }) | flex | border,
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
    if (event == Event::Character(' ')) {
      z = (z >= 0) ? -1 : 1;  // toggle over/under text
      return true;
    }
    return false;
  });

  screen.Loop(renderer);
  // Transmitted images are deleted automatically on teardown.
  return 0;
}
