if (NOT FTXUI_BUILD_TESTS)
  return()
endif()

if (BUILD_SHARED_LIBS)
  message(FATAL_ERROR "FTXUI unit tests require access to internal symbols which are hidden when building as shared libraries. To run tests, please configure with -DBUILD_SHARED_LIBS=OFF.")
endif()

enable_testing()

include(cmake/ftxui_find_google_test.cmake)

add_executable(ftxui-tests
  src/ftxui-kitty/component/animation_test.cpp
  src/ftxui-kitty/component/button_test.cpp
  src/ftxui-kitty/component/collapsible_test.cpp
  src/ftxui-kitty/component/component_test.cpp
  src/ftxui-kitty/component/container_test.cpp
  src/ftxui-kitty/component/dropdown_test.cpp
  src/ftxui-kitty/component/hoverable_test.cpp
  src/ftxui-kitty/component/input_test.cpp
  src/ftxui-kitty/component/menu_test.cpp
  src/ftxui-kitty/component/modal_test.cpp
  src/ftxui-kitty/component/radiobox_test.cpp
  src/ftxui-kitty/component/resizable_split_test.cpp
  src/ftxui-kitty/component/app_test.cpp
  src/ftxui-kitty/component/slider_test.cpp
  src/ftxui-kitty/component/task_test.cpp
  src/ftxui-kitty/component/terminal_input_parser_test.cpp
  src/ftxui-kitty/component/toggle_test.cpp
  src/ftxui-kitty/dom/blink_test.cpp
  src/ftxui-kitty/dom/bold_test.cpp
  src/ftxui-kitty/dom/border_test.cpp
  src/ftxui-kitty/dom/canvas_test.cpp
  src/ftxui-kitty/dom/color_test.cpp
  src/ftxui-kitty/dom/dbox_test.cpp
  src/ftxui-kitty/dom/dim_test.cpp
  src/ftxui-kitty/dom/flexbox_helper_test.cpp
  src/ftxui-kitty/dom/flexbox_test.cpp
  src/ftxui-kitty/dom/gauge_test.cpp
  src/ftxui-kitty/dom/gridbox_test.cpp
  src/ftxui-kitty/dom/hbox_test.cpp
  src/ftxui-kitty/dom/hyperlink_test.cpp
  src/ftxui-kitty/dom/italic_test.cpp
  src/ftxui-kitty/dom/linear_gradient_test.cpp
  src/ftxui-kitty/dom/scroll_indicator_test.cpp
  src/ftxui-kitty/dom/selection_test.cpp
  src/ftxui-kitty/dom/separator_test.cpp
  src/ftxui-kitty/dom/spinner_test.cpp
  src/ftxui-kitty/dom/table_test.cpp
  src/ftxui-kitty/dom/text_test.cpp
  src/ftxui-kitty/dom/underlined_test.cpp
  src/ftxui-kitty/dom/vbox_test.cpp
  src/ftxui-kitty/screen/color_test.cpp
  src/ftxui-kitty/screen/compatibility_test.cpp
  src/ftxui-kitty/screen/screen_test.cpp
  src/ftxui-kitty/screen/string_test.cpp
  src/ftxui-kitty/util/ref_test.cpp
)

target_link_libraries(ftxui-tests
  PRIVATE component
  PRIVATE GTest::gtest
  PRIVATE GTest::gtest_main
)
target_include_directories(ftxui-tests
  PRIVATE src
)
target_compile_features(ftxui-tests PRIVATE cxx_std_20)

# Disable unity build for tests. There are several files defining the same
# function in different anonymous namespaces. This is not allowed in unity
# builds, as it would result in multiple definitions of the same function.
set_target_properties(ftxui-tests PROPERTIES UNITY_BUILD OFF)

include(GoogleTest)
gtest_discover_tests(ftxui-tests
  DISCOVERY_TIMEOUT 600
)

#set(CMAKE_CTEST_ARGUMENTS "--rerun-failed --output-on-failure")
#set_tests_properties(gen_init_queries PROPERTIES FIXTURES_SETUP f_init_queries)
#set_tests_properties(test PROPERTIES  FIXTURES_REQUIRED f_init_queries)
