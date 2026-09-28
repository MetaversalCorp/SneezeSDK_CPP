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
// instance! macro). getSDKVersion lives here too, as the SDK's own identity
// rather than any one subsystem's.

#include "sneeze.h"

#include <cstdlib>
#include <cstdint>
#include <vector>

namespace SNEEZE
{
   static INSTANCE* g_pInstance = nullptr;

   // ---------------------------------------------------------------------------
   // SDK version. A compile-time constant from sneeze_version.h, handed out as a
   // function so a module can log it without stringifying the macros itself.
   // ---------------------------------------------------------------------------

   const char* getSDKVersion ()
   {
      return SNEEZE_SDK_VERSION_STRING;
   }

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

   void INSTANCE::Open (HOST* pHost)
   {
      (void) pHost;
   }

   void INSTANCE::Close (HOST* pHost)
   {
      (void) pHost;
   }

   void INSTANCE::Shutdown ()
   {
   }

   void INSTANCE::Timer (HOST* pHost, uint64_t twTimerIx, uint64_t qwParam)
   {
      (void) pHost;
      (void) twTimerIx;
      (void) qwParam;
   }

   void INSTANCE::Request (HOST* pHost, REQUEST pRequest, bool bSuccess)
   {
      (void) pHost;
      (void) pRequest;
      (void) bSuccess;
   }

   void INSTANCE::Socket_Opened (HOST* pHost, SOCKET pSocket)
   {
      (void) pHost;
      (void) pSocket;
   }

   void INSTANCE::Socket_Received (HOST* pHost, SOCKET pSocket, bool bBinary, int64_t nSize)
   {
      (void) pHost;
      (void) pSocket;
      (void) bBinary;
      (void) nSize;
   }

   void INSTANCE::Socket_Failed (HOST* pHost, SOCKET pSocket)
   {
      (void) pHost;
      (void) pSocket;
   }

   void INSTANCE::Socket_Closed (HOST* pHost, SOCKET pSocket, int32_t wCode, bool bClean)
   {
      (void) pHost;
      (void) pSocket;
      (void) wCode;
      (void) bClean;
   }

   void INSTANCE::Io_Opened (HOST* pHost, IO pIo)
   {
      (void) pHost;
      (void) pIo;
   }

   void INSTANCE::Io_Received (HOST* pHost, IO pIo, bool bBinary, int64_t nSize)
   {
      (void) pHost;
      (void) pIo;
      (void) bBinary;
      (void) nSize;
   }

   void INSTANCE::Io_Failed (HOST* pHost, IO pIo)
   {
      (void) pHost;
      (void) pIo;
   }

   void INSTANCE::Io_Closed (HOST* pHost, IO pIo, int32_t wCode, bool bClean)
   {
      (void) pHost;
      (void) pIo;
      (void) wCode;
      (void) bClean;
   }

   void INSTANCE::Io_Acked (HOST* pHost, IO pIo, uint64_t qwParam, int64_t nSize)
   {
      (void) pHost;
      (void) pIo;
      (void) qwParam;
      (void) nSize;
   }

#ifdef TEMPORARY_DIGIT_KEYS
   void INSTANCE::Key (HOST* pHost, int nDigit)
   {
      (void) pHost;
      (void) nDigit;
   }
#endif

   void Instance_Set (INSTANCE* pInstance)
   {
      g_pInstance = pInstance;
   }

   INSTANCE* Instance_Get ()
   {
      return g_pInstance;
   }

   // ---------------------------------------------------------------------------
   // HOST registry - one persistent HOST per fabric, keyed by fabric index. The
   // SNEEZE_INSTANCE Open export acquires it (creating on first use); callbacks
   // find it; the Close export releases it. One WASM instance can serve several
   // fabrics, so several HOSTs may be live at once.
   // ---------------------------------------------------------------------------

   static std::vector<HOST*> g_apHost;

   HOST* Host_Find (uint64_t twFabricIx)
   {
      HOST* pFound = nullptr;

      for (size_t nIz = 0; nIz < g_apHost.size (); ++nIz)
      {
         if (g_apHost[nIz]->Index () == twFabricIx)
         {
            pFound = g_apHost[nIz];
            break;
         }
      }

      return pFound;
   }

   HOST* Host_Acquire (uint64_t twFabricIx)
   {
      HOST* pHost = Host_Find (twFabricIx);

      if (pHost == nullptr)
      {
         pHost = new HOST (twFabricIx);
         g_apHost.push_back (pHost);
      }

      return pHost;
   }

