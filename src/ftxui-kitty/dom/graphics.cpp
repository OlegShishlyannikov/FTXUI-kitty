// Copyright 2026 Arthur Sonzogni. All rights reserved.
// Use of this source code is governed by the MIT license that can be found in
// the LICENSE file.
#include "ftxui-kitty/dom/graphics.hpp"

#include <algorithm>  // for min, max
#include <array>      // for array
#include <atomic>     // for atomic
#include <cstdint>    // for uint8_t, uint32_t, uint64_t
#include <cstdlib>    // for getenv
#include <iostream>   // for cout, flush
#include <map>        // for map
#include <memory>     // for make_shared, shared_ptr
#include <mutex>      // for mutex, lock_guard
#include <string>     // for string, to_string
#include <utility>    // for move
#include <vector>     // for vector

#include "ftxui-kitty/dom/node.hpp"         // for Node
#include "ftxui-kitty/dom/requirement.hpp"  // for Requirement
#include "ftxui-kitty/screen/box.hpp"       // for Box
#include "ftxui-kitty/screen/color.hpp"     // for Color
#include "ftxui-kitty/screen/screen.hpp"    // for Cell, Screen

#if defined(__unix__) || (defined(__APPLE__) && defined(__MACH__))
#include <cstring>      // for memcpy
#include <fcntl.h>      // for shm_open, O_*
#include <sys/ioctl.h>  // for ioctl, winsize, TIOCGWINSZ
#include <sys/mman.h>   // for mmap, munmap, shm_open, shm_unlink
#include <unistd.h>     // for STDOUT_FILENO, ftruncate, close, getpid
#define FTXUI_KITTY_HAS_WINSIZE 1
#define FTXUI_KITTY_HAS_SHM 1
#endif

