BUILD_DIR ?= build
IMAGE ?= spinach-dev
DOCS_VENV ?= .venv-docs
ZENSICAL ?= $(DOCS_VENV)/bin/zensical
PYTHON ?= $(shell command -v python3.12 || command -v python3.11 || command -v python3.10 || command -v python3)

.PHONY: configure build test clean distclean example format shell docs docs-serve docs-clean ensure-docs docker-build docker-shell

configure:
	@if [ ! -d "$(BUILD_DIR)" ]; then meson setup "$(BUILD_DIR)"; fi

build: configure
	ninja -C "$(BUILD_DIR)"

test: build
	meson test -C "$(BUILD_DIR)"

clean:
	@if [ -d "$(BUILD_DIR)" ]; then ninja -C "$(BUILD_DIR)" clean; fi

distclean:
	rm -rf "$(BUILD_DIR)"

example: build
	"$(BUILD_DIR)/examples/basic"
	"$(BUILD_DIR)/examples/amplitude_basis"

format:
	clang-format -i include/spinach/*.hpp src/*.cpp tests/*.cpp examples/*.cpp

shell:
	$(SHELL)

ensure-docs:
	@if ! "$(ZENSICAL)" --version >/dev/null 2>&1; then \
		rm -rf "$(DOCS_VENV)"; \
		"$(PYTHON)" -m venv "$(DOCS_VENV)"; \
		"$(DOCS_VENV)/bin/python" -m pip install --upgrade pip; \
		"$(DOCS_VENV)/bin/python" -m pip install -e ".[docs]"; \
	fi

docs-api:
	"$(GENERATE_API_DOCS)"

docs-check-api:
	"$(CHECK_API_DOCS)"

docs-check: ensure-docs docs-check-api
	"$(CHECK_DOCS)"

docs: ensure-docs docs-api
	"$(ZENSICAL)" build

docs-serve: ensure-docs docs-api
	"$(ZENSICAL)" serve

docs-clean:
	rm -rf site "$(DOCS_VENV)" build/doxygen docs/reference/api .tools

docker-build:
	docker build -f Dockerfile.dev -t "$(IMAGE)" .

docker-shell:
	docker run --rm -it -v "$$PWD":/workspaces/spinach -w /workspaces/spinach "$(IMAGE)" bash