   void Host_Release (uint64_t twFabricIx)
   {
      for (size_t nIz = 0; nIz < g_apHost.size (); ++nIz)
      {
         if (g_apHost[nIz]->Index () == twFabricIx)
         {
            delete g_apHost[nIz];
            g_apHost.erase (g_apHost.begin () + nIz);
            break;
         }
      }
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

   // Assemble a little-endian scalar from the packet bytes with shifts (the wire
   // is always little-endian, so this is portable and needs no <cstring>).
   static uint16_t Read_Le16 (const uint8_t* pByte)
   {
      return (uint16_t) ((uint32_t) pByte[0]  |  ((uint32_t) pByte[1] << 8));
   }

   static uint64_t Read_Le64 (const uint8_t* pByte)
   {
      uint64_t qwValue = 0;

      for (int32_t nIz = 0; nIz < 8; ++nIz)
      {
         qwValue |= (uint64_t) pByte[nIz] << (8 * nIz);
      }

      return qwValue;
   }

   // Decode a host -> guest Notify packet and dispatch to the matching INSTANCE
   // hook, so a module only ever sees a typed event. Unknown events are inert
   // (forward-compatible: a new host event an old module has no hook for is
   // silently dropped). An event naming a fabric this module is not currently
   // serving is dropped too, so a hook never receives a null HOST.
   int64_t Notify (int32_t nOffset, int32_t nSize)
   {
      Runtime_Init ();

      // Header is 8 bytes (wType u16, wMethod u16, dwSize u32); payload follows.
      if (nOffset != 0  &&  nSize >= 8  &&  Instance_Get () != nullptr)
      {
         const uint8_t* aByte   = reinterpret_cast<const uint8_t*> ((uintptr_t) (uint32_t) nOffset);
         uint16_t       wType   = Read_Le16 (aByte + 0);
         uint16_t       wMethod = Read_Le16 (aByte + 2);

         if (wType == kSNEEZE_ABI_TYPE_TIMER  &&  wMethod == kSNEEZE_ABI_METHOD_TIMER_FIRED  &&  nSize >= 8 + 24)
         {
            const uint8_t* aPayload   = aByte + 8;
            uint64_t       twFabricIx = Read_Le64 (aPayload +  0);
            uint64_t       twTimerIx  = Read_Le64 (aPayload +  8);
            uint64_t       qwParam    = Read_Le64 (aPayload + 16);

            HOST* pHost = Host_Find (twFabricIx);

            if (pHost != nullptr)
               Instance_Get ()->Timer (pHost, twTimerIx, qwParam);
         }
#ifdef TEMPORARY_DIGIT_KEYS
         else if (wType == kSNEEZE_ABI_TYPE_VIEWPORT  &&  wMethod == kSNEEZE_ABI_METHOD_VIEWPORT_KEY  &&  nSize >= 8 + 32)
         {
            const uint8_t* aPayload   = aByte + 8;
            uint64_t       twFabricIx = Read_Le64 (aPayload +  0);
            uint64_t       nDigit     = Read_Le64 (aPayload +  8);

            HOST* pHost = Host_Find (twFabricIx);

            if (pHost != nullptr)
               Instance_Get ()->Key (pHost, (int) nDigit);
         }
#endif
         else if (wType == kSNEEZE_ABI_TYPE_NETWORK  &&  wMethod == kSNEEZE_ABI_METHOD_NETWORK_REQUEST_COMPLETED  &&  nSize >= 8 + 32)
         {
            const uint8_t* aPayload    = aByte + 8;
            uint64_t       twFabricIx  = Read_Le64 (aPayload +  0);
            uint64_t       twRequestIx = Read_Le64 (aPayload +  8);
            uint64_t       bSuccess    = Read_Le64 (aPayload + 16);

            HOST* pHost = Host_Find (twFabricIx);

            if (pHost != nullptr)
               Instance_Get ()->Request (pHost, REQUEST (twRequestIx), bSuccess != 0);
         }
         else if (wType == kSNEEZE_ABI_TYPE_NETWORK  &&  nSize >= 8 + 32)
         {
            const uint8_t* aPayload   = aByte + 8;
            uint64_t       twFabricIx = Read_Le64 (aPayload +  0);
            uint64_t       twSocketIx = Read_Le64 (aPayload +  8);
            uint64_t       qwA        = Read_Le64 (aPayload + 16);
            uint64_t       qwB        = Read_Le64 (aPayload + 24);

            HOST* pHost = Host_Find (twFabricIx);

            if (pHost != nullptr)
            {
               SOCKET Socket (twSocketIx);

               switch (wMethod)
               {
                  case kSNEEZE_ABI_METHOD_NETWORK_SOCKET_OPENED:   Instance_Get ()->Socket_Opened   (pHost, Socket); break;
                  case kSNEEZE_ABI_METHOD_NETWORK_SOCKET_RECEIVED: Instance_Get ()->Socket_Received (pHost, Socket, qwA != 0, (int64_t) qwB); break;
                  case kSNEEZE_ABI_METHOD_NETWORK_SOCKET_FAILED:   Instance_Get ()->Socket_Failed   (pHost, Socket); break;
                  case kSNEEZE_ABI_METHOD_NETWORK_SOCKET_CLOSED:   Instance_Get ()->Socket_Closed   (pHost, Socket, (int32_t) qwA, qwB != 0); break;
                  case kSNEEZE_ABI_METHOD_NETWORK_IO_OPENED:       Instance_Get ()->Io_Opened       (pHost, IO (twSocketIx)); break;
                  case kSNEEZE_ABI_METHOD_NETWORK_IO_RECEIVED:     Instance_Get ()->Io_Received     (pHost, IO (twSocketIx), qwA != 0, (int64_t) qwB); break;
                  case kSNEEZE_ABI_METHOD_NETWORK_IO_FAILED:       Instance_Get ()->Io_Failed       (pHost, IO (twSocketIx)); break;
                  case kSNEEZE_ABI_METHOD_NETWORK_IO_CLOSED:       Instance_Get ()->Io_Closed       (pHost, IO (twSocketIx), (int32_t) qwA, qwB != 0); break;
                  case kSNEEZE_ABI_METHOD_NETWORK_IO_ACKED:        Instance_Get ()->Io_Acked        (pHost, IO (twSocketIx), qwA, (int64_t) qwB); break;
                  default: break;
               }
            }
         }
      }

      return 0;
   }
}
