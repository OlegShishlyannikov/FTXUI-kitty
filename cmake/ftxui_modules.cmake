if (NOT FTXUI_BUILD_MODULES)
  return()
endif()

add_library(ftxui-kitty-modules)

target_sources(ftxui-kitty-modules
  PUBLIC FILE_SET CXX_MODULES FILES
  src/ftxui-kitty/ftxui.cppm
  src/ftxui-kitty/component.cppm
  src/ftxui-kitty/dom.cppm
  src/ftxui-kitty/screen.cppm
  src/ftxui-kitty/util.cppm
  )

target_link_libraries(ftxui-kitty-modules
  PUBLIC
  ftxui-kitty::screen
  ftxui-kitty::dom
  ftxui-kitty::component
  )

target_compile_features(ftxui-kitty-modules PUBLIC cxx_std_20)
# TODO: Explain why this is needed.
if (CMAKE_COMPILER_IS_GNUCXX)
  target_compile_options(ftxui-kitty-modules PUBLIC -fmodules-ts)
endif ()

add_library(ftxui-kitty::modules ALIAS ftxui-kitty-modules)

if(FTXUI_ENABLE_INSTALL)

  include(GNUInstallDirs)

  install(TARGETS ftxui-kitty-modules
    EXPORT ftxui-kitty-targets
    FILE_SET CXX_MODULES
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/ftxui-kitty
    FILE_SET HEADERS
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/ftxui-kitty
    INCLUDES
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/ftxui-kitty
    )
  install(EXPORT ftxui-kitty-targets
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ftxui-kitty
    CXX_MODULES_DIRECTORY ${CMAKE_INSTALL_LIBDIR}/cmake/ftxui-kitty
    )
endif()
