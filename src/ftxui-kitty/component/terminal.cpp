// Copyright 2026 Arthur Sonzogni. All rights reserved.
// Use of this source code is governed by the MIT license that can be found in
// the LICENSE file.
#include "ftxui-kitty/component/terminal.hpp"

#include <algorithm>  // for min, max
#include <atomic>     // for atomic
#include <cstdint>    // for uint8_t, uint32_t
#include <cstdio>   // for fopen, fwrite (debug)
#include <cstdlib>  // for getenv (debug)
#include <deque>    // for deque (scrollback)
#include <memory>   // for make_shared, shared_ptr
#include <mutex>    // for mutex, lock_guard
#include <string>   // for string
#include <thread>   // for thread
#include <utility>  // for move
#include <vector>   // for vector

#include <vterm.h>

#include <cerrno>       // for errno, EAGAIN, EINTR
#include <csignal>      // for kill, SIGHUP
#include <fcntl.h>      // for fcntl, O_NONBLOCK
#include <poll.h>       // for poll, pollfd
#include <pty.h>        // for forkpty
#include <sys/ioctl.h>  // for ioctl, TIOCSWINSZ, winsize
#include <sys/wait.h>   // for waitpid, WNOHANG
#include <unistd.h>     // for read, write, close, setenv, execvp, _exit

#include "ftxui-kitty/component/app.hpp"             // for App
#include "ftxui-kitty/component/component.hpp"       // for Make
#include "ftxui-kitty/component/component_base.hpp"  // for ComponentBase
#include "ftxui-kitty/component/event.hpp"           // for Event
#include "ftxui-kitty/component/mouse.hpp"           // for Mouse
#include "ftxui-kitty/dom/node.hpp"                  // for Node
#include "ftxui-kitty/screen/box.hpp"                // for Box
#include "ftxui-kitty/screen/color.hpp"              // for Color
#include "ftxui-kitty/screen/screen.hpp"             // for Cell, Screen

namespace ftxui {
namespace {

// A distinctive event posted from the reader thread to wake the UI loop when
// the child produced output (or exited). It must never be forwarded to the PTY.
const std::string kWake = std::string("\x01ftxui-kitty-term-wake\x01", 23);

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

// Debug helper: when $FTXUI_TERM_DEBUG is set, append raw bytes to `path`.
void DebugDump(const char* path, const char* data, size_t len) {
  if (std::getenv("FTXUI_TERM_DEBUG") == nullptr) {
    return;
  }
  std::FILE* file = std::fopen(path, "ab");
  if (file != nullptr) {
    std::fwrite(data, 1, len, file);
    std::fclose(file);
  }
}

class TerminalComponent;

// Copies the emulator's cell grid into the FTXUI screen at the element's box,
// and feeds the box size back to the PTY/emulator.
class TerminalNode : public Node {
 public:
  explicit TerminalNode(TerminalComponent* owner) : owner_(owner) {}
  void ComputeRequirement() override;
  void SetBox(Box box) override;
  void Render(Screen& screen) override;

 private:
  TerminalComponent* owner_;
};

class TerminalComponent : public ComponentBase {
 public:
  explicit TerminalComponent(TerminalOptions options)
      : options_(std::move(options)) {
    Start();
  }

  ~TerminalComponent() override { Stop(); }

  TerminalComponent(const TerminalComponent&) = delete;
  TerminalComponent& operator=(const TerminalComponent&) = delete;

  Element OnRender() override {
    FeedPending();  // hand bytes read by the reader thread to libvterm
    return std::make_shared<TerminalNode>(this);
  }

  bool Focusable() const override { return true; }

