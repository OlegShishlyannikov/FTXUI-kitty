// Copyright 2026 Arthur Sonzogni. All rights reserved.
// Use of this source code is governed by the MIT license that can be found in
// the LICENSE file.
#ifndef FTXUI_DOM_GRAPHICS_HPP
#define FTXUI_DOM_GRAPHICS_HPP

#include <cstdint>  // for uint8_t, uint32_t, uint64_t
#include <memory>   // for shared_ptr
#include <vector>   // for vector

#include "ftxui-kitty/dom/elements.hpp"     // for Element
#include "ftxui-kitty/screen/terminal.hpp"  // for Dimensions
#include "ftxui-kitty/util/export.hpp"      // for FTXUI_EXPORT

namespace ftxui {

/// @brief Pixel format of the bytes stored in a KittyImage.
///        The values match the Kitty graphics protocol `f=` key.
/// @ingroup dom
enum class KittyFormat : int {
  RGB = 24,   // width*height*3 bytes, no alpha.
  RGBA = 32,  // width*height*4 bytes, alpha is honored by the terminal.
  PNG = 100,  // raw bytes of a .png file; the terminal decodes it.
};

/// @brief A raster image displayed in the terminal grid via the Kitty graphics
///        protocol (Unicode-placeholder method).
///
/// This is the *universal seam*: anything able to produce a raw RGBA/RGB buffer
/// (a procedural generator, a decoded file, raylib via a RenderTexture readback,
/// Dear ImGui / ImPlot via a software renderer or an offscreen GL framebuffer,
/// ...) can be shown by filling `bytes` and handing it to `kittyImage()`.
///
/// Keep the same object alive across frames: the bytes are transmitted to the
/// terminal once, then re-sent only when `revision` changes.
/// @ingroup dom
struct KittyImage {
  uint32_t id = 0;     // 1..0xFFFFFF. 0 => auto-assigned on first render.
  int width_px = 0;    // Image width, in pixels.
  int height_px = 0;   // Image height, in pixels.
  KittyFormat format = KittyFormat::RGBA;
  std::vector<uint8_t> bytes;  // RGBA / RGB pixels, or a PNG file's bytes.
  uint64_t revision = 0;       // Bump after mutating `bytes` to force a resend.
};

/// @brief Build a shared RGBA image (width*height*4 bytes, row-major, no
///        padding). The alpha channel is honored: alpha 0 => fully transparent.
/// @ingroup dom
FTXUI_EXPORT(DOM)
std::shared_ptr<KittyImage> MakeKittyRGBA(int width,
                                          int height,
                                          std::vector<uint8_t> rgba);

/// @brief A DOM element that reserves ceil(w/cell_w) x ceil(h/cell_h) cells and
///        displays `image` there. `image` is shared so its transmission state
///        survives the per-frame rebuild of the element tree.
/// @ingroup dom
FTXUI_EXPORT(DOM) Element kittyImage(std::shared_ptr<KittyImage> image);

/// @brief A DOM element that draws `image` as an overlay composited ON TOP of
///        whatever text shares its box, using a Kitty z-index placement.
///
/// Unlike kittyImage(), this does NOT consume the cells: the text underneath
/// stays as real cells and shows through transparent / semi-transparent pixels
/// (the alpha channel is blended over the text by the terminal). The image is
/// scaled to fill the element's box. Compose it over content with `dbox`.
///
/// `z >= 0` draws above the text; `z < 0` draws below the text (but above the
/// cell background). Uses absolute terminal positioning, so it assumes the
/// frame's top-left is the terminal origin, i.e. a fullscreen / alternate-screen
/// app (`ScreenInteractive::Fullscreen()`).
/// @ingroup dom
FTXUI_EXPORT(DOM)
Element kittyOverlay(std::shared_ptr<KittyImage> image, int z = 1);

/// @brief Best-effort probe for Kitty-graphics support, based on environment
///        variables ($KITTY_WINDOW_ID, $TERM, $TERM_PROGRAM, ...). A real
///        round-trip query is a future improvement.
/// @ingroup dom
FTXUI_EXPORT(DOM) bool TerminalSupportsKittyGraphics();

/// @brief Terminal cell size in pixels, used to convert image pixels to a cell
///        count. Returns {0,0} when the terminal does not report it.
/// @ingroup dom
FTXUI_EXPORT(DOM) Dimensions KittyCellPixelSize();

/// @brief Delete every image this process transmitted. Call before exiting (and
///        when leaving the alternate screen) to avoid leaving images behind.
/// @ingroup dom
FTXUI_EXPORT(DOM) void KittyDeleteAllImages();

}  // namespace ftxui

#endif  // FTXUI_DOM_GRAPHICS_HPP
