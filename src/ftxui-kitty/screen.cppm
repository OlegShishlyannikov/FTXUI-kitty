/// @module ftxui.screen
/// @brief Module file for FTXUI screen operations.

module;

#include <ftxui-kitty/screen/box.hpp>
#include <ftxui-kitty/screen/cell.hpp>
#include <ftxui-kitty/screen/color.hpp>
#include <ftxui-kitty/screen/color_info.hpp>
#include <ftxui-kitty/screen/deprecated.hpp>
#include <ftxui-kitty/screen/image.hpp>
#include <ftxui-kitty/screen/pixel.hpp>
#include <ftxui-kitty/screen/screen.hpp>
#include <ftxui-kitty/screen/string.hpp>
#include <ftxui-kitty/screen/surface.hpp>
#include <ftxui-kitty/screen/terminal.hpp>

export module ftxui.screen;

/**
 * @namespace ftxui
 * @brief The FTXUI ftxui:: namespace
 */
export namespace ftxui {
    using ftxui::Box;
    using ftxui::Cell;
    using ftxui::Color;
    using ftxui::ColorInfo;
    using ftxui::Dimensions;
    using ftxui::Image;
    using ftxui::Pixel;
    using ftxui::Screen;
    using ftxui::Surface;

    using ftxui::CellToGlyphIndex;
    using ftxui::GetColorInfo;
    using ftxui::ColorInfoSorted2D;
    using ftxui::Utf8ToGlyphs;
    using ftxui::string_width;
    using ftxui::to_string;
    using ftxui::to_wstring;
    using ftxui::wchar_width;
    using ftxui::wstring_width;

    /**
     * @namespace Dimension
     * @brief The FTXUI ftxui::Dimension:: namespace
     */
    namespace Dimension {
        using ftxui::Dimension::Fixed;
        using ftxui::Dimension::Full;
    }

    /**
     * @namespace Terminal
     * @brief The FTXUI ftxui::Terminal:: namespace
     */
    namespace Terminal {
        using ftxui::Terminal::Color;
        using ftxui::Terminal::Size;
        using ftxui::Terminal::SetFallbackSize;
        using ftxui::Terminal::ColorSupport;
        using ftxui::Terminal::SetColorSupport;
        using ftxui::Terminal::Quirks;
        using ftxui::Terminal::GetQuirks;
        using ftxui::Terminal::SetQuirks;
    }

    /**
     * @namespace literals
     * @brief The FTXUI ftxui::literals:: namespace
     */
    inline namespace literals {
        using ftxui::literals::operator""_rgb;
    }
}