  bool OnEvent(Event event) override {
    if (event.input() == kWake) {  // internal wake; never forward
      if (dead_.load() && !exit_reported_) {
        exit_reported_ = true;
        if (options_.on_exit) {
          options_.on_exit();
        }
      }
      return true;
    }
    if (master_ < 0 || dead_.load() || vt_ == nullptr) {
      return false;
    }
    if (event.is_mouse()) {
      return OnMouse(event);
    }
    if (HandleScrollbackKeys(event)) {
      return true;
    }

    // Named keys go through libvterm's keyboard layer, which encodes them
    // according to the modes the child requested (e.g. htop enables DECCKM
    // application cursor keys, where arrows must be sent as ESC O A, not the
    // raw ESC [ A that FTXUI's event carries).
    if (OnNamedKey(event)) {
      return true;
    }

    if (event.is_character()) {
      // Feed each codepoint of the grapheme; vterm handles the encoding.
      const std::string& utf8 = event.input();
      size_t i = 0;
      while (i < utf8.size()) {
        uint32_t cp = 0;
        const unsigned char b = utf8[i];
        int extra = 0;
        if (b < 0x80) {
          cp = b;
        } else if ((b & 0xE0) == 0xC0) {
          cp = b & 0x1F;
          extra = 1;
        } else if ((b & 0xF0) == 0xE0) {
          cp = b & 0x0F;
          extra = 2;
        } else {
          cp = b & 0x07;
          extra = 3;
        }
        ++i;
        for (int k = 0; k < extra && i < utf8.size(); ++k, ++i) {
          cp = (cp << 6) | (utf8[i] & 0x3F);
        }
        vterm_keyboard_unichar(vt_, cp, VTERM_MOD_NONE);
      }
      return true;
    }

    // Never forward the outer terminal's replies to FTXUI's own startup
    // queries (cursor shape via DECRQSS, name/version, capabilities, cursor
    // position). They are protocol dialogue, not user input; e.g. the DCS
    // cursor-shape reply contains a literal 'q' byte that ncurses apps (htop)
    // deliver as a quit keypress.
    if (event.is_cursor_position() || event.is_cursor_shape() ||
        event.IsTerminalNameVersion() || event.IsTerminalEmulator() ||
        event.IsTerminalCapabilities()) {
      return false;
    }
    const std::string& bytes = event.input();
    if (bytes.empty()) {
      return false;
    }
    // Same reasoning for any reply FTXUI did not recognize and surfaced as a
    // raw Special event: keyboards never produce DCS (ESC P) or OSC (ESC ]).
    if (bytes.size() >= 2 && bytes[0] == '\x1b' &&
        (bytes[1] == 'P' || bytes[1] == ']')) {
      return false;
    }
    // Fallback for everything else (control bytes like Ctrl+X, unmapped
    // specials): raw passthrough.
    DebugDump("/tmp/ftxui-term-onevent.log", bytes.data(), bytes.size());
    WriteMaster(bytes.data(), bytes.size());
    return true;
  }

  // Clamp-adjust the scrollback view position.
  void ScrollBy(int delta) {
    scroll_offset_ = std::max(
        0, std::min(scroll_offset_ + delta,
                    static_cast<int>(scrollback_.size())));
  }

  // Scrollback keyboard control (tmux-like): Shift+PageUp/PageDown enter and
  // page through the view; inside the view PageUp/PageDown/arrows navigate,
  // Escape returns to the live screen, and any other key returns to the live
  // screen and is forwarded to the child. Returns true when consumed.
  bool HandleScrollbackKeys(const Event& event) {
    if (altscreen_) {
      return false;  // no scrollback on the alternate screen (htop & co)
    }
    const int page = rows_ > 2 ? rows_ - 1 : 1;
    const std::string& in = event.input();
    if (in == "\x1b[5;2~") {  // Shift+PageUp
      ScrollBy(page);
      return true;
    }
    if (in == "\x1b[6;2~") {  // Shift+PageDown
      ScrollBy(-page);
      return true;
    }
    if (scroll_offset_ == 0) {
      return false;
    }
    if (event == Event::PageUp) {
      ScrollBy(page);
      return true;
    }
    if (event == Event::PageDown) {
      ScrollBy(-page);
      return true;
    }
    if (event == Event::ArrowUp) {
      ScrollBy(1);
      return true;
    }
    if (event == Event::ArrowDown) {
      ScrollBy(-1);
      return true;
    }
    if (event == Event::Escape) {
      scroll_offset_ = 0;
      return true;
    }
    scroll_offset_ = 0;  // any other key: jump back to live, then forward it
    return false;
  }

