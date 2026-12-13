// Copyright 2026 Arthur Sonzogni. All rights reserved.
// Use of this source code is governed by the MIT license that can be found in
// the LICENSE file.
#include <cmath>    // for sin
#include <cstdint>  // for uint8_t
#include <memory>   // for shared_ptr
#include <string>   // for string, to_string
#include <vector>   // for vector

#include "ftxui-kitty/component/component.hpp"           // for Renderer, CatchEvent
#include "ftxui-kitty/component/component_base.hpp"      // for ComponentBase
#include "ftxui-kitty/component/event.hpp"               // for Event
#include "ftxui-kitty/component/screen_interactive.hpp"  // for ScreenInteractive
#include "ftxui-kitty/dom/elements.hpp"  // for vbox, hbox, text, border, ...
#include "ftxui-kitty/dom/graphics.hpp"  // for KittyImage, kittyImage, ...

using namespace ftxui;

// Animate a plasma directly into the RGBA buffer, then bump `revision` so the
// image is re-transmitted. With the shared-memory fast path each re-transmit is
// a tiny escape, so this stays cheap on the wire even at high frame rates.
static void RenderPlasma(KittyImage& image, int t) {
  const int w = image.width_px;
  const int h = image.height_px;
  const float ft = static_cast<float>(t);
  for (int y = 0; y < h; ++y) {
    for (int x = 0; x < w; ++x) {
      const size_t i = (static_cast<size_t>(y) * w + x) * 4;
      float v = std::sin(x * 0.05F + ft * 0.06F) +
                std::sin(y * 0.06F - ft * 0.04F) +
                std::sin((x + y) * 0.04F + ft * 0.05F);
      v = (v + 3.0F) / 6.0F;  // normalize to 0..1
      const float phase = v * 6.2832F;
      image.bytes[i + 0] = static_cast<uint8_t>(127 + 127 * std::sin(phase));
      image.bytes[i + 1] =
          static_cast<uint8_t>(127 + 127 * std::sin(phase + 2.094F));
      image.bytes[i + 2] =
          static_cast<uint8_t>(127 + 127 * std::sin(phase + 4.188F));
      image.bytes[i + 3] = 255;
    }
  }
  image.revision++;  // signal that the pixels changed -> re-transmit
}

int main() {
  const int kWidth = 320;
  const int kHeight = 240;
  auto image = MakeKittyRGBA(
      kWidth, kHeight,
      std::vector<uint8_t>(static_cast<size_t>(kWidth) * kHeight * 4, 0));

  auto screen = ScreenInteractive::Fullscreen();
  int frame = 0;

  auto renderer = Renderer([&] {
    RenderPlasma(*image, frame++);
    auto doc = vbox({
                   text("ftxui-kitty — animated RGBA via shared memory") | bold,
                   text(TerminalSupportsKittyGraphics()
                            ? "kitty graphics: detected"
                            : "kitty graphics: NOT detected"),
                   text("frame: " + std::to_string(frame)),
                   separator(),
                   hbox({kittyImage(image) | border, filler()}),
                   separator(),
                   text("Press 'q' to quit."),
               }) |
               border;
    screen.RequestAnimationFrame();  // keep animating
    return doc;
  });

  renderer |= CatchEvent([&](const Event& event) {
    if (event == Event::Character('q') || event == Event::Escape) {
      screen.Exit();
      return true;
    }
    return false;
  });

  screen.Loop(renderer);
  // Images are deleted automatically on teardown.
  return 0;
}
