# Getting Started

## Dependencies

Spinach requires:

- A C++17 compiler
- Meson
- Ninja
- pkg-config
- GiNaC
- CLN

Docker is recommended when those dependencies are not installed locally.

## Local build

```sh
make configure
make build
make test
make example
```

Equivalent Meson commands:

```sh
meson setup build
ninja -C build
meson test -C build
```

The build creates a `spinach` library, two test executables, and the example programs. Public headers live under `include/spinach/`, so downstream code should include the umbrella header:

```cpp
#include <spinach/spinach.hpp>
```

## Build options

Spinach defines two Meson options:

```sh
meson setup build -Dbuild_tests=true -Dbuild_examples=true
```

Both options default to `true`. Meson's standard `default_library` option also works:

```sh
meson setup build -Ddefault_library=static
```

## Docker workflow

```sh
make docker-build
make docker-shell
```

Inside the container:

```sh
make configure
make build
make test
make example
```

The helper script builds the image if needed and opens an interactive shell:

```sh
./scripts/dev-shell.sh
```

## Documentation

The documentation site is built with Zensical from the Python dependency metadata in `pyproject.toml`.

```sh
make docs
```

Preview locally:

```sh
make docs-serve
```

The generated static site is written to `site/`, which is ignored by Git.