  // Map FTXUI's named key events onto vterm's semantic keyboard API. Returns
  // false when `event` is not a named key.
  bool OnNamedKey(const Event& event) {
    struct Mapping {
      const Event& event;
      VTermKey key;
      VTermModifier mod;
    };
    static const Mapping kMap[] = {
        {Event::ArrowUp, VTERM_KEY_UP, VTERM_MOD_NONE},
        {Event::ArrowDown, VTERM_KEY_DOWN, VTERM_MOD_NONE},
        {Event::ArrowLeft, VTERM_KEY_LEFT, VTERM_MOD_NONE},
        {Event::ArrowRight, VTERM_KEY_RIGHT, VTERM_MOD_NONE},
        {Event::ArrowUpCtrl, VTERM_KEY_UP, VTERM_MOD_CTRL},
        {Event::ArrowDownCtrl, VTERM_KEY_DOWN, VTERM_MOD_CTRL},
        {Event::ArrowLeftCtrl, VTERM_KEY_LEFT, VTERM_MOD_CTRL},
        {Event::ArrowRightCtrl, VTERM_KEY_RIGHT, VTERM_MOD_CTRL},
        {Event::Return, VTERM_KEY_ENTER, VTERM_MOD_NONE},
        {Event::Tab, VTERM_KEY_TAB, VTERM_MOD_NONE},
        {Event::TabReverse, VTERM_KEY_TAB, VTERM_MOD_SHIFT},
        {Event::Backspace, VTERM_KEY_BACKSPACE, VTERM_MOD_NONE},
        {Event::Escape, VTERM_KEY_ESCAPE, VTERM_MOD_NONE},
        {Event::Insert, VTERM_KEY_INS, VTERM_MOD_NONE},
        {Event::Delete, VTERM_KEY_DEL, VTERM_MOD_NONE},
        {Event::Home, VTERM_KEY_HOME, VTERM_MOD_NONE},
        {Event::End, VTERM_KEY_END, VTERM_MOD_NONE},
        {Event::PageUp, VTERM_KEY_PAGEUP, VTERM_MOD_NONE},
        {Event::PageDown, VTERM_KEY_PAGEDOWN, VTERM_MOD_NONE},
    };
    for (const Mapping& m : kMap) {
      if (event == m.event) {
        vterm_keyboard_key(vt_, m.key, m.mod);
        return true;
      }
    }
    static const Event* kFunction[] = {
        &Event::F1, &Event::F2,  &Event::F3,  &Event::F4,
        &Event::F5, &Event::F6,  &Event::F7,  &Event::F8,
        &Event::F9, &Event::F10, &Event::F11, &Event::F12,
    };
    for (int n = 0; n < 12; ++n) {
      if (event == *kFunction[n]) {
        vterm_keyboard_key(
            vt_, static_cast<VTermKey>(VTERM_KEY_FUNCTION_0 + n + 1),
            VTERM_MOD_NONE);
        return true;
      }
    }
    return false;
  }

