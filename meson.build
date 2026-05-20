project(
  'spinach',
  'cpp',
  version: '0.1.0',
  license: 'MIT',
  default_options: [
    'cpp_std=c++17',
    'warning_level=2',
  ],
)

cpp = meson.get_compiler('cpp')

ginac_dep = dependency('ginac', method: 'pkg-config', required: true)
cln_dep = dependency('cln', method: 'pkg-config', required: true)

config = configuration_data()
config.set_quoted('SPINACH_VERSION', meson.project_version())

subdir('include/spinach')

public_include = include_directories('include')

spinach_sources = files(
  'src/spinor.cpp',
  'src/symbols.cpp',
  'src/simplify.cpp',
)

spinach_lib = library(
  'spinach',
  spinach_sources,
  include_directories: public_include,
  dependencies: [ginac_dep, cln_dep],
  install: true,
)

spinach_dep = declare_dependency(
  include_directories: public_include,
  link_with: spinach_lib,
  dependencies: [ginac_dep, cln_dep],
)

install_headers(
  'include/spinach/spinach.hpp',
  'include/spinach/spinor.hpp',
  'include/spinach/symbols.hpp',
  'include/spinach/simplify.hpp',
  subdir: 'spinach',
)

if get_option('build_tests')
  subdir('tests')
endif

if get_option('build_examples')
  subdir('examples')
endif
