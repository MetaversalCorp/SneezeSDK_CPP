# SneezeSDK_CPP — C++ SDK for Sneeze WASM Modules

SneezeSDK_CPP is the guest-side C++ binding for writing WebAssembly modules that
run inside the Open Metaverse Browser, developed by the Open Metaverse Browser
Initiative (OMBI), a project under the Metaverse Standards Forum. It layers an
ergonomic set of typed C++ classes over the canonical ABI (`sneeze_abi.h`),
mirroring the Rust and C SDKs class for class.

A guest module talks to the engine through exactly **one host import**
(`Sneeze.Call`) and **seven exports** (`Alloc`, `Free`, `Notify`, `Init`, `Open`,
`Close`, `Shutdown`). You never write those exports: placing `SNEEZE_INSTANCE`
once emits them and routes each lifecycle event to your `SNEEZE::INSTANCE`
override.

The object model is rooted at a **`HOST*`**. The engine hands your
`INSTANCE::Open` a `HOST*` that stays valid for that fabric's lifetime
(allocated at `Open`, freed after `Close`). From it you reach the subsystem
views (`Console ()`, `Storage ()`, `Data ()`, `Services ()`), the node-tree API
(`Fabric ()`), the clock (`Chrono ()`, `Performance ()`, `Timer ()`), and the
immutable Open snapshot (`Location ()`, `Resource ()`, `Container ()`,
`Signature ()`, `Agent ()`, `Modules ()`). Nodes are many per fabric, so a
`NODE` carries its own composed index and is mutated through it. Builders are
`SNEEZE_ABI_MAPOBJECT` values, filled with chained setters and then handed to
`FABRIC::Node_Root` / `FABRIC::Node_Open`.

Building a module conceptually has one phase: **compile the SDK sources plus your
module source into a single standalone `.wasm`** with Emscripten. There is no
CMake, no dependency tree, and no static library. The only external input is the
ABI header from the sibling **SneezeSDK** repository.

The build output is **platform independent**. One `.wasm` file runs on Windows,
macOS, and Linux hosts, so you do not produce per-platform artifacts.

---

## Documentation

This README covers building and the full C++ API surface. Two other bodies of
documentation exist:

- **The SDK reference docs** - the cross-language API manual lives in the sibling
  **SneezeSDK** repository under `docs/`. Start at `docs/README.md`, then
  `docs/incorporating-the-abi.md` (how a guest SDK consumes the ABI header), and
  `docs/api/*.md` - one page per class (`CONSOLE`, `STORAGE`, `DATA`, `SERVICE`,
  `MAPOBJECT`, `FABRIC`, `NODE`, `MOMENT`, `CHRONO`, `PERFORMANCE`, `TIMER`,
  `INSTANCE`, `SNAPSHOT`, `LOCATION`, `RESOURCE`, `CONTAINER`, `SIGNATURE`,
  `AGENT`, `MODULE`, `SCENE`). That manual carries the semantics; this README
  lists the C++ spelling of every call.
- **The canonical ABI** - `sneeze_abi.h` in the **SneezeSDK** repository is the
  contract between guest and host. Every type, enum, and wire struct this SDK
  exposes comes from there. The ABI wins if this README ever drifts.

---

## Prerequisites

You need the following installed before building. Open a terminal and check each one:

| Tool | Purpose | Check command | Minimum version |
|------|---------|---------------|-----------------|
| **Git** | Clones this repo and the sibling ABI repo | `git --version` | any |
| **Emscripten SDK** | Provides `em++`, the only compiler used here | `em++ --version` | any current emsdk release |
| **Python 3** | Required by `emsdk` itself to install and activate the toolchain ^1 | `python3 --version` (Linux/macOS) or `python --version` (Windows) | 3.10 |
| **SneezeSDK** (sibling clone) | Supplies the canonical ABI header `sneeze_abi.h` ^2 | `test -f ../SneezeSDK/include/sneeze_abi.h` (Linux/macOS) or `dir ..\SneezeSDK\include\sneeze_abi.h` (Windows) | same `main` revision as this repo |
| **Make** (optional) | Only for the convenience `Makefile`; the documented builds call `em++` directly | `make --version` | any |

