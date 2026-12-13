option(FTXUI_BUILD_DOCS "Set to ON to build docs" OFF)
option(FTXUI_BUILD_EXAMPLES "Set to ON to build examples" OFF)
option(FTXUI_BUILD_MODULES "Build the C++20 modules" OFF)
option(FTXUI_BUILD_TESTS "Set to ON to build tests" OFF)
option(FTXUI_BUILD_TESTS_FUZZER "Set to ON to enable fuzzing" OFF)
option(FTXUI_CLANG_TIDY "Execute clang-tidy" OFF)
option(FTXUI_DEV_WARNINGS "Enable more compiler warnings and warnings as errors" OFF)
option(FTXUI_ENABLE_COVERAGE "Execute code coverage" OFF)
option(FTXUI_ENABLE_INSTALL "Generate the install target" ON)
option(FTXUI_QUIET "Set to ON for FTXUI to be quiet" OFF)

set(FTXUI_ENABLE_CCACHE_DEFAULT OFF)
if (CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  set(FTXUI_ENABLE_CCACHE_DEFAULT ON)
endif()
option(FTXUI_ENABLE_CCACHE "Enable ccache support" ${FTXUI_ENABLE_CCACHE_DEFAULT})

if (FTXUI_ENABLE_CCACHE)
  find_program(CCACHE_PROGRAM ccache)
  if (CCACHE_PROGRAM)
    set(CMAKE_CXX_COMPILER_LAUNCHER "${CCACHE_PROGRAM}")
    set(CMAKE_C_COMPILER_LAUNCHER "${CCACHE_PROGRAM}")
  endif()
endif()

if (FTXUI_BUILD_MODULES)
  cmake_minimum_required(VERSION 3.28.2)
else()
  cmake_minimum_required(VERSION 3.12)
endif()
project(ftxui-kitty
  LANGUAGES CXX
  VERSION 6.2.0
  DESCRIPTION "C++ Functional Terminal User Interface."
)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(cmake/ftxui_message.cmake)

add_library(screen
  include/ftxui-kitty/screen/box.hpp
  include/ftxui-kitty/screen/cell.hpp
  include/ftxui-kitty/screen/color.hpp
  include/ftxui-kitty/screen/color_info.hpp
  include/ftxui-kitty/screen/image.hpp
  include/ftxui-kitty/screen/pixel.hpp
  include/ftxui-kitty/screen/screen.hpp
  include/ftxui-kitty/screen/string.hpp
  include/ftxui-kitty/screen/surface.hpp
  include/ftxui-kitty/util/export.hpp
  src/ftxui-kitty/screen/box.cpp
  src/ftxui-kitty/screen/color.cpp
  src/ftxui-kitty/screen/color_info.cpp
  src/ftxui-kitty/screen/surface.cpp
  src/ftxui-kitty/screen/screen.cpp
  src/ftxui-kitty/screen/string.cpp
  src/ftxui-kitty/screen/terminal.cpp
  src/ftxui-kitty/screen/util.hpp
)

add_library(dom
  include/ftxui-kitty/dom/canvas.hpp
  include/ftxui-kitty/dom/direction.hpp
  include/ftxui-kitty/dom/elements.hpp
  include/ftxui-kitty/dom/flexbox_config.hpp
  include/ftxui-kitty/dom/graphics.hpp
  include/ftxui-kitty/dom/node.hpp
  include/ftxui-kitty/dom/requirement.hpp
  include/ftxui-kitty/dom/selection.hpp
  include/ftxui-kitty/dom/take_any_args.hpp
  include/ftxui-kitty/util/export.hpp
  src/ftxui-kitty/dom/automerge.cpp
  src/ftxui-kitty/dom/selection_style.cpp
  src/ftxui-kitty/dom/blink.cpp
  src/ftxui-kitty/dom/bold.cpp
  src/ftxui-kitty/dom/border.cpp
  src/ftxui-kitty/dom/box_helper.cpp
  src/ftxui-kitty/dom/box_helper.hpp
  src/ftxui-kitty/dom/canvas.cpp
  src/ftxui-kitty/dom/clear_under.cpp
  src/ftxui-kitty/dom/color.cpp
  src/ftxui-kitty/dom/composite_decorator.cpp
  src/ftxui-kitty/dom/dbox.cpp
  src/ftxui-kitty/dom/dim.cpp
  src/ftxui-kitty/dom/flex.cpp
  src/ftxui-kitty/dom/flexbox.cpp
  src/ftxui-kitty/dom/flexbox_config.cpp
  src/ftxui-kitty/dom/flexbox_helper.cpp
  src/ftxui-kitty/dom/flexbox_helper.hpp
  src/ftxui-kitty/dom/focus.cpp
  src/ftxui-kitty/dom/frame.cpp
  src/ftxui-kitty/dom/gauge.cpp
  src/ftxui-kitty/dom/graph.cpp
  src/ftxui-kitty/dom/graphics.cpp
  src/ftxui-kitty/dom/gridbox.cpp
  src/ftxui-kitty/dom/hbox.cpp
  src/ftxui-kitty/dom/hyperlink.cpp
  src/ftxui-kitty/dom/inverted.cpp
  src/ftxui-kitty/dom/italic.cpp
  src/ftxui-kitty/dom/linear_gradient.cpp
  src/ftxui-kitty/dom/node.cpp
  src/ftxui-kitty/dom/node_decorator.cpp
  src/ftxui-kitty/dom/paragraph.cpp
  src/ftxui-kitty/dom/reflect.cpp
  src/ftxui-kitty/dom/scroll_indicator.cpp
  src/ftxui-kitty/dom/selection.cpp
  src/ftxui-kitty/dom/separator.cpp
  src/ftxui-kitty/dom/size.cpp
  src/ftxui-kitty/dom/spinner.cpp
  src/ftxui-kitty/dom/strikethrough.cpp
  src/ftxui-kitty/dom/table.cpp
  src/ftxui-kitty/dom/text.cpp
  src/ftxui-kitty/dom/underlined.cpp
  src/ftxui-kitty/dom/underlined_double.cpp
  src/ftxui-kitty/dom/util.cpp
  src/ftxui-kitty/dom/vbox.cpp
)

add_library(component
  include/ftxui-kitty/ftxui.hpp
  include/ftxui-kitty/component/animation.hpp
  include/ftxui-kitty/component/app.hpp
  include/ftxui-kitty/component/captured_mouse.hpp
  include/ftxui-kitty/component/component.hpp
  include/ftxui-kitty/component/component_base.hpp
  include/ftxui-kitty/component/component_options.hpp
  include/ftxui-kitty/component/event.hpp
  include/ftxui-kitty/component/loop.hpp
  include/ftxui-kitty/component/mouse.hpp
  include/ftxui-kitty/component/receiver.hpp
  include/ftxui-kitty/component/screen_interactive.hpp
  include/ftxui-kitty/component/task.hpp
  include/ftxui-kitty/util/export.hpp
  src/ftxui-kitty/component/animation.cpp
  src/ftxui-kitty/component/button.cpp
  src/ftxui-kitty/component/catch_event.cpp
  src/ftxui-kitty/component/checkbox.cpp
  src/ftxui-kitty/component/collapsible.cpp
  src/ftxui-kitty/component/component.cpp
  src/ftxui-kitty/component/component_options.cpp
  src/ftxui-kitty/component/container.cpp
  src/ftxui-kitty/component/dropdown.cpp
  src/ftxui-kitty/component/event.cpp
  src/ftxui-kitty/component/hoverable.cpp
  src/ftxui-kitty/component/input.cpp
  src/ftxui-kitty/component/maybe.cpp
  src/ftxui-kitty/component/menu.cpp
  src/ftxui-kitty/component/modal.cpp
  src/ftxui-kitty/component/radiobox.cpp
  src/ftxui-kitty/component/renderer.cpp
  src/ftxui-kitty/component/resizable_split.cpp
  src/ftxui-kitty/component/app.cpp
  src/ftxui-kitty/component/slider.cpp
  src/ftxui-kitty/component/task.cpp
  src/ftxui-kitty/component/task_internal.hpp
  src/ftxui-kitty/component/task_queue.cpp
  src/ftxui-kitty/component/task_queue.hpp
  src/ftxui-kitty/component/task_runner.cpp
  src/ftxui-kitty/component/task_runner.hpp
  src/ftxui-kitty/component/terminal_input_parser.cpp
  src/ftxui-kitty/component/terminal_input_parser.hpp
  src/ftxui-kitty/component/util.cpp
  src/ftxui-kitty/component/window.cpp
)

target_link_libraries(dom PUBLIC screen)
target_link_libraries(component PUBLIC dom)

add_library(ftxui-kitty INTERFACE)
target_link_libraries(ftxui-kitty INTERFACE component)
add_library(ftxui-kitty::ftxui-kitty ALIAS ftxui-kitty)

include(cmake/ftxui_set_options.cmake)
ftxui_set_options(screen)
ftxui_set_options(dom)
ftxui_set_options(component)

set_target_properties(screen dom component PROPERTIES
  SOVERSION ${PROJECT_VERSION_MAJOR}
)

include(cmake/ftxui_coverage.cmake)
ftxui_check_coverage(screen)
ftxui_check_coverage(dom)
ftxui_check_coverage(component)

include(cmake/ftxui_test.cmake)
include(cmake/ftxui_benchmark.cmake)
include(cmake/ftxui_fuzzer.cmake)
include(cmake/iwyu.cmake)
include(cmake/ftxui_export.cmake)
include(cmake/ftxui_install.cmake)
include(cmake/ftxui_package.cmake)
include(cmake/ftxui_modules.cmake)
include(cmake/ftxui_terminal.cmake)

add_subdirectory(examples)
add_subdirectory(doc)

# You can generate ./examples_modules/ by running
# ./tools/generate_examples_modules.sh
if(FTXUI_BUILD_MODULES AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/examples_modules/CMakeLists.txt")
  add_subdirectory(examples_modules)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/examples_ftxui_hpp/CMakeLists.txt")
  add_subdirectory(examples_ftxui_hpp)
endif()
