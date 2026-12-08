test_spinor = executable(
  'test_spinor',
  'test_spinor.cpp',
  dependencies: spinach_dep,
)

test_simplify = executable(
  'test_simplify',
  'test_simplify.cpp',
  dependencies: spinach_dep,
)

test_amplitudes = executable(
  'test_amplitudes',
  'test_amplitudes.cpp',
  dependencies: spinach_dep,
)

test_format = executable(
  'test_format',
  'test_format.cpp',
  dependencies: spinach_dep,
)

test_chain = executable(
  'test_chain',
  'test_chain.cpp',
  dependencies: spinach_dep,
)

test_massive = executable(
  'test_massive',
  'test_massive.cpp',
  dependencies: spinach_dep,
)

test_kinematics = executable(
  'test_kinematics',
  'test_kinematics.cpp',
  dependencies: spinach_dep,
)

test_tensor = executable(
  'test_tensor',
  'test_tensor.cpp',
  dependencies: spinach_dep,
)

test_dirac = executable(
  'test_dirac',
  'test_dirac.cpp',
  dependencies: spinach_dep,
)

test('dirac', test_dirac)
test('spinor', test_spinor)
test('simplify', test_simplify)
test('amplitudes', test_amplitudes)
test('format', test_format)
test('chain', test_chain)
test('massive', test_massive)
test('kinematics', test_kinematics)
test('tensor', test_tensor)
test('transverse', executable('test_transverse', 'test_transverse.cpp', dependencies: spinach_dep))

if build_cli
  test('cli_algebra', find_program('python3'),
       args: [files('test_cli.py'), spinach_cli, files('../examples/four_point.yaml')])
  test('cli_yaml', spinach_cli, args: ['eval', files('cli_simplify.yaml')])
  test('cli_yaml_latex', spinach_cli, args: ['eval', '--format', 'latex', files('cli_simplify.yaml')])
  test('cli_basic_example', spinach_cli, args: ['eval', files('../examples/basic.yaml')])
  test('cli_rational_basis_example', spinach_cli, args: ['eval', files('../examples/rational_basis.yaml')])
  test('cli_schouten_example', spinach_cli, args: ['eval', files('../examples/schouten.yaml')])
endif