^1 Python is a **build-time** requirement of `emsdk`, not a runtime one - no
Python runs inside the module. `emsdk` refuses to install on Python older than
3.10. On macOS the Xcode-provided `/usr/bin/python3` is often 3.9 and too old;
see [Python 3](#python-3).

^2 This repository does **not** vendor `sneeze_abi.h`. Its own `include/`
directory contains only `sneeze.h`. Seeing just that one file is correct and
expected - see [SneezeSDK (ABI header)](#sneezesdk-abi-header).

If all checks print a version, skip ahead to [Quick Start](#quick-start).
Otherwise, install what is missing:

---

### Git

- **Windows:** Download from [git-scm.com](https://git-scm.com/). Accept defaults. When asked about PATH, choose "Git from the command line and also from 3rd-party software."
- **Linux:** `sudo apt install git` (Debian/Ubuntu) or `sudo dnf install git` (Fedora)
- **macOS:** `xcode-select --install`

---

### Emscripten SDK

Emscripten is the only compiler toolchain used here. The build invokes `em++`
directly - there is no CMake step. (`em++` is the C++ driver; `emcc` from the
same install compiles C.)

Install, activate, then load the environment. **`install` must run before
`activate`**; activating alone fails with "tool is not installed and therefore
cannot be activated".

```bash
git clone https://github.com/emscripten-core/emsdk.git
cd emsdk
./emsdk install latest
./emsdk activate latest
```

Then load it into your shell:

- **Linux / macOS:** `source ./emsdk_env.sh` in every new terminal. To persist, append it to your shell profile: `echo 'source "<path-to-emsdk>/emsdk_env.sh"' >> ~/.zprofile` (zsh) or `~/.bashrc` (bash).
- **Windows:** run `emsdk_env.bat` (cmd) or `emsdk_env.ps1` (PowerShell) in the shell where you build, or add the activated SDK to PATH permanently as the emsdk docs describe.

Verify with **`em++ -v`** - the plain command, not `./em++`. There is no `em++`
script in the emsdk root; `emsdk_env` puts the real one (under
`emsdk/upstream/emscripten/`) on your PATH.

---

### Python 3

`emsdk` runs on Python and requires **3.10 or newer**. Nothing in the built
module uses Python.

- **Windows:** Download from [python.org](https://www.python.org/downloads/). During installation, check **"Add python.exe to PATH"**. You may also need to disable the Windows Store alias: **Settings > Apps > Advanced app settings > App execution aliases** - turn off `python.exe` and `python3.exe`.
- **Linux:** `sudo apt install python3` (Debian/Ubuntu) or `sudo dnf install python3` (Fedora). Usually pre-installed.
- **macOS:** `brew install python3` (requires [Homebrew](https://brew.sh/)) or download from [python.org](https://www.python.org/downloads/).

On macOS, `which python3` often resolves to Xcode's `/usr/bin/python3`, which
can be 3.9 and too old for `emsdk` even when a newer Homebrew Python is
installed. Put Homebrew ahead of it on PATH, or point `emsdk` at it directly:

```bash
export PATH="/opt/homebrew/bin:$PATH"          # Apple Silicon Homebrew prefix
export EMSDK_PYTHON="$(brew --prefix python@3.14)/bin/python3"
```

On Apple Silicon, install Homebrew packages natively - `brew` run under Rosetta
against the ARM prefix (`/opt/homebrew`) fails with "Cannot install under
Rosetta 2 in ARM default prefix". Prefix the command if needed:
`arch -arm64 brew install python@3.14`.

---

### SneezeSDK (ABI header)

`sneeze.h` opens with `#include "sneeze_abi.h"`, and that header ships in a
**separate repository**. Clone **SneezeSDK** *beside* this tree (same parent
directory), never inside it:

```
<parent>/                     wherever you keep your clones (any path, any name)
+-- SneezeSDK/                canonical ABI
|   +-- include/
|       +-- sneeze_abi.h      <-- the required header
+-- SneezeSDK_CPP/            this repo
    +-- include/
    |   +-- sneeze.h          <-- the only header here, by design
    +-- examples/cppstool/    <-- run em++ from here
```

Clone it once (from any directory that will become `<parent>`):

```bash
cd <parent>
git clone https://github.com/MetaversalCorp/SneezeSDK.git SneezeSDK
```

**SneezeSDK_C**, **SneezeSDK_CS**, **SneezeSDK_Rust**, and the **Sneeze** engine
repo are different trees. None of them supplies `sneeze_abi.h` for this build.

Keep **SneezeSDK** and **SneezeSDK_CPP** on the **same branch** (normally
`main`). The ABI and this SDK move together, and a stale ABI produces compile
errors that look unrelated to versioning - see
[Keeping the ABI in sync](#keeping-the-abi-in-sync).

---

## Quick Start

There is one command. Run it **from `examples/cppstool`** - every path in it is
relative to that directory, so running from the repo root fails with "No such
file or directory" on the first source file.

`em++` is identical on every platform; only the shell's line-continuation
character differs (`^` in Windows `cmd`, `` ` `` in PowerShell, `\` in bash).
The single-line forms below sidestep that entirely.

### Windows (PowerShell)

```powershell
cd examples\cppstool
New-Item -ItemType Directory -Force wasm | Out-Null
em++ -std=c++17 -Os -Wno-address-of-packed-member -I..\..\include -I..\..\src -I..\..\..\SneezeSDK\include -sSTANDALONE_WASM -sWASM_BIGINT --no-entry -sERROR_ON_UNDEFINED_SYMBOLS=0 -sMALLOC=emmalloc ..\..\src\sneeze_ffi.cpp ..\..\src\sneeze_json.cpp ..\..\src\sneeze_snapshot.cpp ..\..\src\sneeze_mapobject.cpp ..\..\src\sneeze_objects.cpp ..\..\src\sneeze_moment.cpp ..\..\src\sneeze_instance.cpp src\module.cpp -o wasm\module_cpp.wasm
```

### Windows (`cmd`)

```bat
cd examples\cppstool
if not exist wasm mkdir wasm
em++ -std=c++17 -Os -Wno-address-of-packed-member ^
     -I..\..\include -I..\..\src -I..\..\..\SneezeSDK\include ^
     -sSTANDALONE_WASM -sWASM_BIGINT --no-entry ^
     -sERROR_ON_UNDEFINED_SYMBOLS=0 -sMALLOC=emmalloc ^
     ..\..\src\sneeze_ffi.cpp ..\..\src\sneeze_json.cpp ..\..\src\sneeze_snapshot.cpp ^
     ..\..\src\sneeze_mapobject.cpp ..\..\src\sneeze_objects.cpp ..\..\src\sneeze_moment.cpp ..\..\src\sneeze_instance.cpp ^
     src\module.cpp -o wasm\module_cpp.wasm
```

### macOS / Linux (`bash`)

```bash
cd examples/cppstool
mkdir -p wasm
em++ -std=c++17 -Os -Wno-address-of-packed-member \
     -I../../include -I../../src -I../../../SneezeSDK/include \
     -sSTANDALONE_WASM -sWASM_BIGINT --no-entry \
     -sERROR_ON_UNDEFINED_SYMBOLS=0 -sMALLOC=emmalloc \
     ../../src/sneeze_ffi.cpp ../../src/sneeze_json.cpp ../../src/sneeze_snapshot.cpp \
     ../../src/sneeze_mapobject.cpp ../../src/sneeze_objects.cpp ../../src/sneeze_moment.cpp ../../src/sneeze_instance.cpp \
     src/module.cpp -o wasm/module_cpp.wasm
```

All three write the same artifact: **`examples/cppstool/wasm/module_cpp.wasm`**.
macOS and Linux do not need separate builds - WebAssembly is platform neutral.

### Build flags

| Flag | Why it is there |
|------|-----------------|
| `-I../../include` | Finds `sneeze.h` (this repo) |
| `-I../../src` | Finds the SDK's internal headers (`sneeze_ffi.h`, `sneeze_json.h`, `sneeze_snapshot.h`) |
| `-I../../../SneezeSDK/include` | Finds the canonical ABI header `sneeze_abi.h` in the sibling repo |
| `-std=c++17` | The SDK sources are C++17 (`std::optional`, `if constexpr`, inline statics) |
| `-Os` | Optimize for size - guest modules are fetched over the network |
| `-Wno-address-of-packed-member` | `SNEEZE_ABI_MAPOBJECT` is deliberately byte-packed (its layout *is* the wire format); unaligned field access is fine on wasm |
| `-sSTANDALONE_WASM` | Emit a plain `.wasm` with no JavaScript glue |
| `--no-entry` | Reactor module: no `main`; the engine drives the lifecycle exports |
| `-sWASM_BIGINT` | Keeps the ABI's `i64` values (fabric index, node index, the `Call` return) native across the boundary instead of splitting them into pairs |
| `-sERROR_ON_UNDEFINED_SYMBOLS=0` | Leaves `Sneeze.Call` as an unresolved import the host supplies |
| `-sMALLOC=emmalloc` | Small allocator, appropriate for a guest module |

Exceptions and RTTI are not used by the SDK. Emscripten disables exceptions by
default, and the SDK compiles clean that way; do not add `-fexceptions` unless
your own module needs it.

### The optional Makefile

`Makefile` at the repo root wraps the same `em++` invocation. It expects the ABI
include path via `SNEEZE_ABI_INCLUDE` and writes `build/module_cpp.wasm`:

```bash
make SNEEZE_ABI_INCLUDE=<path-to-SneezeSDK>/include
```

The documented, supported path is the direct `em++` command above. The
`Makefile` is a convenience and its `EXAMPLE` variable may not point at the
example you want.

---

## Verifying the Build

A correct module imports **exactly one** symbol and exports **seven**. Inspect it
with any WebAssembly disassembler - `wasm-dis` (Binaryen, shipped with emsdk
under `upstream/bin/`) or `wasm-objdump` (WABT):

```bash
wasm-dis wasm/module_cpp.wasm -o module.wat
wasm-objdump -x wasm/module_cpp.wasm
```

What you should see:

| Kind | Name | Purpose |
|------|------|---------|
| import | `Sneeze.Call` | The single guest -> host crossover; the host supplies it |
| export | `Alloc` | Host allocates guest memory (to place the Open snapshot and event packets) |
| export | `Free` | Host releases guest memory it allocated |
| export | `Notify` | Host -> guest event entry point; decodes the packet and dispatches to `INSTANCE::Timer` |
| export | `Init` | Module loaded, before any fabric; calls `INSTANCE::Init` |
| export | `Open` | A fabric opened; loads the snapshot, acquires the `HOST*`, calls `INSTANCE::Open` |
| export | `Close` | A fabric closed; calls `INSTANCE::Close`, then releases the `HOST*` |
| export | `Shutdown` | Module unloading; calls `INSTANCE::Shutdown` |

The names are unmangled because `SNEEZE_INSTANCE` declares each thunk
`extern "C"` with an explicit `__attribute__ ((export_name (...)))`.

Emscripten also emits `memory`, `_initialize`, and a few `emscripten_stack_*`
helpers. Those are harmless - the engine looks up only the seven names above.
See [Runtime initialization](#runtime-initialization) for why `_initialize` is
never called by the engine.

---

## The cppstool example

`examples/cppstool` is the C++ version of the "single stool" fabric: a spatial
fabric that puts one 3D model on screen. It is the smallest complete example -
a guest module, its manifest, and the model it draws.

```
examples/cppstool/
+-- cppwasm.json            the spatial fabric (the scene, as data)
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
   void Open (SNEEZE::HOST* pHost) override
   {
      SNEEZE::SNEEZE_ABI_MAPOBJECT pRoot = SNEEZE::SNEEZE_ABI_MAPOBJECT::Physical ();
      SNEEZE::NODE                 pNode;

      pHost->Console ().Log ("hello from wasm");

      pRoot.Name ("Stool").Reference ("assets/Stool.glb");

      pNode = pHost->Fabric ().Node_Root (pRoot);

      if (pNode.IsValid ())
      {
         pNode.Scale_Set (2.0);
      }
   }
};

SNEEZE_INSTANCE (MY_MODULE);
```

You never write the raw ABI exports (`Alloc`, `Free`, `Open`, ...) -
`SNEEZE_INSTANCE` emits them and routes `Open` to your `INSTANCE::Open`. The
builder is a plain value: it is destroyed with the enclosing scope, so there is
no counterpart to the C SDK's `MapObject_Free`.

### The fabric

`cppwasm.json` is the scene as data. It names the container, lists the modules to
run, and carries an (empty here) `Data` block:

```json
{
   "Container": "example-cppwasm",
   "Services": [],
   "Modules": [
      { "sUrl": "wasm/module_cpp.wasm" },
      { "sUrl": "wasm/testapi.wasm" }
   ],
   "Data": {
   }
}
```

The engine loads each module in turn. `module_cpp.wasm` runs the code above to
build the scene; `testapi.wasm` is a separate API-exercise module that draws
nothing (it logs a `testapi:` console group). The model address in the module
(`assets/Stool.glb`) is relative to the fabric, so `Stool.glb` sits under
`assets/` beside `cppwasm.json`.

**`Modules` is an array of objects, one per module** - exactly as shown above.
Do not repeat `sUrl` inside a single object to load two modules: JSON keeps only
the last duplicate key, so this silently loads `testapi.wasm` alone and you get
an empty scene.

```json
"Modules": [
   { "sUrl": "wasm/module_cpp.wasm" },
   { "sUrl": "wasm/testapi.wasm" }
]
```

Each module is fetched and opened against the same fabric and receives the same
snapshot. Only modules that actually call `FABRIC::Node_*` add visible geometry;
a module that just logs or exercises APIs draws nothing on its own.

### Running it

The browser loads a fabric from the network, not from local disk. Upload
`cppwasm.json`, `wasm/module_cpp.wasm`, and `assets/Stool.glb` to a web server
**keeping the same relative layout** (the manifest's `sUrl` values and the
module's `assets/Stool.glb` reference are both fabric-relative), then open the
**fabric's** URL in the browser.

Navigate to the manifest, not the module: opening the `.wasm` URL directly makes
the engine try to parse binary as a manifest and it logs
`Failed to parse MSF from <url>`.

On load the engine logs the instantiation and the export lookup, so a successful
run looks roughly like:

```
INFO: WASM_INSTANCE Instantiated [https://<host>/wasm/module_cpp.wasm]
      (exports: Init=1 Shutdown=1 Open=1 Close=1)
```

followed by your `Console ().Log` line. Anything logged as `Open trapped` or
`Failed to load WASM` after that points at [Troubleshooting](#troubleshooting).

---

## Class reference

Semantics live in the sibling **SneezeSDK** repository under `docs/api/` (one page
per class). Only the C++ signatures are given here, grouped in the order they
appear in `include/sneeze.h`. Everything lives in namespace `SNEEZE`.

Three handle types recur throughout:

| Type | Form | Meaning |
|------|------|---------|
| `HOST*` | pointer | The SDK root handle, one per fabric, stable from `Open` to `Close`. The engine owns it; never delete it. |
| `NODE` | 64-bit value | A live scene node's composed object index (16-bit class + 48-bit index), wrapped in a class. |
| `SNEEZE_ABI_MAPOBJECT` | 528-byte value | A guest-local map-object builder held by value. No explicit free - it dies with its scope. |

**Memory:** methods returning `std::string` hand back an owned copy. Methods
returning `std::optional<std::string>` yield `std::nullopt` for a missing value.
Snapshot getters returning `const char*` return a stable pointer owned by the
SDK, valid until the next `Open`, never null (a missing field yields an empty
string).

### SDK version

This SDK's own release version, from `include/sneeze_version.h`. Distinct from
`SNEEZE_ABI_VERSION` (declared in `sneeze_abi.h`), which versions the wire
framing and moves only on a breaking packet-format change. See
[Versioning](#versioning).

```cpp
const char* SNEEZE::getSDKVersion ();    // "0.2.0" - a literal, never free it

#define SNEEZE_SDK_VERSION_MAJOR   0
#define SNEEZE_SDK_VERSION_MINOR   1
#define SNEEZE_SDK_VERSION_PATCH   0
#define SNEEZE_SDK_VERSION_STRING  "0.2.0"
```

### INSTANCE

See SneezeSDK `docs/api/INSTANCE.md`. Subclass it, override any subset (each has
a do-nothing default), and place `SNEEZE_INSTANCE (YOUR_TYPE)` once in the
module's translation unit. Because one WASM instance can serve several fabrics,
key any per-fabric state you retain by the `HOST*` itself (or `HOST::Index ()`).

```cpp
class INSTANCE
{
public:
   virtual ~INSTANCE ();

   virtual void Init     ();
   virtual void Open     (HOST* pHost);
   virtual void Close    (HOST* pHost);
   virtual void Shutdown ();
   virtual void Timer    (HOST* pHost, uint64_t twTimerIx, uint64_t qwParam);
   virtual void Request  (HOST* pHost, REQUEST pRequest, bool bSuccess);

   virtual void Socket_Opened   (HOST* pHost, SOCKET pSocket);
   virtual void Socket_Received (HOST* pHost, SOCKET pSocket, bool bBinary, int64_t nSize);
   virtual void Socket_Failed   (HOST* pHost, SOCKET pSocket);
   virtual void Socket_Closed   (HOST* pHost, SOCKET pSocket, int32_t wCode, bool bClean);
};
```

### HOST

The root handle: every subsystem view is reached through it. `Location ()`
returns a value; `Resource ()`, `Signature ()`, `Agent ()`, `Container ()`, and
`Modules ()` return references into the parsed snapshot.

```cpp
uint64_t Index () const;

CONSOLE     Console     () const;
STORAGE     Storage     () const;
SCENE       Scene       () const;
FABRIC      Fabric      () const;
DATA        Data        () const;
SERVICES    Services    () const;
CHRONO      Chrono      () const;
PERFORMANCE Performance () const;
TIMER       Timer       () const;
NETWORK     Network     () const;

LOCATION                   Location  () const;
const RESOURCE&            Resource  () const;
const SIGNATURE&           Signature () const;
const AGENT&               Agent     () const;
const CONTAINER&           Container () const;
const std::vector<MODULE>& Modules   () const;
```

### CONSOLE

See SneezeSDK `docs/api/CONSOLE.md`. Reached with `pHost->Console ()`.

```cpp
void Log             (const char* sText) const;
void Debug           (const char* sText) const;
void Info            (const char* sText) const;
void Warn            (const char* sText) const;
void Error           (const char* sText) const;
void Group           (const char* sText) const;
void Group_Collapsed (const char* sText) const;
void Count           (const char* sText) const;
void Count_Reset     (const char* sText) const;
void Time            (const char* sText) const;
void Time_End        (const char* sText) const;
void Time_Log        (const char* sText) const;
void Assert          (bool bCondition, const char* sText) const;
void Group_End       () const;
```

### STORAGE

See SneezeSDK `docs/api/STORAGE.md`. An empty path (`""`) addresses the scope's
whole root document.

```cpp
bool                       Has    (eSNEEZE_ABI_SILO_SCOPE eScope, const char* sPath) const;
std::optional<std::string> Get    (eSNEEZE_ABI_SILO_SCOPE eScope, const char* sPath) const;
bool                       Set    (eSNEEZE_ABI_SILO_SCOPE eScope, const char* sPath, const char* sJson) const;
bool                       Remove (eSNEEZE_ABI_SILO_SCOPE eScope, const char* sPath) const;
```

### DATA

See SneezeSDK `docs/api/DATA.md`. The immutable analog of storage: `Has` and
`Get` only, no scope.

```cpp
bool                       Has (const char* sPath) const;
std::optional<std::string> Get (const char* sPath) const;
```

### SERVICES

See SneezeSDK `docs/api/SERVICE.md`. Read-only and on-demand, keyed by service
name. `Get` returns the named service's whole JSON object as text for the module
to parse itself.

```cpp
bool                       Has (const char* sName) const;
std::optional<std::string> Get (const char* sName) const;
```

### SNEEZE_ABI_MAPOBJECT (builder)

See SneezeSDK `docs/api/MAPOBJECT.md`. A static class factory returns a value;
the setters return `*this` so they chain; hand the finished object to
`FABRIC::Node_Root` / `FABRIC::Node_Open`. `dwColor` is `0xRRGGBB`, packed into
`fColor`'s bits.

```cpp
static constexpr size_t SIZE = SNEEZE_ABI_MAPOBJECT_SIZE;

static SNEEZE_ABI_MAPOBJECT New         (uint16_t wClass);
static SNEEZE_ABI_MAPOBJECT Root        ();
static SNEEZE_ABI_MAPOBJECT Celestial   ();
static SNEEZE_ABI_MAPOBJECT Terrestrial ();
static SNEEZE_ABI_MAPOBJECT Physical    ();
static SNEEZE_ABI_MAPOBJECT Panel       ();
static SNEEZE_ABI_MAPOBJECT Light       ();

SNEEZE_ABI_MAPOBJECT& Parent     (uint16_t wClass, uint64_t twObjectIx);
SNEEZE_ABI_MAPOBJECT& ObjectIx   (uint64_t twObjectIx);
SNEEZE_ABI_MAPOBJECT& Name       (const char* sName);
SNEEZE_ABI_MAPOBJECT& Reference  (const char* sReference);
SNEEZE_ABI_MAPOBJECT& Type       (uint8_t bType);
SNEEZE_ABI_MAPOBJECT& Subtype    (uint8_t bSubtype);
SNEEZE_ABI_MAPOBJECT& Position   (double dX, double dY, double dZ);
SNEEZE_ABI_MAPOBJECT& Rotation   (double dX, double dY, double dZ, double dW);
SNEEZE_ABI_MAPOBJECT& Scale      (double dScale);
SNEEZE_ABI_MAPOBJECT& Scale_Axes (double dX, double dY, double dZ);
SNEEZE_ABI_MAPOBJECT& Bound      (double dX, double dY, double dZ);
SNEEZE_ABI_MAPOBJECT& Orbit      (double dA, double dB, int64_t tmPeriod, int64_t tmOrigin);

SNEEZE_ABI_MAPOBJECT& Properties_Celestial (float fMass, float fGravity, uint32_t dwColor, float fBrightness, float fReflectivity);
SNEEZE_ABI_MAPOBJECT& Properties_Light     (float fOpeningAngle, float fFalloffAngle, uint32_t dwColor, float fBrightness);

uint64_t       Composed_Parent () const;
const uint8_t* Pointer         () const;
```

### FABRIC

See SneezeSDK `docs/api/FABRIC.md`. The first two calls hand the fabric to a
browser-assigned map service (after which the module no longer mutates its nodes
directly). `MAP_SERVICE` is a typedef of `SNEEZE_ABI_MAP_SERVICE`.

```cpp
bool Node_Map_Service    (const MAP_SERVICE& service) const;
bool Node_Map_Service_Ex (const char* sName) const;

NODE Node_Map_Data (const char* sPath) const;
NODE Node_Root     (const SNEEZE_ABI_MAPOBJECT& pObject) const;
NODE Node_Open     (const SNEEZE_ABI_MAPOBJECT& pObject) const;
bool Node_Close    (NODE pNode) const;
```

### NODE

See SneezeSDK `docs/api/NODE.md`. `Composed` / `Class` / `ObjectIx` / `IsValid`
are pure guest-side reads of the handle (`IsValid` is `false` only when the
creating call failed).

```cpp
NODE ();
explicit NODE (uint64_t qwComposed);

uint64_t Composed () const;
uint16_t Class    () const;
uint64_t ObjectIx () const;
bool     IsValid  () const;

void Position_Set   (double dX, double dY, double dZ) const;
void Rotation_Set   (double dX, double dY, double dZ, double dW) const;
void Scale_Set      (double dScale) const;
void Scale_Axes_Set (double dX, double dY, double dZ) const;
void Bound_Set      (double dX, double dY, double dZ) const;
void Name_Set       (const char* sName) const;
void Resource_Set   (const char* sUrl) const;
void Panel_Set      (const char* sRml) const;
```

`Position`, `Rotation`, `Scale`, `Scale_Axes`, `Bound`, `Name`, `Resource`, and `Panel` are setters only. They remain so a module written against those names still builds, and each is scheduled for removal. Both names send the original ABI method number. Reads are `Position_Get`, `Rotation_Get`, `Scale_Get`, `Scale_Axes_Get`, `Bound_Get`, `Name_Get`, `Resource_Get`, and `Panel_Get`.

### MOMENT

See SneezeSDK `docs/api/MOMENT.md`. A 44-byte guest-resident value held by value.
A default-constructed MOMENT (`IsValid () == false`) is the invalid sentinel.
Getters read cached fields with no host crossing; setters re-cross (the host owns
all civil normalization) and rewrite the struct in place, matching JavaScript
`Date`'s mutable semantics.

```cpp
static constexpr size_t SIZE = SNEEZE_ABI_MOMENT_SIZE;

MOMENT ();                                             // zeroed invalid sentinel

static MOMENT From_Time  (int64_t tm);                 // 1/64 s since 1601, UTC
static MOMENT From_Date  (int64_t dt);                 // Unix ms, UTC
static MOMENT From_Parts (int32_t nYear, int32_t nMonth, int32_t nDay, int32_t nHour, int32_t nMinute, int32_t nSecond, eSNEEZE_ABI_CHRONO_ZONE eZone);
static MOMENT Parse      (const char* sText, eSNEEZE_ABI_CHRONO_ZONE eZone);

bool    IsValid     () const;
int64_t Time        () const;
int64_t Date        () const;
int32_t Zone_Offset () const;                          // local offset from UTC, minutes

// Local calendar accessors (JS getFullYear/getMonth/... family)
int32_t Year () const;  int32_t Month  () const;  int32_t Day    () const;
int32_t Weekday () const;  int32_t Hour () const;  int32_t Minute () const;
int32_t Second () const;  int32_t Milli () const;  int32_t Tick  () const;

// UTC calendar accessors (JS getUTCFullYear/... family)
int32_t Year_Utc () const;  int32_t Month_Utc  () const;  int32_t Day_Utc    () const;
int32_t Weekday_Utc () const;  int32_t Hour_Utc () const;  int32_t Minute_Utc () const;
int32_t Second_Utc () const;  int32_t Milli_Utc () const;  int32_t Tick_Utc   () const;

// Local mutators (JS set* family)
void Year_Set   (int32_t nYear);    void Month_Set  (int32_t nMonth);
void Day_Set    (int32_t nDay);     void Hour_Set   (int32_t nHour);
void Minute_Set (int32_t nMinute);  void Second_Set (int32_t nSecond);
void Milli_Set  (int32_t nMilli);   void Tick_Set   (int32_t nTick);

// UTC mutators (JS setUTC* family)
void Year_Utc_Set   (int32_t nYear);    void Month_Utc_Set  (int32_t nMonth);
void Day_Utc_Set    (int32_t nDay);     void Hour_Utc_Set   (int32_t nHour);
void Minute_Utc_Set (int32_t nMinute);  void Second_Utc_Set (int32_t nSecond);
void Milli_Utc_Set  (int32_t nMilli);   void Tick_Utc_Set   (int32_t nTick);

void Date_Set (int64_t dt);                            // whole instant (JS setTime)

std::string String_Iso () const;                       // JS toISOString
std::string Json       () const;                       // JS toJSON
std::string Format     (eSNEEZE_ABI_CHRONO_ZONE eZone, const char* sSpec) const;
std::string String     () const;                       // JS toString (local)
std::string String_Utc () const;                       // JS toUTCString

const uint8_t* Pointer () const;
```

### CHRONO

See SneezeSDK `docs/api/CHRONO.md`. Bare scalars skip the struct; `Now` fills a
fresh MOMENT.

```cpp
int64_t Time () const;                                 // 1/64 s since 1601, UTC
int64_t Date () const;                                 // Unix ms, UTC
MOMENT  Now  () const;
```

### PERFORMANCE

See SneezeSDK `docs/api/PERFORMANCE.md`. `Now` is a 100 ns count since a
per-fabric origin; `Origin` is the wall MOMENT at t0.

```cpp
int64_t Now    () const;
MOMENT  Origin () const;
```

### TIMER

See SneezeSDK `docs/api/TIMER.md`. Both arming calls return a `twTimerIx` (0 =
failure) and echo `qwParam` on the fire delivered to `INSTANCE::Timer`. `nValue`
is interpreted per `eUnit` (ticks 1/64 s, ms, Hertz).

```cpp
uint64_t Set      (int32_t nValue, eSNEEZE_ABI_TIMER_UNIT eUnit, uint64_t qwParam) const;
uint64_t Interval (int32_t nValue, eSNEEZE_ABI_TIMER_UNIT eUnit, uint64_t qwParam) const;
bool     Clear    (uint64_t twTimerIx) const;
```

### NETWORK

See SneezeSDK `docs/api/NETWORK.md`. Opens one HTTP exchange as a `REQUEST`. The
URL is resolved host-side against the fabric's own URL, so `"api/state"` means
the fabric's folder. The `_Ex` form pins the response to a subresource-integrity
hash (`"sha256-<hex>"`). Check `REQUEST::IsValid` - an invalid handle means the
host refused the open.

It also opens one WebSocket connection as a `SOCKET`. A socket URL is **not**
resolved - it must be an absolute `ws://` or `wss://` URL, the rule the browser's
`WebSocket` constructor applies. The `_Ex` form offers subprotocols,
comma-separated in order of preference.

```cpp
REQUEST Request_Open    (eSNEEZE_ABI_REQUEST_VERB eVerb, const char* sUrl) const;
REQUEST Request_Open_Ex (eSNEEZE_ABI_REQUEST_VERB eVerb, const char* sUrl, const char* sIntegrity) const;

SOCKET  Socket_Open     (const char* sUrl) const;
SOCKET  Socket_Open_Ex  (const char* sUrl, const char* sProtocol) const;
```

### REQUEST

See SneezeSDK `docs/api/REQUEST.md`. An `XMLHttpRequest` analog: configure, send,
then read the answer from `INSTANCE::Request`. Configuration must precede the
send, the send happens once per handle, and `Close` is the mirror of
`Request_Open` - the guest owns the handle, so an unclosed request keeps its
response buffered host-side for the fabric's life.

`bSuccess` on the callback is **not** the HTTP status: a 404 arrives with
`bSuccess` true and `Status () == 404`. Only a transport failure (DNS,
connection, timeout, failed integrity check, oversized body) sets it false, and
then `Error ()` says why. A `GET` is cached; every other verb is not.

```cpp
uint64_t Index   () const;
bool     IsValid () const;

bool Header_Set  (const char* sName, const char* sValue) const;
bool Timeout_Set (int32_t nMilli) const;

bool Send       () const;
bool Send_Text  (const char* sText) const;
bool Send_Bytes (const uint8_t* aByte, int32_t nSize) const;

bool Abort () const;
bool Close () const;

eSNEEZE_ABI_REQUEST_STATE State        () const;
int32_t                   Status       () const;
std::string               Status_Text  () const;
std::string               Url          () const;
std::string               Header       (const char* sName) const;
std::string               Header_All   () const;
std::vector<uint8_t>      Body         () const;
std::string               Text         () const;
int64_t                   Size         () const;
std::string               Content_Type () const;
std::string               Error        () const;
bool                      IsCached     () const;
```

```cpp
void Open (SNEEZE::HOST* pHost) override
{
   SNEEZE::REQUEST pRequest = pHost->Network ().Request_Open (SNEEZE::kSNEEZE_ABI_REQUEST_VERB_GET, "api/state");

   pRequest.Send ();
}

void Request (SNEEZE::HOST* pHost, SNEEZE::REQUEST pRequest, bool bSuccess) override
{
   if (bSuccess  &&  pRequest.Status () == 200) pHost->Console ().Log (pRequest.Text ().c_str ());

   pRequest.Close ();
}
```

### SOCKET

See SneezeSDK `docs/api/SOCKET.md`. A `WebSocket` analog, driven by four
callbacks rather than one. Three things differ from a request. You cannot send
until `INSTANCE::Socket_Opened` fires. Every `INSTANCE::Socket_Received` owes a
`Recv` - the callback says a message is waiting and how big it is, not what it
holds, and a message you never take stays queued until the bounded queue overflows
(after which messages are dropped and `Error ()` says so). And two calls end a
socket: `Close` ends the connection and leaves the handle readable, while `Free`
is the mirror of `Socket_Open` and retires the handle.

`INSTANCE::Socket_Failed` is always followed by `INSTANCE::Socket_Closed` with
code 1006, because a failure means no closing handshake happened.

```cpp
uint64_t Index   () const;
bool     IsValid () const;

bool Send_Text  (const char* sText) const;
bool Send_Bytes (const uint8_t* aByte, int32_t nSize) const;

std::vector<uint8_t> Recv      () const;
std::string          Recv_Text () const;

bool Close () const;
bool Close (int32_t wCode, const char* sReason) const;
bool Free  () const;

eSNEEZE_ABI_SOCKET_STATE State    () const;
int64_t                  Buffered () const;
std::string              Url      () const;
std::string              Protocol () const;
std::string              Error    () const;
```

```cpp
void Open (SNEEZE::HOST* pHost) override
{
   pHost->Network ().Socket_Open ("wss://example.com/chat");
}

void Socket_Opened (SNEEZE::HOST* pHost, SNEEZE::SOCKET pSocket) override
{
   pSocket.Send_Text ("{\"join\":\"lobby\"}");
}

void Socket_Received (SNEEZE::HOST* pHost, SNEEZE::SOCKET pSocket, bool bBinary, int64_t nSize) override
{
   pHost->Console ().Log (pSocket.Recv_Text ().c_str ());
}

void Socket_Closed (SNEEZE::HOST* pHost, SNEEZE::SOCKET pSocket, int32_t wCode, bool bClean) override
{
   pSocket.Free ();
}
```

### Snapshot views

See SneezeSDK `docs/api/SNAPSHOT.md`. Parsed once, privately, before
`INSTANCE::Open` runs. `const char*` getters return stable pointers valid until
the next `Open`; a missing field yields an empty string, never null.

```cpp
// LOCATION - see docs/api/LOCATION.md (pHost->Location ())
static LOCATION New (const char* sUrl);
const char* Href     () const;
const char* Protocol () const;
const char* Host     () const;
const char* Pathname () const;
std::string Origin   () const;

// RESOURCE - see docs/api/RESOURCE.md (pHost->Resource ())
uint64_t    Id   () const;
const char* Name () const;

// CONTAINER - see docs/api/CONTAINER.md (Trust is an eSNEEZE_ABI_TRUST value)
const char* Name                () const;
const char* Organization        () const;
const char* OrganizationHash    () const;
const char* Persona             () const;
const char* PersonaHash         () const;
const char* Fingerprint         () const;
int32_t     Trust               () const;
std::string DisplayName         () const;
std::string DisplayOrganization () const;

// SIGNATURE - see docs/api/SIGNATURE.md
const char* Algorithm      () const;
bool        IsValid        () const;
bool        IsChainTrusted () const;
bool        IsChainExpired () const;

// AGENT - see docs/api/AGENT.md
const char* Browser_Name    () const;
const char* Browser_Version () const;
const char* Engine_Name     () const;
const char* Engine_Version  () const;
const char* Platform        () const;
const char* Language        () const;

// MODULE - see docs/api/MODULE.md (pHost->Modules () is a std::vector<MODULE>)
const char* Url  () const;
const char* Hash () const;
```

### SCENE (reserved)

See SneezeSDK `docs/api/SCENE.md`. `HOST::Scene ()` exists and returns a view,
but its scene-global state methods (the ambient / directional / background
get-set pairs) are not implemented yet.

---

## Rebuilding After Code Changes

There is no incremental build and no build cache. Every build is a single `em++`
invocation that compiles all seven SDK sources plus your module and links them.
A full rebuild takes seconds, so just re-run the
[Quick Start](#quick-start) command whenever any of these change:

- your module source (`examples/cppstool/src/module.cpp` or your own)
- any SDK source under `src/`
- `include/sneeze.h` or `include/sneeze_version.h`
- the sibling `SneezeSDK/include/sneeze_abi.h`

**Always redeploy after rebuilding.** A stale `.wasm` on the CDN is
indistinguishable from a code bug at load time - see
[Runtime initialization](#runtime-initialization).

---

## Versioning

Two versions travel with a module, on separate axes:

| Version | Declared in | Meaning | Moves when |
|---------|-------------|---------|------------|
| `SNEEZE_SDK_VERSION_*` | `include/sneeze_version.h` (this repo) | The release version of this C++ binding | This SDK cuts a release |
| `SNEEZE_ABI_VERSION` | `sneeze_abi.h` (sibling **SneezeSDK**) | The wire-framing version | The packet format breaks - never for adding a method |

### Reading it

`sneeze.h` pulls in `sneeze_version.h`, so a module needs no extra include:

```cpp
#include "sneeze.h"

class MY_MODULE : public SNEEZE::INSTANCE
{
public:
   void Open (SNEEZE::HOST* pHost) override
   {
      pHost->Console ().Log (SNEEZE::getSDKVersion ());   // "0.2.0"

#if SNEEZE_SDK_VERSION_MAJOR >= 1
      // compile-time branch on the SDK release
#endif
   }
};
```

`getSDKVersion` returns a string literal with static storage - do not free it.

### Setting it

The `VERSION` file at the repo root is the human-facing source of truth, and
`include/sneeze_version.h` mirrors it. **Bump both together when you cut a
release.** Two files rather than one is a deliberate trade: the numbers are
committed in a header so the bare `em++` commands in
[Quick Start](#quick-start) compile with no configure step and no generated
file.

Every macro is wrapped in `#ifndef`, so any build can override it:

```bash
em++ -DSNEEZE_SDK_VERSION_MAJOR=1 -DSNEEZE_SDK_VERSION_MINOR=2 -DSNEEZE_SDK_VERSION_PATCH=0 ...
```

`SNEEZE_SDK_VERSION_STRING` is derived from the three numbers, so overriding
them updates the string too. Override the string on its own only for a label
the numbers cannot spell (`"1.2.0-rc1"`); the numeric macros then keep their
existing values.

A `make` build does this for you - it reads `VERSION` and passes the three
numbers through, so it carries what the file says even if the header defaults
have drifted:

```bash
make version        # print the version in VERSION
make                # build with VERSION's numbers injected
```

CI can inject a version the same way without editing any file.

---

## Keeping the ABI in sync

This SDK has exactly one external input: `sneeze_abi.h` from the sibling
**SneezeSDK** repository. The two repositories move together, so keep them on
the same branch (normally `main`).

**The workflow after pulling either repo:**

```bash
cd ../SneezeSDK     && git pull origin main
cd ../SneezeSDK_CPP && git pull origin main
```

Verify from the **SneezeSDK_CPP** root that the header is present and current:

```bash
test -f ../SneezeSDK/include/sneeze_abi.h && echo "sneeze_abi.h present"
grep -q SNEEZE_ABI_MAP_SERVICE ../SneezeSDK/include/sneeze_abi.h && echo "ABI revision current"
```

A stale ABI fails at compile time with an error that does not mention versions.
The pattern to recognize: `sneeze.h` refers to a type the older `sneeze_abi.h`
has never heard of, and clang helpfully suggests a similarly-named older type.

```
sneeze.h:87:12: error: unknown type name 'SNEEZE_ABI_MAP_SERVICE';
                did you mean 'SNEEZE_ABI_MAPOBJECT'?
```

That is always "update `../SneezeSDK`", never "edit `sneeze.h`".

---

## How the Build Works

If you just want to build a module, [Quick Start](#quick-start) is all you need.
This section is for when something breaks.

### One compile, two repositories

There is no CMake project, no dependency graph, and no static library. A single
`em++` invocation compiles and links:

1. **Seven SDK sources** from `src/` - the FFI packet writer, the JSON reader,
   the snapshot parser, the map-object builder, the typed subsystem surface, the
   MOMENT/clock surface, and the ABI exports.
2. **Your module source** - the one file that subclasses `SNEEZE::INSTANCE` and
   places `SNEEZE_INSTANCE`.

Three include paths feed it: `include/` (this repo's `sneeze.h`), `src/` (the
SDK's internal headers), and `../../../SneezeSDK/include` (the ABI header). Only
the third crosses a repository boundary.

### The moving parts

- **`include/sneeze.h`** - the public header, and the only one a module includes. Declares every class in [Class reference](#class-reference), the `MAP_SERVICE` typedef, and the `SNEEZE_INSTANCE` macro. It pulls in `sneeze_version.h`, so a module gets the version macros for free.
- **`include/sneeze_version.h`** - the `SNEEZE_SDK_VERSION_*` macros behind `getSDKVersion`, mirroring the root `VERSION` file. See [Versioning](#versioning).
- **`src/sneeze_ffi.cpp` / `.h`** - the single host import (`Sneeze.Call`) and the packet writer that feeds it. Builds an 8-byte header (`wType`, `wMethod`, `dwSize`) plus little-endian scalar fields; strings and blobs travel as `(offset, length)` pairs into guest memory, never inlined.
- **`src/sneeze_objects.cpp`** - the typed subsystem views (HOST, CONSOLE, STORAGE, DATA, SERVICES, FABRIC, NODE). Each method packs and sends the matching packet.
- **`src/sneeze_mapobject.cpp`** - the 528-byte `SNEEZE_ABI_MAPOBJECT` wire struct and its fluent builder. The one payload that stays raw binary rather than field-serialized.
- **`src/sneeze_moment.cpp`** - the MOMENT class plus the CHRONO, PERFORMANCE, and TIMER views.
- **`src/sneeze_snapshot.cpp` / `.h`** - parses the Open snapshot JSON once, privately, into an owned store before `INSTANCE::Open` runs. Every field is defaulted, so a missing or partial blob yields empty values rather than a failure.
- **`src/sneeze_json.cpp` / `.h`** - a tiny dependency-free JSON reader used only by the snapshot parser. The backend is a private detail, not part of the ABI, and keeping it in-tree keeps the SDK dependency free.
- **`src/sneeze_instance.cpp`** - the `INSTANCE` defaults, the per-fabric `HOST` registry (`Host_Acquire` / `Host_Find` / `Host_Release`), the `Alloc` / `Free` / `Notify` bodies, the event decoder, and `Runtime_Init`.

### Runtime initialization

Emscripten emits this as a **reactor** module: it has no `main`, and its C++
runtime - including the `emmalloc` heap and every static constructor - is set up
by `__wasm_call_ctors`, which is normally run by the emitted `_initialize`
export. The Sneeze engine drives the module only through the seven lifecycle
exports and **never calls `_initialize`**, so the SDK runs the constructors
itself on the first entry to any ABI export (see `Runtime_Init` in
`src/sneeze_instance.cpp`, called from every `SNEEZE_INSTANCE` thunk). The host
therefore never needs to call `_initialize`.

This is load-bearing, and more so in C++ than in C: the `SNEEZE_INSTANCE` macro
declares your module as a static object, so its constructor runs in
`__wasm_call_ctors` too. If a module reached `Open` with the constructors not yet
run, the first heap allocation would read an uninitialized allocator, pull a null
region, and trap with `out of bounds memory access` at wasm address
`0xfffffffc`. If you hit that trap on load, the deployed `.wasm` is a stale or
mis-built artifact: rebuild from the current SDK sources (which include
`Runtime_Init`) and redeploy.

---

## Directory Layout

```
SneezeSDK_CPP/
+-- README.md
+-- LICENSE                       Apache 2.0
+-- VERSION                       SDK release version - source of truth (see Versioning)
+-- Makefile                      Optional em++ wrapper; injects VERSION at build time
+-- .gitignore
+-- include/
|   +-- sneeze.h                  THE public header - the only one a module includes
|   +-- sneeze_version.h          SNEEZE_SDK_VERSION_* macros, mirroring VERSION
+-- src/                          SDK implementation (all seven compiled into every module)
|   +-- sneeze_ffi.cpp/.h         Sneeze.Call import + packet writer
|   +-- sneeze_json.cpp/.h        Minimal JSON reader (private; snapshot parsing only)
|   +-- sneeze_snapshot.cpp/.h    Open-snapshot parse + the LOCATION/RESOURCE/... views
|   +-- sneeze_mapobject.cpp      528-byte MAPOBJECT wire struct + fluent builder
|   +-- sneeze_objects.cpp        HOST / CONSOLE / STORAGE / DATA / SERVICES / FABRIC / NODE
|   +-- sneeze_moment.cpp         MOMENT / CHRONO / PERFORMANCE / TIMER
|   +-- sneeze_instance.cpp       INSTANCE defaults, HOST registry, Notify decode, Runtime_Init
+-- examples/
    +-- cppstool/                 The "single stool" fabric - smallest complete example
        +-- cppwasm.json          The fabric (the scene, as data)
        +-- src/module.cpp        The guest module source
        +-- assets/Stool.glb      The 3D model
        |
        |   --- Generated at build time ---
        +-- wasm/
            +-- module_cpp.wasm   The compiled module
```

The sibling **SneezeSDK** repository (not shown above, and not a submodule of
this one) must sit in the same parent directory and supply
`include/sneeze_abi.h`. See [SneezeSDK (ABI header)](#sneezesdk-abi-header).

---

## Dependencies

This SDK has **no third-party runtime dependencies**. Nothing is fetched, no
package manager is involved, and the JSON reader is written in-tree
(`src/sneeze_json.cpp`) precisely so the SDK stays dependency free. From the
standard library it uses only `std::string`, `std::optional`, and `std::vector`.

| Dependency | Ref | Repository | Purpose |
|------------|-----|------------|---------|
| SneezeSDK | `main` (branch) | [MetaversalCorp/SneezeSDK](https://github.com/MetaversalCorp/SneezeSDK) | The canonical ABI header `sneeze_abi.h` - the single guest/host contract. Compile-time only; cloned as a **sibling directory**, not vendored or submoduled. |
| Emscripten SDK | latest | [emscripten-core/emsdk](https://github.com/emscripten-core/emsdk) | The `em++` toolchain. Build-time only. |

The one **runtime** dependency is the host itself: the module imports
`Sneeze.Call`, which the Sneeze engine supplies at instantiation.

---

## Troubleshooting

| Problem | Likely cause | Fix |
|---------|-------------|-----|
| `em++: command not found` | emsdk not activated in this shell | `source <path-to-emsdk>/emsdk_env.sh` (Linux/macOS) or run `emsdk_env.ps1` / `emsdk_env.bat` (Windows). Persist it in your shell profile. |
| `./em++ -v` fails ("No such file", "not found") | There is no `em++` in the emsdk root | Use the plain command `em++ -v` after sourcing `emsdk_env`. The real binary lives under `emsdk/upstream/emscripten/`. |
| `./emsdk activate latest` reports `tool is not installed and therefore cannot be activated` | You skipped the install step | Run `./emsdk install latest` first, wait for it to finish, then activate. |
| `emsdk requires python 3.10 or above` (shows 3.9.6 from Xcode) | `python3` resolves to Xcode's old interpreter | Put Homebrew ahead on PATH: `export PATH="/opt/homebrew/bin:$PATH"`, or set `export EMSDK_PYTHON="$(brew --prefix python@3.14)/bin/python3"`. |
| `brew` fails: `Cannot install under Rosetta 2 in ARM default prefix` | Terminal is running under Rosetta against the ARM Homebrew prefix | Use a native ARM terminal, or prefix the command: `arch -arm64 brew install python@3.14`. |
| `em++: error: ../../src/sneeze_ffi.cpp: No such file or directory` | You ran the build from the wrong directory | `cd examples/cppstool` first. Every path in the command is relative to that folder. |
| `fatal error: 'sneeze_abi.h' file not found` | The sibling **SneezeSDK** clone is missing or the `-I` path is wrong | Clone `SneezeSDK` next to `SneezeSDK_CPP`, then confirm: `test -f ../SneezeSDK/include/sneeze_abi.h`. |
| Only `sneeze.h` in `include/` | Not a problem | Correct by design. `sneeze_abi.h` is never copied into this repo; `-I.../SneezeSDK/include` locates it. |
| `unknown type name 'SNEEZE_ABI_MAP_SERVICE'; did you mean 'SNEEZE_ABI_MAPOBJECT'?` | Your **SneezeSDK** clone is older than this SDK | `cd ../SneezeSDK && git pull origin main`. See [Keeping the ABI in sync](#keeping-the-abi-in-sync). |
| `fatal error: UTF-16 (LE) byte order mark detected in '<file>', but encoding is not supported` | A source file was saved as UTF-16 (Windows "Unicode") | Re-save it as **UTF-8**. clang reads only UTF-8; the reported per-file `em++ ... failed (returned 1)` line above it is the generic wrapper error, not the cause. |
| `em++ ... failed (returned 1)` with no obvious reason | The real diagnostic is the `error:` line printed *above* it | Scroll up to the first `error:`; the "failed (returned 1)" line only names the sub-command. |
| PowerShell: the command splits and errors on `-I..` | `^` is the `cmd` continuation character, not PowerShell's | Use the single-line PowerShell form, or `` ` `` at the end of each line. |
| `wasm\module_cpp.wasm: No such file or directory` at link time | The `wasm/` output folder does not exist | `mkdir -p wasm` (bash) or `New-Item -ItemType Directory -Force wasm` (PowerShell). |
| Engine logs `Failed to parse MSF from <url>` | You navigated to the `.wasm` URL instead of the fabric manifest | Open `cppwasm.json` (or your `.msf`); the manifest names the module. See [Running it](#running-it). |
| Engine logs `Open trapped ... out of bounds memory access` at `0xfffffffc` | The deployed module never ran `__wasm_call_ctors`, so the allocator and static constructors never ran | The artifact is stale or mis-built. Rebuild from current sources (which include `Runtime_Init`) and redeploy. See [Runtime initialization](#runtime-initialization). |
| Engine logs `Failed to load WASM: <url>` | Fetch succeeded but instantiation or `Open` failed | Read the preceding log line - it usually carries the actual trap. Confirm the URL serves the freshly built file. |
| Engine logs `Hash mismatch for <url>` | The manifest pins a `hash` that no longer matches the uploaded bytes | Update the module's `hash` in the manifest (and re-sign, if it is an `.msf`), or hard-reload to clear a stale cached copy. |
| Black screen instead of the model | The fabric loaded a module that creates no geometry | Only modules calling `FABRIC::Node_*` draw anything. Check `cppwasm.json` points at `module_cpp.wasm`. |
| `cppwasm.json` seems to ignore a module URL | Two `sUrl` keys inside one `Modules` object - JSON keeps only the last | Use one object per module in the `Modules` array. See [The fabric](#the-fabric). |
| Module loads but the model is missing | `assets/Stool.glb` not deployed at the path the module references | `Reference` is relative to the fabric; keep `assets/` beside `cppwasm.json` on the server. |

---

## License

Apache License 2.0 - see `LICENSE` and the header of each source file.
