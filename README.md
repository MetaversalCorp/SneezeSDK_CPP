# SneezeSDK_CPP

Sneeze C++ API - the guest-side C++ SDK for Sneeze WASM modules, built with
Emscripten. It is the ergonomic C++ binding over the canonical ABI
(`sneeze_abi.h`), mirroring the Rust SDK class for class.

## The cppstool example

`examples/cppstool` is the C++ version of the "single stool" fabric: a spatial
fabric that puts one 3D model on screen. It is the smallest complete example -
a guest module, its manifest, and the model it draws.

```
examples/cppstool/
+-- cppwasm.json              the spatial fabric (the scene, as data)
+-- src/module.cpp          the guest module source
+-- wasm/module_cpp.wasm    the compiled module (build output)
+-- assets/Stool.glb        the 3D model
```

### What the module does

`src/module.cpp` subclasses `SNEEZE::INSTANCE` and overrides `Open`, which the
engine calls once when a fabric loads the module. It logs a line, builds a
physical map object named "Stool" that references the model, creates it as the
fabric's root node, and doubles its scale:

```cpp
#include "sneeze.h"

class MY_MODULE : public SNEEZE::INSTANCE
{
public:
   void Open (SNEEZE::FABRIC pFabric) override
   {
      SNEEZE::SNEEZE_ABI_MAPOBJECT pRoot = SNEEZE::SNEEZE_ABI_MAPOBJECT::Physical ();
      SNEEZE::NODE                pNode;

      pFabric.Console ().Log ("hello from wasm");

      pRoot.Name ("Stool").Reference ("assets/Stool.glb");

      pNode = pFabric.Scene ().Node_Root (pRoot);

      if (pNode.IsValid ())
      {
         pNode.Scale (2.0);
      }
   }
};

SNEEZE_INSTANCE (MY_MODULE);
```

You never write the raw ABI exports (`Alloc`, `Free`, `Open`, ...) -
`SNEEZE_INSTANCE` emits them and routes `Open` to your `INSTANCE::Open`.

### The fabric

`cppwasm.json` is the scene as data. It names the container, lists the one module
to run, and carries an (empty here) `Data` block:

```json
{
   "Container": "example-cppwasm",
   "Services": [],
   "Modules": [
      { "sUrl": "wasm/module_cpp.wasm" }
   ],
   "Data": {}
}
```

The engine loads `wasm/module_cpp.wasm`, which runs the code above to build the
scene. The model address in the module (`assets/Stool.glb`) is relative to the
fabric, so `Stool.glb` sits under `assets/` beside `cppwasm.json`.

## Compiling it

You need an activated [emsdk](https://emscripten.org) (so `em++` is on `PATH`).
This example is built together with the SDK sources into one standalone WASM
module. The ABI header (`sneeze_abi.h`) comes from the sibling `SneezeSDK` repo;
the command below assumes the two repos sit side by side (`C:\Dev\RP1\SneezeSDK`
and `C:\Dev\RP1\SneezeSDK_CPP`).

From an emsdk-activated shell, from the repo root (`SneezeSDK_CPP`):

Windows (`cmd`):

```bat
cd examples\cppstool
if not exist wasm mkdir wasm
em++ -std=c++17 -Os -Wno-address-of-packed-member -I..\..\include -I..\..\src -I..\..\..\SneezeSDK\include -sSTANDALONE_WASM -sWASM_BIGINT --no-entry -sERROR_ON_UNDEFINED_SYMBOLS=0 -sMALLOC=emmalloc ..\..\src\sneeze_ffi.cpp ..\..\src\sneeze_json.cpp ..\..\src\sneeze_snapshot.cpp ..\..\src\sneeze_mapobject.cpp ..\..\src\sneeze_objects.cpp ..\..\src\sneeze_moment.cpp ..\..\src\sneeze_instance.cpp src\module.cpp -o wasm\module_cpp.wasm
```

On macOS/Linux you can `cd examples/cppstool`, `mkdir -p wasm`, then run the same
flags with forward slashes (split across lines with `\` if you like):

macOS / Linux (`bash`):

```bash
em++ -std=c++17 -Os -Wno-address-of-packed-member \
     -I../../include -I../../src -I../../../SneezeSDK/include \
     -sSTANDALONE_WASM -sWASM_BIGINT --no-entry \
     -sERROR_ON_UNDEFINED_SYMBOLS=0 -sMALLOC=emmalloc \
     ../../src/sneeze_ffi.cpp ../../src/sneeze_json.cpp ../../src/sneeze_snapshot.cpp \
     ../../src/sneeze_mapobject.cpp ../../src/sneeze_objects.cpp ../../src/sneeze_moment.cpp ../../src/sneeze_instance.cpp \
     src/module.cpp -o wasm/module_cpp.wasm
```

Or from the repo root with Make:

```bash
make SNEEZE_ABI_INCLUDE=../SneezeSDK/include
```

Both write a `module_cpp.wasm`. Key flags:

- `-I..\..\include` finds `sneeze.h`; `-I..\..\src` finds the SDK's internal
  headers; `-I..\..\..\SneezeSDK\include` finds the ABI header `sneeze_abi.h`.
- `-sWASM_BIGINT` keeps the ABI's `i64` values (fabric handle, node index, the
  `Call` return) native across the boundary instead of splitting them.
- `--no-entry` / `-sSTANDALONE_WASM` build a reactor module with no `main`; the
  engine drives it through the exported lifecycle symbols.
- `-sERROR_ON_UNDEFINED_SYMBOLS=0` leaves `Sneeze.Call` as an import the host
  supplies.

The result imports only `Sneeze.Call` and exports `Alloc`, `Free`, `Notify`,
`Init`, `Open`, `Close`, and `Shutdown`. Inspect it with a WASM disassembler
(for example `wasm-dis wasm/module_cpp.wasm`) to confirm.

## Running it

The finished metaverse browser loads a fabric from the network, not from local
disk. Upload `cppwasm.json`, `wasm/module_cpp.wasm`, and `assets/Stool.glb` to a web
server (keeping the same relative layout), then open the fabric's URL in the
Artemis browser.