  // Forward a mouse event through vterm, which encodes it in whatever mouse
  // protocol the child enabled (silently dropped when the child doesn't track
  // the mouse). Coordinates are translated to the widget's cell grid.
  bool OnMouse(Event& event) {
    const Mouse& m = event.mouse();
    if (std::getenv("FTXUI_TERM_DEBUG") != nullptr) {
      const std::string line = "btn=" + std::to_string(int(m.button)) +
                               " motion=" + std::to_string(int(m.motion)) +
                               " x=" + std::to_string(m.x) +
                               " y=" + std::to_string(m.y) + " contain=" +
                               (last_box_.Contain(m.x, m.y) ? "y" : "n") + "\n";
      DebugDump("/tmp/ftxui-term-mouse.log", line.data(), line.size());
    }
    if (!last_box_.Contain(m.x, m.y)) {
      return false;
    }
    if (m.button != Mouse::None && m.motion == Mouse::Pressed) {
      TakeFocus();
    }

    // Wheel routing: when the child does not track the mouse (plain shell),
    // the wheel drives our scrollback view instead of being forwarded.
    if (!altscreen_ && mouse_mode_ == 0 && m.motion == Mouse::Pressed) {
      if (m.button == Mouse::WheelUp) {
        ScrollBy(3);
        return true;
      }
      if (m.button == Mouse::WheelDown) {
        ScrollBy(-3);
        return true;
      }
    }

    int mod = VTERM_MOD_NONE;
    if (m.shift) {
      mod |= VTERM_MOD_SHIFT;
    }
    if (m.control) {
      mod |= VTERM_MOD_CTRL;
    }
    if (m.meta) {
      mod |= VTERM_MOD_ALT;
    }
    const auto vmod = static_cast<VTermModifier>(mod);

    const int row = m.y - last_box_.y_min;
    const int col = m.x - last_box_.x_min;
    vterm_mouse_move(vt_, row, col, vmod);

    // vterm buttons: 1=left 2=middle 3=right, 4/5=wheel up/down, 6/7=wheel
    // left/right (encoded as wheel by vterm).
    int button = 0;
    switch (m.button) {
      case Mouse::Left:
        button = 1;
        break;
      case Mouse::Middle:
        button = 2;
        break;
      case Mouse::Right:
        button = 3;
        break;
      case Mouse::WheelUp:
        button = 4;
        break;
      case Mouse::WheelDown:
        button = 5;
        break;
      case Mouse::WheelLeft:
        button = 6;
        break;
      case Mouse::WheelRight:
        button = 7;
        break;
      case Mouse::None:
        return true;  // pure motion, already reported via vterm_mouse_move
    }
    if (m.motion == Mouse::Pressed) {
      vterm_mouse_button(vt_, button, true, vmod);
    } else if (m.motion == Mouse::Released) {
      vterm_mouse_button(vt_, button, false, vmod);
    }
    return true;
  }

  // Remember the element's box so mouse coordinates can be made widget-local.
  void SetLastBox(const Box& box) { last_box_ = box; }

  // --- Used by TerminalNode -------------------------------------------------

  int rows() const { return rows_; }
  int cols() const { return cols_; }

  // Resize the PTY + emulator to fit the element's box (rows x cols cells).
  void Resize(int rows, int cols) {
    rows = rows < 1 ? 1 : rows;
    cols = cols < 1 ? 1 : cols;
    if (rows == rows_ && cols == cols_) {
      return;
    }
    rows_ = rows;
    cols_ = cols;
    if (vt_ != nullptr) {
      vterm_set_size(vt_, rows_, cols_);
    }
    if (master_ >= 0) {
      winsize ws{};
      ws.ws_row = static_cast<unsigned short>(rows_);
      ws.ws_col = static_cast<unsigned short>(cols_);
      ioctl(master_, TIOCSWINSZ, &ws);  // also sends SIGWINCH to the child
    }
  }

  // Convert one emulator cell into an FTXUI cell.
  void ConvertCell(const VTermScreenCell& cell, Cell& px) {
    std::string glyph;
    for (int i = 0; i < VTERM_MAX_CHARS_PER_CELL && cell.chars[i] != 0; ++i) {
      glyph += Utf8Encode(cell.chars[i]);
    }
    px.character = glyph.empty() ? " " : glyph;

    VTermColor fg = cell.fg;
    VTermColor bg = cell.bg;
    vterm_screen_convert_color_to_rgb(vts_, &fg);
    vterm_screen_convert_color_to_rgb(vts_, &bg);
    px.foreground_color = Color::RGB(fg.rgb.red, fg.rgb.green, fg.rgb.blue);
    px.background_color = Color::RGB(bg.rgb.red, bg.rgb.green, bg.rgb.blue);

    px.bold = cell.attrs.bold != 0;
    px.italic = cell.attrs.italic != 0;
    px.underlined = cell.attrs.underline != 0;
    px.blink = cell.attrs.blink != 0;
    px.strikethrough = cell.attrs.strike != 0;
    px.inverted = cell.attrs.reverse != 0;
  }

