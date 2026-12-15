.DEFAULT_GOAL := help

PREFIX ?= $(HOME)/.local
ARGS ?=

.PHONY: build run play test release install help

help:
	@printf '%s\n' \
		'make           Build the development version' \
		'make run       Build and run the development version (ARGS="video.mkv")' \
		'make play      Alias for run' \
		'make test      Build and run the development tests' \
		'make release   Build the release version' \
		'make install   Install the release (PREFIX=$(PREFIX))' \
		'make help      Show this help'

build:
	cmake --preset dev
	cmake --build --preset dev

run: build
	ASAN_OPTIONS=detect_leaks=0 ./build/reference-clipper $(ARGS)

play: run

test: build
	ctest --preset dev

release:
	cmake --preset release
	cmake --build --preset release

install: release
	cmake --install build-release --prefix "$(PREFIX)"

