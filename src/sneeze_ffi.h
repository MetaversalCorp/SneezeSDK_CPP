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

// The single host import (Sneeze.Call) and the packet writer that feeds it.
// Internal to the SDK - mirrors SneezeSDK/Rust/src/ffi.rs.

#ifndef SNEEZE_FFI_H
#define SNEEZE_FFI_H

#include <cstdint>
#include <cstddef>

namespace SNEEZE
{
   // Every current packet is a tiny header plus a handful of scalar fields;
   // strings and blobs travel as (offset, length) pairs into guest memory,
   // never inlined, so the largest packet is well under this.
   // (Header 8 + qword 8 + three doubles 24 = 40 bytes for the biggest, a
   // node transform.)
   static constexpr uint32_t PACKET_CAPACITY = 64;

   // The one guest -> host crossover. The guest packs a request into its own
   // linear memory and passes (offset, size); the host reads the header, routes
   // on (wType, wMethod), and returns an i64.
   int64_t CallHost (int32_t nOffset, int32_t nSize);

   // Builds one request packet: an 8-byte header (wType, wMethod, dwSize)
   // followed by little-endian scalar fields. Send patches the size and calls
   // the host. The buffer lives on the caller's stack (which is guest linear
   // memory), so it is a valid (offset, size) for the synchronous Call.
   //
   // String and byte arguments are passed by (offset, length) into the guest's
   // own memory, so the referenced buffer must outlive Send (it always does -
   // the caller holds it as a local across the synchronous call).
   class PACKET
   {
   public:
      PACKET (uint16_t wType, uint16_t wMethod);

      PACKET& Write_Qword  (uint64_t qwValue);
      PACKET& Write_Number (int32_t nValue);
      PACKET& Write_Double (double dValue);
      PACKET& Write_Bytes  (const void* pByte, int32_t nLength);
      PACKET& Write_Text   (const char* sText);

      int64_t Send ();

   private:
      void Append (const void* pByte, size_t nLength);

      uint8_t  m_aByte[PACKET_CAPACITY];
      uint32_t m_nLength;
   };
}

#endif // SNEEZE_FFI_H