  // Draw the emulator grid into `screen` within `box`. When scrolled back,
  // the top `offset` rows come from the scrollback buffer and the rest from
  // the upper part of the live screen (like tmux's copy mode view).
  void DrawInto(Screen& screen, const Box& box) {
    if (vts_ == nullptr) {
      return;
    }
    scroll_offset_ = std::min(scroll_offset_,
                              static_cast<int>(scrollback_.size()));
    const int offset = altscreen_ ? 0 : scroll_offset_;

    for (int r = 0; r < rows_; ++r) {
      const int y = box.y_min + r;
      if (y > box.y_max) {
        break;
      }
      const std::vector<VTermScreenCell>* sb_line = nullptr;
      if (r < offset) {
        sb_line = &scrollback_[scrollback_.size() - offset + r];
      }
      for (int c = 0; c < cols_; ++c) {
        const int x = box.x_min + c;
        if (x > box.x_max) {
          break;
        }
        Cell& px = screen.PixelAt(x, y);
        px = Cell{};

        VTermScreenCell cell{};
        if (sb_line != nullptr) {
          if (static_cast<size_t>(c) < sb_line->size()) {
            cell = (*sb_line)[c];
          }
        } else {
          const VTermPos pos{r - offset, c};
          vterm_screen_get_cell(vts_, pos, &cell);
        }
        ConvertCell(cell, px);

        if (offset == 0 && cursor_visible_ && r == cursor_row_ &&
            c == cursor_col_) {
          px.inverted = !px.inverted;  // draw the child's cursor
        }
      }
    }

    // Scrollback indicator in the top-right corner.
    if (offset > 0) {
      const std::string label = " ^" + std::to_string(offset) + " ";
      const int x0 = box.x_min + cols_ - static_cast<int>(label.size());
      for (size_t i = 0; i < label.size(); ++i) {
        Cell& px = screen.PixelAt(x0 + static_cast<int>(i), box.y_min);
        px = Cell{};
        px.character = label[i];
        px.inverted = true;
        px.bold = true;
      }
    }
  }

 private:
  void Start() {
    winsize ws{};
    ws.ws_row = static_cast<unsigned short>(rows_);
    ws.ws_col = static_cast<unsigned short>(cols_);

    const pid_t pid = forkpty(&master_, nullptr, nullptr, &ws);
    if (pid < 0) {
      master_ = -1;
      dead_.store(true);
      return;
    }
    if (pid == 0) {
      // Child: become `command` inside the PTY.
      setenv("TERM", options_.term.c_str(), 1);
      std::vector<std::string> args = options_.command;  // mutable copies
      std::vector<char*> argv;
      argv.reserve(args.size() + 1);
      for (std::string& arg : args) {
        argv.push_back(arg.data());
      }
      argv.push_back(nullptr);
      execvp(argv[0], argv.data());
      _exit(127);  // exec failed
    }

    // Parent.
    pid_ = pid;
    fcntl(master_, F_SETFL, O_NONBLOCK);

    vt_ = vterm_new(rows_, cols_);
    vterm_set_utf8(vt_, 1);
    vts_ = vterm_obtain_screen(vt_);
    vterm_screen_set_callbacks(vts_, &kCallbacks, this);
    vterm_output_set_callback(vt_, &OutputCallback, this);
    // Separate primary/alternate buffers (htop & co use \e[?1049h); keeps the
    // alt screen from polluting the primary screen's scrollback.
    vterm_screen_enable_altscreen(vts_, 1);
    vterm_screen_reset(vts_, 1);

    VTermColor fg;
    VTermColor bg;
    vterm_color_rgb(&fg, 0xCC, 0xCC, 0xCC);
    vterm_color_rgb(&bg, 0x00, 0x00, 0x00);
    vterm_screen_set_default_colors(vts_, &fg, &bg);

    reader_ = std::thread([this] { ReaderLoop(); });
  }

