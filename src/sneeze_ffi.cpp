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

#include "sneeze_ffi.h"

#include <cstring>

// The one guest -> host import, resolved by the engine as module "Sneeze",
// symbol "Call". Declared with an internal C name so it never collides with the
// exported lifecycle symbols; the import_name attribute fixes the wire name.
extern "C" __attribute__ ((import_module ("Sneeze"), import_name ("Call")))
int64_t SneezeHostCall (int32_t nOffset, int32_t nSize);

namespace SNEEZE
{
   int64_t CallHost (int32_t nOffset, int32_t nSize)
   {
      return SneezeHostCall (nOffset, nSize);
   }

   // Scalars are appended in the target's native byte order. The SDK only ever
   // targets little-endian wasm, so this is the little-endian wire the ABI wants.
   void PACKET::Append (const void* pByte, size_t nLength)
   {
      if ((m_nLength + (uint32_t) nLength) <= PACKET_CAPACITY)
      {
         std::memcpy (m_aByte + m_nLength, pByte, nLength);
         m_nLength += (uint32_t) nLength;
      }
   }

   PACKET::PACKET (uint16_t wType, uint16_t wMethod) :
      m_nLength (0)
   {
      uint32_t dwSize = 0;   // patched in Send

      Append (&wType,   sizeof (wType));
      Append (&wMethod, sizeof (wMethod));
      Append (&dwSize,  sizeof (dwSize));
   }

   PACKET& PACKET::Write_Qword (uint64_t qwValue)
   {
      Append (&qwValue, sizeof (qwValue));

      return *this;
   }

   PACKET& PACKET::Write_Number (int32_t nValue)
   {
      Append (&nValue, sizeof (nValue));

      return *this;
   }

   PACKET& PACKET::Write_Double (double dValue)
   {
      Append (&dValue, sizeof (dValue));

      return *this;
   }

   PACKET& PACKET::Write_Bytes (const void* pByte, int32_t nLength)
   {
      Write_Number ((int32_t) (uint32_t) (uintptr_t) pByte);
      Write_Number (nLength);

      return *this;
   }

   PACKET& PACKET::Write_Text (const char* sText)
   {
      const char* sSafe   = (sText != nullptr) ? sText : "";
      int32_t     nLength = (int32_t) std::strlen (sSafe);

      return Write_Bytes (sSafe, nLength);
   }

   int64_t PACKET::Send ()
   {
      uint32_t dwSize  = m_nLength - 8;
      int32_t  nOffset = (int32_t) (uint32_t) (uintptr_t) m_aByte;

      std::memcpy (m_aByte + 4, &dwSize, sizeof (dwSize));

      return CallHost (nOffset, (int32_t) m_nLength);
   }
}
