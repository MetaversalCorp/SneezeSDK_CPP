# Build the Sneeze C++ SDK example into a guest WASM module with Emscripten.
#
# Requires an activated emsdk (em++ on PATH). The canonical ABI header
# (sneeze_abi.h) lives in the sibling SneezeSDK repo; point SNEEZE_ABI_INCLUDE
# at it (default assumes the two repos sit side by side):
#
#    make SNEEZE_ABI_INCLUDE=/path/to/SneezeSDK/include
#
# The result imports exactly one symbol (Sneeze.Call) and exports the seven ABI
# symbols (Alloc/Free/Notify/Init/Open/Close/Shutdown). Verify with:
#
#    wasm-objdump -x build/module.wasm

# Recipe lines are prefixed with '>' instead of a tab (no tabs, per house style).
.RECIPEPREFIX := >

SNEEZE_ABI_INCLUDE ?= ../SneezeSDK/include

CXX     := em++
# -Wno-address-of-packed-member: SNEEZE_ABI_MAPOBJECT is deliberately byte-packed
# (its layout is the wire format); unaligned field access is fine on wasm.
CXXFLAGS := -std=c++17 -Wall -Wno-address-of-packed-member -Os -Iinclude -Isrc -I$(SNEEZE_ABI_INCLUDE)
LDFLAGS  := -sSTANDALONE_WASM -sWASM_BIGINT --no-entry -sERROR_ON_UNDEFINED_SYMBOLS=0 -sMALLOC=emmalloc

SRC := src/sneeze_ffi.cpp        \
       src/sneeze_json.cpp       \
       src/sneeze_snapshot.cpp   \
       src/sneeze_mapobject.cpp  \
       src/sneeze_objects.cpp    \
       src/sneeze_moment.cpp     \
       src/sneeze_instance.cpp

EXAMPLE := examples/cppstool/src/module.cpp
BUILD   := build
TARGET  := $(BUILD)/module_cpp.wasm

all: $(TARGET)

$(TARGET): $(SRC) $(EXAMPLE) | $(BUILD)
> $(CXX) $(CXXFLAGS) $(LDFLAGS) $(SRC) $(EXAMPLE) -o $@

$(BUILD):
> mkdir -p $(BUILD)

clean:
> rm -rf $(BUILD)

.PHONY: all clean