  void Stop() {
    running_.store(false);
    if (reader_.joinable()) {
      reader_.join();
    }
    if (pid_ > 0) {
      kill(pid_, SIGHUP);
      waitpid(pid_, nullptr, 0);
      pid_ = -1;
    }
    if (master_ >= 0) {
      close(master_);
      master_ = -1;
    }
    if (vt_ != nullptr) {
      vterm_free(vt_);
      vt_ = nullptr;
      vts_ = nullptr;
    }
  }

  // Reader thread: block on the PTY (via poll so we can observe `running_`),
  // stash bytes for the UI thread, and wake the loop.
  void ReaderLoop() {
    std::array<char, 8192> buf{};
    while (running_.load()) {
      pollfd pfd{};
      pfd.fd = master_;
      pfd.events = POLLIN;
      const int ready = poll(&pfd, 1, 100);  // 100ms: re-check running_
      if (ready <= 0) {
        continue;
      }
      const ssize_t n = read(master_, buf.data(), buf.size());
      if (n > 0) {
        {
          const std::lock_guard<std::mutex> lock(mutex_);
          pending_.append(buf.data(), static_cast<size_t>(n));
        }
        Wake();
      } else if (n == 0 || (errno != EAGAIN && errno != EINTR)) {
        dead_.store(true);
        Wake();
        break;
      }
    }
  }

  static void Wake() {
    if (App* screen = App::Active()) {
      screen->PostEvent(Event::Special(kWake));
    }
  }

  void FeedPending() {
    std::string bytes;
    {
      const std::lock_guard<std::mutex> lock(mutex_);
      bytes.swap(pending_);
    }
    if (!bytes.empty() && vt_ != nullptr) {
      DebugDump("/tmp/ftxui-term-from-child.log", bytes.data(), bytes.size());
      vterm_input_write(vt_, bytes.data(), bytes.size());
    }
  }

  void WriteMaster(const char* data, size_t len) {
    DebugDump("/tmp/ftxui-term-to-child.log", data, len);
    size_t off = 0;
    while (off < len) {
      const ssize_t n = write(master_, data + off, len - off);
      if (n > 0) {
        off += static_cast<size_t>(n);
      } else if (n < 0 && (errno == EAGAIN || errno == EINTR)) {
        continue;
      } else {
        break;
      }
    }
  }

  static void OutputCallback(const char* s, size_t len, void* user) {
    // Emulator replies to queries the CHILD itself made (e.g. vim's DECRQSS)
    // go back to the child untouched — it asked, it can parse the answer.
    static_cast<TerminalComponent*>(user)->WriteMaster(s, len);
  }

  static int MoveCursorCallback(VTermPos pos,
                                VTermPos /*oldpos*/,
                                int visible,
                                void* user) {
    auto* self = static_cast<TerminalComponent*>(user);
    self->cursor_row_ = pos.row;
    self->cursor_col_ = pos.col;
    self->cursor_visible_ = visible != 0;
    return 1;
  }

  static int SetTermPropCallback(VTermProp prop, VTermValue* val, void* user) {
    auto* self = static_cast<TerminalComponent*>(user);
    switch (prop) {
      case VTERM_PROP_CURSORVISIBLE:
        self->cursor_visible_ = val->boolean != 0;
        break;
      case VTERM_PROP_MOUSE:
        self->mouse_mode_ = val->number;
        break;
      case VTERM_PROP_ALTSCREEN:
        self->altscreen_ = val->boolean != 0;
        self->scroll_offset_ = 0;  // no scrollback view on the alt screen
        break;
      default:
        break;
    }
    return 1;
  }

  // Scrollback: libvterm hands over lines scrolled off the top of the primary
  // screen, and asks for them back when the screen grows (resize).
  static int SbPushLine(int cols, const VTermScreenCell* cells, void* user) {
    auto* self = static_cast<TerminalComponent*>(user);
    self->scrollback_.emplace_back(cells, cells + cols);
    if (self->scrollback_.size() > kScrollbackLimit) {
      self->scrollback_.pop_front();
    }
    return 1;
  }

