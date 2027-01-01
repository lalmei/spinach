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
cli11_dep = dependency('CLI11', required: get_option('build_cli'))
yaml_cpp_dep = dependency('yaml-cpp', required: get_option('build_cli'))

config = configuration_data()
config.set_quoted('SPINACH_VERSION', meson.project_version())

subdir('include/spinach')

public_include = include_directories('include')

spinach_sources = files(
  'src/chain.cpp',
  'src/chart.cpp',
  'src/dirac.cpp',
  'src/expression.cpp',
  'src/phase_space.cpp',
  'src/rewrite.cpp',
  'src/search.cpp',
  'src/verify.cpp',
  'src/format.cpp',
  'src/kinematics.cpp',
  'src/massive.cpp',
  'src/spinor.cpp',
  'src/symbols.cpp',
  'src/simplify.cpp',
  'src/tensor.cpp',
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

build_cli = cli11_dep.found() and yaml_cpp_dep.found()

if build_cli
  spinach_cli = executable(
    'spinach',
    'src/cli.cpp',
    dependencies: [spinach_dep, cli11_dep, yaml_cpp_dep],
    install: true,
  )
endif

install_headers(
  'include/spinach/expression.hpp',
  'include/spinach/phase_space.hpp',
  'include/spinach/search.hpp',
  'include/spinach/chain.hpp',
  'include/spinach/dirac.hpp',
  'include/spinach/format.hpp',
  'include/spinach/kinematics.hpp',
  'include/spinach/massive.hpp',
  'include/spinach/spinach.hpp',
  'include/spinach/spinor.hpp',
  'include/spinach/symbols.hpp',
  'include/spinach/simplify.hpp',
  'include/spinach/tensor.hpp',
  'include/spinach/transverse.hpp',
  subdir: 'spinach',
)

if get_option('build_tests')
  subdir('tests')
endif

if get_option('build_examples')
  subdir('examples')
endif
