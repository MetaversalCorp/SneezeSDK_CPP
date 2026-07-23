// Copyright 2026 Metaversal Corporation
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

// Lifecycle plumbing behind SNEEZE_INSTANCE: runtime init, Alloc/Free/Notify,
// and the INSTANCE registry. The seven raw ABI exports themselves are emitted
// by the SNEEZE_INSTANCE macro in the guest module (the C++ twin of Rust's
// instance! macro).

#include "sneeze.h"

#include <cstdlib>

namespace SNEEZE
{
   static INSTANCE* g_pInstance = nullptr;

   // ---------------------------------------------------------------------------
   // Runtime init. Emscripten puts C++ runtime setup (including emmalloc) in
   // __wasm_call_ctors / _initialize. The engine uses only the ABI exports, so
   // the SDK runs the constructors once on first entry to any export.
   // ---------------------------------------------------------------------------

   extern "C" void __wasm_call_ctors (void);

   void Runtime_Init ()
   {
      static bool bReady = false;

      if (!bReady)
      {
         bReady = true;
         __wasm_call_ctors ();
      }
   }

   INSTANCE::~INSTANCE ()
   {
   }

   void INSTANCE::Init ()
   {
   }

   void INSTANCE::Open (FABRIC pFabric)
   {
      (void) pFabric;
   }

   void INSTANCE::Close (FABRIC pFabric)
   {
      (void) pFabric;
   }

   void INSTANCE::Shutdown ()
   {
   }

   void Instance_Set (INSTANCE* pInstance)
   {
      g_pInstance = pInstance;
   }

   INSTANCE* Instance_Get ()
   {
      return g_pInstance;
   }

   // --- Memory + event helpers used by the SNEEZE_INSTANCE exports. ---

   int32_t Alloc (int32_t nSize)
   {
      int32_t nOffset = 0;

      Runtime_Init ();

      if (nSize > 0)
      {
         void* pByte = std::malloc ((size_t) nSize);

         nOffset = (int32_t) (uint32_t) (uintptr_t) pByte;
      }

      return nOffset;
   }

   void Free (int32_t nOffset, int32_t nSize)
   {
      (void) nSize;

      Runtime_Init ();

      if (nOffset != 0)
      {
         std::free ((void*) (uintptr_t) (uint32_t) nOffset);
      }
   }

   int64_t Notify (int32_t nOffset, int32_t nSize)
   {
      (void) nOffset;
      (void) nSize;

      Runtime_Init ();

      return 0;
   }
}