  static int SbPopLine(int cols, VTermScreenCell* cells, void* user) {
    auto* self = static_cast<TerminalComponent*>(user);
    if (self->scrollback_.empty()) {
      return 0;
    }
    const std::vector<VTermScreenCell>& line = self->scrollback_.back();
    for (int i = 0; i < cols; ++i) {
      if (static_cast<size_t>(i) < line.size()) {
        cells[i] = line[i];
      } else {
        cells[i] = VTermScreenCell{};
        cells[i].width = 1;
      }
    }
    self->scrollback_.pop_back();
    return 1;
  }

  static int SbClear(void* user) {
    auto* self = static_cast<TerminalComponent*>(user);
    self->scrollback_.clear();
    self->scroll_offset_ = 0;
    return 1;
  }

  static const VTermScreenCallbacks kCallbacks;

  TerminalOptions options_;
  int master_ = -1;
  pid_t pid_ = -1;
  VTerm* vt_ = nullptr;
  VTermScreen* vts_ = nullptr;
  int rows_ = 24;
  int cols_ = 80;
  int cursor_row_ = 0;
  int cursor_col_ = 0;
  bool cursor_visible_ = true;
  bool exit_reported_ = false;

  // The element's most recent box (set on layout); used to translate global
  // mouse coordinates into the child's cell grid.
  Box last_box_;

  // --- Scrollback ------------------------------------------------------------
  // Lines pushed off the top of the primary screen by libvterm (sb_pushline).
  // UI-thread only: the callbacks fire inside vterm_input_write (FeedPending).
  static constexpr size_t kScrollbackLimit = 2000;
  std::deque<std::vector<VTermScreenCell>> scrollback_;
  // How many lines back the view is scrolled. 0 = live screen.
  int scroll_offset_ = 0;
  // Child's terminal state, tracked via settermprop: mouse tracking mode
  // (0 = off; wheel scrolls our scrollback) and alternate screen (no
  // scrollback there).
  int mouse_mode_ = 0;
  bool altscreen_ = false;

  std::thread reader_;
  std::atomic<bool> running_{true};
  std::atomic<bool> dead_{false};
  std::mutex mutex_;
  std::string pending_;  // guarded by mutex_
};

const VTermScreenCallbacks TerminalComponent::kCallbacks = {
    /*damage=*/nullptr,
    /*moverect=*/nullptr,
    /*movecursor=*/&TerminalComponent::MoveCursorCallback,
    /*settermprop=*/&TerminalComponent::SetTermPropCallback,
    /*bell=*/nullptr,
    /*resize=*/nullptr,
    /*sb_pushline=*/&TerminalComponent::SbPushLine,
    /*sb_popline=*/&TerminalComponent::SbPopLine,
    /*sb_clear=*/&TerminalComponent::SbClear,
};

void TerminalNode::ComputeRequirement() {
  // Fill the box the layout gives us; default to the current PTY size.
  requirement_.min_x = owner_->cols();
  requirement_.min_y = owner_->rows();
  requirement_.flex_grow_x = 1;
  requirement_.flex_grow_y = 1;
  requirement_.flex_shrink_x = 1;
  requirement_.flex_shrink_y = 1;
}

void TerminalNode::SetBox(Box box) {
  Node::SetBox(box);
  owner_->SetLastBox(box);
  owner_->Resize(box.y_max - box.y_min + 1, box.x_max - box.x_min + 1);
}

void TerminalNode::Render(Screen& screen) {
  owner_->DrawInto(screen, box_);
}

}  // namespace

Component EmbeddedTerminal(TerminalOptions options) {
  return Make<TerminalComponent>(std::move(options));
}

Component EmbeddedTerminal(std::vector<std::string> command) {
  TerminalOptions options;
  options.command = std::move(command);
  return EmbeddedTerminal(std::move(options));
}

}  // namespace ftxui
