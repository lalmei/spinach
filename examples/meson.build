basic_example = executable(
  'basic',
  'basic.cpp',
  dependencies: spinach_dep,
  install: false,
)

amplitude_basis_example = executable(
  'amplitude_basis',
  'amplitude_basis.cpp',
  dependencies: spinach_dep,
  install: false,
)

search_example = executable('amplitude_search', 'amplitude_search.cpp', dependencies: spinach_dep)
if get_option('build_tests')
  test('search_example', search_example)
endif
