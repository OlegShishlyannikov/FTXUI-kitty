# Optional embedded-terminal component. OFF by default so the core libraries
# stay dependency-free; enable with -DFTXUI_BUILD_TERMINAL=ON (needs libvterm).
option(FTXUI_BUILD_TERMINAL
  "Build the embedded terminal component (requires libvterm)" OFF)

if (NOT FTXUI_BUILD_TERMINAL)
  return()
endif()

find_path(VTERM_INCLUDE_DIR NAMES vterm.h)
find_library(VTERM_LIBRARY NAMES vterm)
if (NOT VTERM_INCLUDE_DIR OR NOT VTERM_LIBRARY)
  message(FATAL_ERROR
    "FTXUI_BUILD_TERMINAL=ON but libvterm was not found. Install it, e.g. "
    "'pacman -S libvterm', 'apt install libvterm-dev', 'brew install libvterm'.")
endif()

add_library(ftxui-kitty-term
  include/ftxui-kitty/component/terminal.hpp
  src/ftxui-kitty/component/terminal.cpp
)
add_library(ftxui-kitty::term ALIAS ftxui-kitty-term)

target_link_libraries(ftxui-kitty-term PUBLIC component)
target_include_directories(ftxui-kitty-term SYSTEM PRIVATE ${VTERM_INCLUDE_DIR})
target_link_libraries(ftxui-kitty-term PRIVATE ${VTERM_LIBRARY})
target_compile_features(ftxui-kitty-term PUBLIC cxx_std_17)

# forkpty() lives in libutil on Linux; harmless/absent elsewhere.
find_library(UTIL_LIBRARY NAMES util)
if (UTIL_LIBRARY)
  target_link_libraries(ftxui-kitty-term PRIVATE ${UTIL_LIBRARY})
endif()

if (FTXUI_BUILD_EXAMPLES)
  add_executable(ftxui_example_terminal examples/component/terminal_demo.cpp)
  target_link_libraries(ftxui_example_terminal PRIVATE ftxui-kitty-term)
  target_compile_features(ftxui_example_terminal PRIVATE cxx_std_20)

  add_executable(ftxui_example_terminal_layout
    examples/component/terminal_layout.cpp)
  target_link_libraries(ftxui_example_terminal_layout PRIVATE ftxui-kitty-term)
  target_compile_features(ftxui_example_terminal_layout PRIVATE cxx_std_20)
endif()
