add_library(ftxui-kitty::screen ALIAS screen)
add_library(ftxui-kitty::dom ALIAS dom)
add_library(ftxui-kitty::component ALIAS component)
export(
  TARGETS screen dom component ftxui-kitty
  NAMESPACE ftxui-kitty::
  FILE "${PROJECT_BINARY_DIR}/ftxui-kitty-targets.cmake"
)
