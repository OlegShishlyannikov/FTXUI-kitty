project('ftxui-kitty', 'cpp',
  version: run_command('python', '-c', 'import re; print(re.search(r"project\(ftxui-kitty\s+.*?VERSION\s+([0-9.]+)", open("CMakeLists.txt").read(), re.DOTALL).group(1))', check: true).stdout().strip(),
  license: 'MIT',
  default_options: [
    'cpp_std=c++17',
    'buildtype=release',
    'default_library=static',
    'b_pie=true',
  ],
  meson_version: '>=1.1.0',
)

# Force Win32 to UNICODE
if host_machine.system() == 'windows'
  add_project_arguments('-DUNICODE', '-D_UNICODE', '-D_CRT_SECURE_NO_WARNINGS', language: 'cpp')
  cpp = meson.get_compiler('cpp')
  if cpp.get_id() == 'msvc' or cpp.get_id() == 'clang-cl'
    add_project_arguments('/utf-8', '/wd4244', '/wd4267', language: 'cpp')
  endif
endif

# Options
ftxui_build_examples = get_option('examples')
ftxui_build_tests = get_option('tests')

# Include directories
ftxui_public_inc = include_directories('include')
ftxui_private_inc = include_directories('src', 'include')

# Export definitions for shared libraries
ftxui_args = []
if get_option('default_library') != 'static'
  ftxui_args += '-DCOMPONENT_BUILD'
endif

# Subdirectories for sources
subdir('src/ftxui-kitty/screen')
subdir('src/ftxui-kitty/dom')
subdir('src/ftxui-kitty/component')

# --- screen library ---
ftxui_screen = library('ftxui-kitty-screen',
  screen_sources,
  include_directories: ftxui_private_inc,
  cpp_args: ftxui_args + ['-DIS_FTXUI_SCREEN_IMPL=1'],
  install: true,
)

ftxui_screen_dep = declare_dependency(
  include_directories: ftxui_public_inc,
  link_with: ftxui_screen,
)

# --- dom library ---
ftxui_dom = library('ftxui-kitty-dom',
  dom_sources,
  include_directories: ftxui_private_inc,
  cpp_args: ftxui_args + ['-DIS_FTXUI_DOM_IMPL=1'],
  link_with: ftxui_screen,
  install: true,
)

ftxui_dom_dep = declare_dependency(
  include_directories: ftxui_public_inc,
  link_with: [ftxui_dom, ftxui_screen],
)

# --- component library ---
ftxui_component = library('ftxui-kitty-component',
  component_sources,
  include_directories: ftxui_private_inc,
  cpp_args: ftxui_args + ['-DIS_FTXUI_COMPONENT_IMPL=1'],
  link_with: [ftxui_dom, ftxui_screen],
  install: true,
)

ftxui_component_dep = declare_dependency(
  include_directories: ftxui_public_inc,
  link_with: [ftxui_component, ftxui_dom, ftxui_screen],
)

# --- embedded terminal component (opt-in, requires libvterm) ---
if get_option('terminal')
  vterm_dep = dependency('vterm')
  util_dep = meson.get_compiler('cpp').find_library('util', required: false)
  ftxui_term = library('ftxui-kitty-term',
    'src/ftxui-kitty/component/terminal.cpp',
    include_directories: ftxui_private_inc,
    cpp_args: ftxui_args,
    link_with: [ftxui_component, ftxui_dom, ftxui_screen],
    dependencies: [vterm_dep, util_dep],
    install: true,
  )

  ftxui_term_dep = declare_dependency(
    include_directories: ftxui_public_inc,
    link_with: [ftxui_term, ftxui_component, ftxui_dom, ftxui_screen],
  )
endif

# Install headers
install_subdir('include/ftxui-kitty', install_dir: get_option('includedir'))

# --- Tests ---
if ftxui_build_tests
  # Try system gtest first, fallback to subproject (wrap)
  gtest_dep = dependency('gtest', fallback: ['gtest', 'gtest_dep'], required: true)
  gtest_main_dep = dependency('gtest_main', fallback: ['gtest', 'gtest_main_dep'], required: true)

  test_sources = files(
    'src/ftxui-kitty/component/animation_test.cpp',
    'src/ftxui-kitty/component/button_test.cpp',
    'src/ftxui-kitty/component/collapsible_test.cpp',
    'src/ftxui-kitty/component/component_test.cpp',
    'src/ftxui-kitty/component/container_test.cpp',
    'src/ftxui-kitty/component/dropdown_test.cpp',
    'src/ftxui-kitty/component/hoverable_test.cpp',
    'src/ftxui-kitty/component/input_test.cpp',
    'src/ftxui-kitty/component/menu_test.cpp',
    'src/ftxui-kitty/component/modal_test.cpp',
    'src/ftxui-kitty/component/radiobox_test.cpp',
    'src/ftxui-kitty/component/resizable_split_test.cpp',
    'src/ftxui-kitty/component/app_test.cpp',
    'src/ftxui-kitty/component/slider_test.cpp',
    'src/ftxui-kitty/component/task_test.cpp',
    'src/ftxui-kitty/component/terminal_input_parser_test.cpp',
    'src/ftxui-kitty/component/toggle_test.cpp',
    'src/ftxui-kitty/dom/blink_test.cpp',
    'src/ftxui-kitty/dom/bold_test.cpp',
    'src/ftxui-kitty/dom/border_test.cpp',
    'src/ftxui-kitty/dom/canvas_test.cpp',
    'src/ftxui-kitty/dom/color_test.cpp',
    'src/ftxui-kitty/dom/dbox_test.cpp',
    'src/ftxui-kitty/dom/dim_test.cpp',
    'src/ftxui-kitty/dom/flexbox_helper_test.cpp',
    'src/ftxui-kitty/dom/flexbox_test.cpp',
    'src/ftxui-kitty/dom/gauge_test.cpp',
    'src/ftxui-kitty/dom/gridbox_test.cpp',
    'src/ftxui-kitty/dom/hbox_test.cpp',
    'src/ftxui-kitty/dom/hyperlink_test.cpp',
    'src/ftxui-kitty/dom/italic_test.cpp',
    'src/ftxui-kitty/dom/linear_gradient_test.cpp',
    'src/ftxui-kitty/dom/scroll_indicator_test.cpp',
    'src/ftxui-kitty/dom/selection_test.cpp',
    'src/ftxui-kitty/dom/separator_test.cpp',
    'src/ftxui-kitty/dom/spinner_test.cpp',
    'src/ftxui-kitty/dom/table_test.cpp',
    'src/ftxui-kitty/dom/text_test.cpp',
    'src/ftxui-kitty/dom/underlined_test.cpp',
    'src/ftxui-kitty/dom/vbox_test.cpp',
    'src/ftxui-kitty/screen/color_test.cpp',
    'src/ftxui-kitty/screen/compatibility_test.cpp',
    'src/ftxui-kitty/screen/string_test.cpp',
    'src/ftxui-kitty/util/ref_test.cpp',
  )

  ftxui_tests = executable('ftxui-tests',
    test_sources,
    include_directories: ftxui_private_inc,
    link_with: [ftxui_component, ftxui_dom, ftxui_screen],
    dependencies: [gtest_dep, gtest_main_dep],
    override_options: ['cpp_std=c++20'],
  )

  test('ftxui-tests', ftxui_tests)
endif

# --- Examples ---
if ftxui_build_examples
  subdir('examples')
endif

summary({
  'Version': meson.project_version(),
  'Build Tests': ftxui_build_tests,
  'Build Examples': ftxui_build_examples,
}, section: 'Project Configuration')
