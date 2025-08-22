EMCC ?= emcc

CXXFLAGS_COMMON = -O3 -s WASM=1 \
  -s MODULARIZE=1 -s EXPORT_ES6=1 \
  -s ENVIRONMENT=web \
  -s ALLOW_MEMORY_GROWTH=1

# C API build (no embind)
CFLAGS_C_API = $(CXXFLAGS_COMMON) \
  -s EXPORTED_FUNCTIONS='["_malloc","_free"]' \
  -s EXPORTED_RUNTIME_METHODS='["cwrap","ccall","HEAPU8"]'

# Embind build (must link embind)
CFLAGS_EMBIND = $(CXXFLAGS_COMMON) -lembind

all: public/imagelab.js public/imagelab-embind.js

public/imagelab.js: src/filters.cpp
	$(EMCC) $(CFLAGS_C_API) $< -o $@

public/imagelab-embind.js: src/imagelab.cpp
	$(EMCC) $(CFLAGS_EMBIND) $< -o $@

clean:
	rm -f public/imagelab.js public/imagelab.wasm public/imagelab-embind.js public/imagelab-embind.wasm