namespace ftxui {
namespace {

// The Kitty "row/column" combining marks. The N-th mark encodes the value N,
// for both the row and the column of an image cell. Source of truth:
// https://github.com/kovidgoyal/kitty/blob/master/gen/rowcolumn-diacritics.txt
constexpr std::array<uint32_t, 331> kRowColumnDiacritics = {{
    0x0305,  0x030D,  0x030E,  0x0310,  0x0312,  0x033D,  0x033E,  0x033F,
    0x0346,  0x034A,  0x034B,  0x034C,  0x0350,  0x0351,  0x0352,  0x0357,
    0x035B,  0x0363,  0x0364,  0x0365,  0x0366,  0x0367,  0x0368,  0x0369,
    0x036A,  0x036B,  0x036C,  0x036D,  0x036E,  0x036F,  0x0483,  0x0484,
    0x0485,  0x0486,  0x0487,  0x0592,  0x0593,  0x0594,  0x0595,  0x0597,
    0x0598,  0x0599,  0x059C,  0x059D,  0x059E,  0x059F,  0x05A0,  0x05A1,
    0x05A8,  0x05A9,  0x05AB,  0x05AC,  0x05AF,  0x05C4,  0x0610,  0x0611,
    0x0612,  0x0613,  0x0614,  0x0615,  0x0616,  0x0617,  0x0657,  0x0658,
    0x0659,  0x065A,  0x065B,  0x065D,  0x065E,  0x06D6,  0x06D7,  0x06D8,
    0x06D9,  0x06DA,  0x06DB,  0x06DC,  0x06DF,  0x06E0,  0x06E1,  0x06E2,
    0x06E4,  0x06E7,  0x06E8,  0x06EB,  0x06EC,  0x0730,  0x0732,  0x0733,
    0x0735,  0x0736,  0x073A,  0x073D,  0x073F,  0x0740,  0x0741,  0x0743,
    0x0745,  0x0747,  0x0749,  0x074A,  0x07EB,  0x07EC,  0x07ED,  0x07EE,
    0x07EF,  0x07F0,  0x07F1,  0x07F3,  0x0816,  0x0817,  0x0818,  0x0819,
    0x081B,  0x081C,  0x081D,  0x081E,  0x081F,  0x0820,  0x0821,  0x0822,
    0x0823,  0x0825,  0x0826,  0x0827,  0x0829,  0x082A,  0x082B,  0x082C,
    0x082D,  0x0951,  0x0953,  0x0954,  0x0F82,  0x0F83,  0x0F86,  0x0F87,
    0x135D,  0x135E,  0x135F,  0x17DD,  0x193A,  0x1A17,  0x1A75,  0x1A76,
    0x1A77,  0x1A78,  0x1A79,  0x1A7A,  0x1A7B,  0x1A7C,  0x1B6B,  0x1B6D,
    0x1B6E,  0x1B6F,  0x1B70,  0x1B71,  0x1B72,  0x1B73,  0x1CD0,  0x1CD1,
    0x1CD2,  0x1CDA,  0x1CDB,  0x1CE0,  0x1DC0,  0x1DC1,  0x1DC3,  0x1DC4,
    0x1DC5,  0x1DC6,  0x1DC7,  0x1DC8,  0x1DC9,  0x1DCB,  0x1DCC,  0x1DD1,
    0x1DD2,  0x1DD3,  0x1DD4,  0x1DD5,  0x1DD6,  0x1DD7,  0x1DD8,  0x1DD9,
    0x1DDA,  0x1DDB,  0x1DDC,  0x1DDD,  0x1DDE,  0x1DDF,  0x1DE0,  0x1DE1,
    0x1DE2,  0x1DE3,  0x1DE4,  0x1DE5,  0x1DE6,  0x1DFE,  0x20D0,  0x20D1,
    0x20D4,  0x20D5,  0x20D6,  0x20D7,  0x20DB,  0x20DC,  0x20E1,  0x20E7,
    0x20E9,  0x20F0,  0x2CEF,  0x2CF0,  0x2CF1,  0x2DE0,  0x2DE1,  0x2DE2,
    0x2DE3,  0x2DE4,  0x2DE5,  0x2DE6,  0x2DE7,  0x2DE8,  0x2DE9,  0x2DEA,
    0x2DEB,  0x2DEC,  0x2DED,  0x2DEE,  0x2DEF,  0x2DF0,  0x2DF1,  0x2DF2,
    0x2DF3,  0x2DF4,  0x2DF5,  0x2DF6,  0x2DF7,  0x2DF8,  0x2DF9,  0x2DFA,
    0x2DFB,  0x2DFC,  0x2DFD,  0x2DFE,  0x2DFF,  0xA66F,  0xA67C,  0xA67D,
    0xA6F0,  0xA6F1,  0xA8E0,  0xA8E1,  0xA8E2,  0xA8E3,  0xA8E4,  0xA8E5,
    0xA8E6,  0xA8E7,  0xA8E8,  0xA8E9,  0xA8EA,  0xA8EB,  0xA8EC,  0xA8ED,
    0xA8EE,  0xA8EF,  0xA8F0,  0xA8F1,  0xAAB0,  0xAAB2,  0xAAB3,  0xAAB7,
    0xAAB8,  0xAABE,  0xAABF,  0xAAC1,  0xFE20,  0xFE21,  0xFE22,  0xFE23,
    0xFE24,  0xFE25,  0xFE26,  0x10A0F, 0x10A38, 0x1D185, 0x1D186, 0x1D187,
    0x1D188, 0x1D189, 0x1D1AA, 0x1D1AB, 0x1D1AC, 0x1D1AD, 0x1D242, 0x1D243,
    0x1D244,
}};

// The Unicode "image placeholder" code point (Plane 16 PUA). A cell whose
// grapheme is this code point + a row diacritic + a column diacritic is
// replaced by the terminal with the matching tile of the referenced image.
constexpr uint32_t kPlaceholder = 0x10EEEE;

// Maximum number of bytes of base64 payload per APC chunk (protocol limit).
constexpr size_t kChunkSize = 4096;

std::string Utf8Encode(uint32_t cp) {
  std::string out;
  if (cp <= 0x7F) {
    out += static_cast<char>(cp);
  } else if (cp <= 0x7FF) {
    out += static_cast<char>(0xC0 | (cp >> 6));
    out += static_cast<char>(0x80 | (cp & 0x3F));
  } else if (cp <= 0xFFFF) {
    out += static_cast<char>(0xE0 | (cp >> 12));
    out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
    out += static_cast<char>(0x80 | (cp & 0x3F));
  } else {
    out += static_cast<char>(0xF0 | (cp >> 18));
    out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
    out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
    out += static_cast<char>(0x80 | (cp & 0x3F));
  }
  return out;
}

std::string Base64(const std::vector<uint8_t>& data) {
  static const char* kTable =
      "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  std::string out;
  out.reserve((data.size() + 2) / 3 * 4);
  size_t i = 0;
  for (; i + 3 <= data.size(); i += 3) {
    const uint32_t n = (uint32_t(data[i]) << 16) | (uint32_t(data[i + 1]) << 8) |
                       uint32_t(data[i + 2]);
    out += kTable[(n >> 18) & 0x3F];
    out += kTable[(n >> 12) & 0x3F];
    out += kTable[(n >> 6) & 0x3F];
    out += kTable[n & 0x3F];
  }
  const size_t rest = data.size() - i;
  if (rest == 1) {
    const uint32_t n = uint32_t(data[i]) << 16;
    out += kTable[(n >> 18) & 0x3F];
    out += kTable[(n >> 12) & 0x3F];
    out += "==";
  } else if (rest == 2) {
    const uint32_t n = (uint32_t(data[i]) << 16) | (uint32_t(data[i + 1]) << 8);
    out += kTable[(n >> 18) & 0x3F];
    out += kTable[(n >> 12) & 0x3F];
    out += kTable[(n >> 6) & 0x3F];
    out += "=";
  }
  return out;
}

// True only when our output actually passes through tmux, which intercepts the
// stream and drops graphics APC escapes unless they are wrapped in its
// passthrough sequence (with `set -g allow-passthrough on`).
//
// Both signals are required, because either one alone gives false positives:
//   * $TMUX leaks into child processes whose output does NOT go through tmux -
//     e.g. a kitty window launched from inside a tmux pane inherits $TMUX, yet
//     its bytes go straight to kitty. Wrapping there sends a raw
//     `ESC P tmux ; ...` to kitty, which rejects it as an unknown DCS.
//   * $TERM=tmux-256color can be set with no multiplexer at all.
// Genuine tmux sets BOTH $TMUX and its own $TERM (tmux*/screen*); the leak case
// keeps kitty's $TERM (xterm-kitty), so requiring both rules it out.
bool InsideTmux() {
  const char* tmux = std::getenv("TMUX");
  if (tmux == nullptr || tmux[0] == '\0') {
    return false;
  }
  const char* term = std::getenv("TERM");
  if (term == nullptr) {
    return false;
  }
  const std::string t(term);
  return t.rfind("tmux", 0) == 0 || t.rfind("screen", 0) == 0;
}

// Wrap one escape sequence in tmux's DCS passthrough: ESC P tmux ; <payload> ST,
// where every ESC inside the payload is doubled. Only the graphics APC escapes
// need this; the Unicode-placeholder *cells* are plain text and must NOT be
// wrapped (tmux has to render them into its own grid).
std::string WrapPassthrough(const std::string& seq) {
  std::string doubled;
  doubled.reserve(seq.size() + 16);
  for (const char c : seq) {
    doubled += c;
    if (c == '\033') {
      doubled += '\033';
    }
  }
  return "\033Ptmux;" + doubled + "\033\\";
}

// Monotonic counter for unique shared-memory object names.
std::atomic<uint64_t> g_shm_seq{0};  // NOLINT

// Fast path for large/animated images: write `data` to a fresh POSIX shared
// memory object and return its name (to be sent with t=s). The terminal reads
// the pixels directly and unlinks the object afterwards, so only the short name
// travels through the escape stream instead of the whole base64 payload.
// Returns "" when shm is unavailable, disabled, or fails (caller falls back to
// direct base64 transmission). Gated on a positive kitty-graphics probe so we
// don't leak shm objects in terminals that will never read them.
std::string TryWriteShm(const std::vector<uint8_t>& data) {
#if defined(FTXUI_KITTY_HAS_SHM)
  if (data.empty() || std::getenv("FTXUI_KITTY_NO_SHM") != nullptr ||
      !TerminalSupportsKittyGraphics()) {
    return {};
  }
  const std::string name = "/ftxk-" +
                           std::to_string(static_cast<long>(::getpid())) + "-" +
                           std::to_string(g_shm_seq.fetch_add(1));
  const int fd = shm_open(name.c_str(), O_CREAT | O_RDWR | O_EXCL, 0600);
  if (fd < 0) {
    return {};
  }
  bool ok = ftruncate(fd, static_cast<off_t>(data.size())) == 0;
  if (ok) {
    void* addr =
        mmap(nullptr, data.size(), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (addr == MAP_FAILED) {  // NOLINT
      ok = false;
    } else {
      std::memcpy(addr, data.data(), data.size());
      munmap(addr, data.size());
    }
  }
  close(fd);
  if (!ok) {
    shm_unlink(name.c_str());
    return {};
  }
  return name;  // ownership passes to the terminal, which unlinks after reading
#else
  (void)data;
  return {};
#endif
}

// Build the APC escape(s) that transmit `image` to the terminal and create a
// virtual placement (U=1) divided into `cols` x `rows` cells. q=2 silences the
// terminal's acknowledgements so they don't reach FTXUI's input parser. The
// returned bytes are queued into the Screen and flushed with the frame, rather
// than written to stdout out-of-band. Uses shared memory when possible (a tiny
// escape), otherwise falls back to chunked direct base64.
std::string BuildTransmit(const KittyImage& image,
                          int cols,
                          int rows,
                          bool virtual_placement) {
  // virtual_placement=true: transmit + create a virtual placement (a=T,U=1) for
  //   the Unicode-placeholder method, sized c x r cells.
  // virtual_placement=false: transmit only (a=t), store by id; the caller places
  //   it separately (overlay method).
  std::string keys = virtual_placement ? "a=T,U=1,q=2" : "a=t,q=2";
  keys += ",i=" + std::to_string(image.id);
  keys += ",f=" + std::to_string(static_cast<int>(image.format));
  if (image.format != KittyFormat::PNG) {
    keys += ",s=" + std::to_string(image.width_px);
    keys += ",v=" + std::to_string(image.height_px);
  }
  if (virtual_placement) {
    keys += ",c=" + std::to_string(cols);
    keys += ",r=" + std::to_string(rows);
  }

  const bool tmux = InsideTmux();
  const auto emit = [&](const std::string& cmd) {
    return tmux ? WrapPassthrough(cmd) : cmd;
  };

  // Fast path: hand the pixels off via shared memory; only the (short) object
  // name is base64-encoded into the escape. Avoids base64-ing the whole buffer
  // every frame for live/animated images.
  const std::string shm_name = TryWriteShm(image.bytes);
  if (!shm_name.empty()) {
    keys += ",t=s,S=" + std::to_string(image.bytes.size());
    const std::vector<uint8_t> name_bytes(shm_name.begin(), shm_name.end());
    return emit("\033_G" + keys + ";" + Base64(name_bytes) + "\033\\");
  }

  // Fallback: transmit the pixels directly as chunked base64.
  const std::string payload = Base64(image.bytes);
  std::string out;
  if (payload.size() <= kChunkSize) {
    out += emit("\033_G" + keys + ";" + payload + "\033\\");
  } else {
    size_t pos = 0;
    bool first = true;
    while (pos < payload.size()) {
      const size_t n = std::min(kChunkSize, payload.size() - pos);
      const bool last = (pos + n >= payload.size());
      std::string cmd = "\033_G";
      cmd += first ? (keys + ",m=" + (last ? "0" : "1"))
                   : (std::string("m=") + (last ? "0" : "1"));
      cmd += ";" + payload.substr(pos, n) + "\033\\";
      out += emit(cmd);
      pos += n;
      first = false;
    }
  }
  return out;
}

// Process-wide transmission bookkeeping. The terminal stores images globally by
// id, so the dedup state must outlive any single Screen (which FTXUI recreates
// on resize).
std::mutex g_mutex;
std::map<uint32_t, uint64_t> g_transmitted;  // id -> last transmitted revision
std::vector<uint32_t> g_all_ids;             // every id we created
uint32_t g_next_id = 1;

void EnsureTransmitted(KittyImage& image,
                       int cols,
                       int rows,
                       Screen& screen,
                       bool virtual_placement) {
  const std::lock_guard<std::mutex> lock(g_mutex);
  if (image.id == 0) {
    image.id = g_next_id++;
  }
  const auto it = g_transmitted.find(image.id);
  if (it == g_transmitted.end()) {
    screen.AddGraphicsCommand(BuildTransmit(image, cols, rows, virtual_placement));
    g_transmitted.emplace(image.id, image.revision);
    g_all_ids.push_back(image.id);
    // Register a teardown cleanup so this image is deleted while the alternate
    // screen is still active; otherwise it lingers over the main screen on exit.
    const std::string del =
        "\033_Ga=d,d=I,i=" + std::to_string(image.id) + ",q=2\033\\";
    screen.AddGraphicsCleanup(InsideTmux() ? WrapPassthrough(del) : del);
  } else if (it->second != image.revision) {
    screen.AddGraphicsCommand(BuildTransmit(image, cols, rows, virtual_placement));
    it->second = image.revision;
  }
}

class KittyImageNode : public Node {
 public:
  explicit KittyImageNode(std::shared_ptr<KittyImage> image)
      : image_(std::move(image)) {}

  void ComputeRequirement() override {
    const Dimensions cell = KittyCellPixelSize();
    const int cell_w = cell.dimx > 0 ? cell.dimx : 10;  // sane fallback
    const int cell_h = cell.dimy > 0 ? cell.dimy : 20;

    const int w = image_ ? image_->width_px : 0;
    const int h = image_ ? image_->height_px : 0;
    cols_ = std::clamp((w + cell_w - 1) / cell_w, 1, kMaxCells);
    rows_ = std::clamp((h + cell_h - 1) / cell_h, 1, kMaxCells);

    requirement_.min_x = cols_;
    requirement_.min_y = rows_;
  }

  void Render(Screen& screen) override {
    if (!image_ || image_->bytes.empty()) {
      return;
    }

    // 1. Queue the pixels for transmission with this frame (once / on change).
    EnsureTransmitted(*image_, cols_, rows_, screen, /*virtual_placement=*/true);

    // 2. Fill the assigned cells with Unicode placeholders. Each cell encodes
    //    its (row, column) inside the image grid via two combining marks, and
    //    the image id via the foreground color (low 24 bits).
    const std::string placeholder = Utf8Encode(kPlaceholder);
    const uint32_t id = image_->id;
    const Color fg = Color::RGB(static_cast<uint8_t>((id >> 16) & 0xFF),
                                static_cast<uint8_t>((id >> 8) & 0xFF),
                                static_cast<uint8_t>(id & 0xFF));

    for (int y = box_.y_min; y <= box_.y_max; ++y) {
      const int row = y - box_.y_min;
      if (row >= rows_) {
        break;
      }
      for (int x = box_.x_min; x <= box_.x_max; ++x) {
        const int col = x - box_.x_min;
        if (col >= cols_) {
          break;
        }
        Cell& cell = screen.PixelAt(x, y);  // auto-clipped to the stencil
        cell = Cell{};
        cell.character = placeholder +
                         Utf8Encode(kRowColumnDiacritics[row]) +
                         Utf8Encode(kRowColumnDiacritics[col]);
        cell.foreground_color = fg;
      }
    }
  }

 private:
  static constexpr int kMaxCells =
      static_cast<int>(kRowColumnDiacritics.size());

  std::shared_ptr<KittyImage> image_;
  int cols_ = 1;
  int rows_ = 1;
};

// Draws the image over the text via an absolute-positioned z-index placement.
// Does not write any cells, so the text underneath stays intact and shows
// through transparent / semi-transparent pixels.
class KittyOverlayNode : public Node {
 public:
  KittyOverlayNode(std::shared_ptr<KittyImage> image, int z)
      : image_(std::move(image)), z_(z) {}

  // Float over siblings: impose no size, take whatever box the layout gives
  // (e.g. the full box of a surrounding dbox).
  void ComputeRequirement() override {
    requirement_.min_x = 0;
    requirement_.min_y = 0;
  }

  void Render(Screen& screen) override {
    if (!image_ || image_->bytes.empty()) {
      return;
    }
    const int w_cells = box_.x_max - box_.x_min + 1;
    const int h_cells = box_.y_max - box_.y_min + 1;
    if (w_cells <= 0 || h_cells <= 0) {
      return;
    }

    // Transmit the pixels once (store only); the placement is separate.
    EnsureTransmitted(*image_, 0, 0, screen, /*virtual_placement=*/false);

    // Re-place every frame so the overlay tracks layout/resize. Absolute cell
    // coordinates assume the frame's top-left is the terminal origin (fullscreen
    // / alternate screen). The cursor moves are plain escapes (tmux-safe); only
    // the graphics APC parts get wrapped for tmux passthrough.
    const int row = box_.y_min + 1;  // CSI is 1-based.
    const int col = box_.x_min + 1;
    const std::string id = std::to_string(image_->id);
    const bool tmux = InsideTmux();
    const auto g = [&](const std::string& cmd) {
      return tmux ? WrapPassthrough(cmd) : cmd;
    };

    std::string out;
    out += "\033[" + std::to_string(row) + ";" + std::to_string(col) + "H";
    // Drop the previous placement (lowercase d=i keeps the image data) ...
    out += g("\033_Ga=d,d=i,i=" + id + ",q=2\033\\");
    // ... and place it again at the current box, scaled to fill it, above text.
    out += g("\033_Ga=p,i=" + id +              //
             ",z=" + std::to_string(z_) +       //
             ",c=" + std::to_string(w_cells) +  //
             ",r=" + std::to_string(h_cells) +  //
             ",C=1,q=2\033\\");                 // C=1: don't move the cursor.
    screen.AddGraphicsOverlay(out);
  }

 private:
  std::shared_ptr<KittyImage> image_;
  int z_;
};

}  // namespace

std::shared_ptr<KittyImage> MakeKittyRGBA(int width,
                                          int height,
                                          std::vector<uint8_t> rgba) {
  auto image = std::make_shared<KittyImage>();
  image->width_px = width;
  image->height_px = height;
  image->format = KittyFormat::RGBA;
  image->bytes = std::move(rgba);
  return image;
}

Element kittyImage(std::shared_ptr<KittyImage> image) {
  return std::make_shared<KittyImageNode>(std::move(image));
}

Element kittyOverlay(std::shared_ptr<KittyImage> image, int z) {
  return std::make_shared<KittyOverlayNode>(std::move(image), z);
}

bool TerminalSupportsKittyGraphics() {
  const auto has = [](const char* var, const char* needle) {
    const char* value = std::getenv(var);
    return value != nullptr && std::string(value).find(needle) != std::string::npos;
  };
  if (std::getenv("KITTY_WINDOW_ID") != nullptr) {
    return true;
  }
  if (std::getenv("GHOSTTY_RESOURCES_DIR") != nullptr) {
    return true;
  }
  if (has("TERM", "kitty") || has("TERM", "ghostty") || has("TERM", "wezterm")) {
    return true;
  }
  if (has("TERM_PROGRAM", "ghostty") || has("TERM_PROGRAM", "WezTerm")) {
    return true;
  }
  return false;
}

Dimensions KittyCellPixelSize() {
#if defined(FTXUI_KITTY_HAS_WINSIZE)
  winsize w{};
  if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == 0 &&  // NOLINT
      w.ws_col > 0 && w.ws_row > 0 && w.ws_xpixel > 0 && w.ws_ypixel > 0) {
    return Dimensions{int(w.ws_xpixel) / int(w.ws_col),
                      int(w.ws_ypixel) / int(w.ws_row)};
  }
#endif
  return Dimensions{0, 0};
}

void KittyDeleteAllImages() {
  const std::lock_guard<std::mutex> lock(g_mutex);
  const bool tmux = InsideTmux();
  std::string out;
  for (const uint32_t id : g_all_ids) {
    // a=d (delete), d=I (by image id, including its placements).
    const std::string cmd = "\033_Ga=d,d=I,i=" + std::to_string(id) + ",q=2\033\\";
    out += tmux ? WrapPassthrough(cmd) : cmd;
  }
  if (!out.empty()) {
    std::cout << out << std::flush;
  }
  g_transmitted.clear();
  g_all_ids.clear();
}

}  // namespace ftxui
