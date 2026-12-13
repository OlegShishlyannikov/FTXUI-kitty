// Copyright 2020 Arthur Sonzogni. All rights reserved.
// Use of this source code is governed by the MIT license that can be found in
// the LICENSE file.
#ifndef FTXUI_SCREEN_SCREEN_HPP
#define FTXUI_SCREEN_SCREEN_HPP

#include <cstdint>     // for uint8_t
#include <functional>  // for function
#include <string>      // for string, basic_string, allocator
#include <vector>      // for vector

#include "ftxui-kitty/screen/surface.hpp"   // for Surface
#include "ftxui-kitty/screen/terminal.hpp"  // for Dimensions
#include "ftxui-kitty/util/export.hpp"      // for FTXUI_EXPORT

namespace ftxui {

/// @brief Define how the Screen's dimensions should look like.
/// @ingroup screen
namespace Dimension {
FTXUI_EXPORT(SCREEN) Dimensions Fixed(int);
FTXUI_EXPORT(SCREEN) Dimensions Full();
}  // namespace Dimension

/// @brief A rectangular grid of Cell.
/// @ingroup screen
class FTXUI_EXPORT(SCREEN) Screen : public Surface {
 public:
  // Constructors:
  Screen(int dimx, int dimy);
  static Screen Create(Dimensions dimension);
  static Screen Create(Dimensions width, Dimensions height);

  // Destructor:
  ~Screen() override = default;

  std::string ToString() const;
  void ToString(std::string& ss) const;

  // Queue a raw terminal escape sequence (e.g. a Kitty graphics command) to be
  // emitted just before the grid on the next frame flush, so out-of-band data
  // stays in sync with the rendered cells. See dom/graphics.hpp.
  void AddGraphicsCommand(std::string command);
  // Append all queued graphics commands to |output| and clear the queue.
  void EmitGraphicsCommands(std::string& output);

  // Like AddGraphicsCommand, but for sequences that must run AFTER the grid and
  // that move the cursor (e.g. an absolute-positioned Kitty image placement
  // drawn over the text). EmitGraphicsOverlays wraps the whole batch in a cursor
  // save/restore so the frame's cursor model is preserved.
  void AddGraphicsOverlay(std::string command);
  // Append all queued overlays to |output| (inside DECSC/DECRC) and clear them.
  void EmitGraphicsOverlays(std::string& output);

  // Queue a cleanup escape (e.g. a Kitty delete-image) to be emitted once during
  // teardown, while the alternate screen is still active, so images are removed
  // before the screen is restored. See dom/graphics.hpp.
  void AddGraphicsCleanup(std::string command);
  // Append all queued cleanup commands to |output| and clear them.
  void EmitGraphicsCleanup(std::string& output);

  // Print the Screen on to the terminal.
  void Print() const;

  // Fill the screen with space and reset any screen state, like hyperlinks, and
  // cursor
  void Clear();

  // Move the terminal cursor n-lines up with n = dimy().
  std::string ResetPosition(bool clear = false) const;
  void ResetPosition(std::string& ss, bool clear = false) const;

  void ApplyShader();

  struct Cursor {
    int x = 0;
    int y = 0;

    enum Shape {
      Hidden = 0,
      BlockBlinking = 1,
      Block = 2,
      UnderlineBlinking = 3,
      Underline = 4,
      BarBlinking = 5,
      Bar = 6,
    };
    Shape shape = Hidden;
  };

  Cursor cursor() const { return cursor_; }
  void SetCursor(Cursor cursor) { cursor_ = cursor; }

  // Store an hyperlink in the screen. Return the id of the hyperlink. The id is
  // used to identify the hyperlink when the user click on it.
  uint8_t RegisterHyperlink(std::string_view link);
  const std::string& Hyperlink(uint8_t id) const;

  using SelectionStyle = std::function<void(Cell&)>;
  const SelectionStyle& GetSelectionStyle() const;
  void SetSelectionStyle(SelectionStyle decorator);

 protected:
  Cursor cursor_;
  std::vector<std::string> hyperlinks_ = {""};

  // Raw escape sequences (e.g. Kitty graphics) queued to be flushed before the
  // grid. Drained by EmitGraphicsCommands() each frame.
  std::vector<std::string> graphics_commands_;

  // Cursor-moving sequences (e.g. Kitty image placements) flushed after the
  // grid, inside a cursor save/restore. Drained by EmitGraphicsOverlays().
  std::vector<std::string> graphics_overlays_;

  // Cleanup sequences (e.g. Kitty delete-image) flushed during teardown, before
  // the alternate screen is restored. Drained by EmitGraphicsCleanup().
  std::vector<std::string> graphics_cleanup_;

  // The current selection style. This is overridden by various dom elements.
  SelectionStyle selection_style_ = [](Cell& cell) { cell.inverted ^= true; };
};

}  // namespace ftxui

#endif  // FTXUI_SCREEN_SCREEN_HPP
