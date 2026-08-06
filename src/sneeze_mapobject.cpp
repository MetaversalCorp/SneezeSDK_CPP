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

// SNEEZE_ABI_MAPOBJECT - the 528-byte map-object wire struct and its builder.
// Fill one in guest memory, then hand it to FABRIC::Node_Root / FABRIC::Node_Open,
// which pass its (offset, length) to the host. Mirrors
// SneezeSDK/Rust/src/mapobject.rs.

#include "sneeze.h"

#include <cstring>

namespace SNEEZE
{
   static_assert (sizeof (tagSNEEZE_ABI_MAPOBJECT) == SNEEZE_ABI_MAPOBJECT_SIZE, "SNEEZE_ABI_MAPOBJECT wire size drift");

   // dwColor packs into fColor's bits (the engine reads the bits as the color).
   static float MapObject_Color (uint32_t dwColor)
   {
      float fColor = 0.0f;

      std::memcpy (&fColor, &dwColor, 4);

      return fColor;
   }

   // --- Construction: one factory per class. Self starts as SNEEZE_OBJECTIX_IDENTITY
   //     ("assign me the next free index"); override with ObjectIx. ---

   SNEEZE_ABI_MAPOBJECT SNEEZE_ABI_MAPOBJECT::New (uint16_t wClass)
   {
      SNEEZE_ABI_MAPOBJECT pObject;

      std::memset (&pObject.m_Object, 0, sizeof (pObject.m_Object));

      pObject.m_Object.qwComposed_Self = SNEEZE_OBJECTIX_COMPOSE (wClass, SNEEZE_OBJECTIX_IDENTITY);

      pObject.m_Object.d3Scale[0] = 1.0;
      pObject.m_Object.d3Scale[1] = 1.0;
      pObject.m_Object.d3Scale[2] = 1.0;

      pObject.m_Object.d4Rotation[0] = 0.0;
      pObject.m_Object.d4Rotation[1] = 0.0;
      pObject.m_Object.d4Rotation[2] = 0.0;
      pObject.m_Object.d4Rotation[3] = 1.0;

      return pObject;
   }

   SNEEZE_ABI_MAPOBJECT SNEEZE_ABI_MAPOBJECT::Root        () { return New (kSNEEZE_ABI_MAP_OBJECT_CLASS_ROOT); }
   SNEEZE_ABI_MAPOBJECT SNEEZE_ABI_MAPOBJECT::Celestial   () { return New (kSNEEZE_ABI_MAP_OBJECT_CLASS_CELESTIAL); }
   SNEEZE_ABI_MAPOBJECT SNEEZE_ABI_MAPOBJECT::Terrestrial () { return New (kSNEEZE_ABI_MAP_OBJECT_CLASS_TERRESTRIAL); }
   SNEEZE_ABI_MAPOBJECT SNEEZE_ABI_MAPOBJECT::Physical    () { return New (kSNEEZE_ABI_MAP_OBJECT_CLASS_PHYSICAL); }
   SNEEZE_ABI_MAPOBJECT SNEEZE_ABI_MAPOBJECT::Panel       () { return New (kSNEEZE_ABI_MAP_OBJECT_CLASS_PANEL); }
   SNEEZE_ABI_MAPOBJECT SNEEZE_ABI_MAPOBJECT::Light       () { return New (kSNEEZE_ABI_MAP_OBJECT_CLASS_LIGHT); }

   // --- Identity ---

   SNEEZE_ABI_MAPOBJECT& SNEEZE_ABI_MAPOBJECT::Parent (uint16_t wClass, uint64_t twObjectIx)
   {
      m_Object.qwComposed_Parent = SNEEZE_OBJECTIX_COMPOSE (wClass, twObjectIx);

      return *this;
   }

   SNEEZE_ABI_MAPOBJECT& SNEEZE_ABI_MAPOBJECT::ObjectIx (uint64_t twObjectIx)
   {
      uint16_t wClass = SNEEZE_OBJECTIX_CLASS (m_Object.qwComposed_Self);

      m_Object.qwComposed_Self = SNEEZE_OBJECTIX_COMPOSE (wClass, twObjectIx);

      return *this;
   }

   // --- Name / resource (UTF-16 name; UTF-8 reference URL) ---

   SNEEZE_ABI_MAPOBJECT& SNEEZE_ABI_MAPOBJECT::Name (const char* sName)
   {
      const char* sSafe = (sName != nullptr) ? sName : "";
      int32_t     nIz   = 0;

      std::memset (m_Object.wsName, 0, sizeof (m_Object.wsName));

      while ((sSafe[nIz] != '\0')  &&  (nIz < 48))
      {
         m_Object.wsName[nIz] = (uint16_t) (uint8_t) sSafe[nIz];
         nIz++;
      }

      return *this;
   }

   SNEEZE_ABI_MAPOBJECT& SNEEZE_ABI_MAPOBJECT::Reference (const char* sReference)
   {
      const char* sSafe   = (sReference != nullptr) ? sReference : "";
      size_t      nLength = std::strlen (sSafe);

      if (nLength > 127)
      {
         nLength = 127;
      }

      std::memset (m_Object.sReference, 0, sizeof (m_Object.sReference));
      std::memcpy (m_Object.sReference, sSafe, nLength);

      return *this;
   }

   // --- Type ---

   SNEEZE_ABI_MAPOBJECT& SNEEZE_ABI_MAPOBJECT::Type (uint8_t bType)
   {
      m_Object.bType = bType;

      return *this;
   }

   SNEEZE_ABI_MAPOBJECT& SNEEZE_ABI_MAPOBJECT::Subtype (uint8_t bSubtype)
   {
      m_Object.bSubtype = bSubtype;

      return *this;
   }

   // --- Transform ---

   SNEEZE_ABI_MAPOBJECT& SNEEZE_ABI_MAPOBJECT::Position (double dX, double dY, double dZ)
   {
      m_Object.d3Position[0] = dX;
      m_Object.d3Position[1] = dY;
      m_Object.d3Position[2] = dZ;

      return *this;
   }

   SNEEZE_ABI_MAPOBJECT& SNEEZE_ABI_MAPOBJECT::Rotation (double dX, double dY, double dZ, double dW)
   {
      m_Object.d4Rotation[0] = dX;
      m_Object.d4Rotation[1] = dY;
      m_Object.d4Rotation[2] = dZ;
      m_Object.d4Rotation[3] = dW;

      return *this;
   }

   SNEEZE_ABI_MAPOBJECT& SNEEZE_ABI_MAPOBJECT::Scale (double dScale)
   {
      m_Object.d3Scale[0] = dScale;
      m_Object.d3Scale[1] = dScale;
      m_Object.d3Scale[2] = dScale;

      return *this;
   }

   SNEEZE_ABI_MAPOBJECT& SNEEZE_ABI_MAPOBJECT::Scale_Axes (double dX, double dY, double dZ)
   {
      m_Object.d3Scale[0] = dX;
      m_Object.d3Scale[1] = dY;
      m_Object.d3Scale[2] = dZ;

      return *this;
   }

   SNEEZE_ABI_MAPOBJECT& SNEEZE_ABI_MAPOBJECT::Bound (double dX, double dY, double dZ)
   {
      m_Object.d3Max[0] = dX;
      m_Object.d3Max[1] = dY;
      m_Object.d3Max[2] = dZ;

      return *this;
   }

   // --- Orbit ---

   SNEEZE_ABI_MAPOBJECT& SNEEZE_ABI_MAPOBJECT::Orbit (double dA, double dB, int64_t tmPeriod, int64_t tmOrigin)
   {
      m_Object.dA       = dA;
      m_Object.dB       = dB;
      m_Object.tmPeriod = tmPeriod;
      m_Object.tmOrigin = tmOrigin;

      return *this;
   }

   // --- Properties (set as a unit, one call per class) ---

   SNEEZE_ABI_MAPOBJECT& SNEEZE_ABI_MAPOBJECT::Properties_Celestial (float fMass, float fGravity, uint32_t dwColor, float fBrightness, float fReflectivity)
   {
      m_Object.fMass         = fMass;
      m_Object.fGravity      = fGravity;
      m_Object.fColor        = MapObject_Color (dwColor);
      m_Object.fBrightness   = fBrightness;
      m_Object.fReflectivity = fReflectivity;

      return *this;
   }

   // A light overlays the celestial region: fOpeningAngle/fFalloffAngle occupy
   // the fMass/fGravity bytes (degrees; spot only), sharing fColor/fBrightness.
   SNEEZE_ABI_MAPOBJECT& SNEEZE_ABI_MAPOBJECT::Properties_Light (float fOpeningAngle, float fFalloffAngle, uint32_t dwColor, float fBrightness)
   {
      m_Object.fMass       = fOpeningAngle;
      m_Object.fGravity    = fFalloffAngle;
      m_Object.fColor      = MapObject_Color (dwColor);
      m_Object.fBrightness = fBrightness;

      return *this;
   }

   // --- Wire access ---

   uint64_t SNEEZE_ABI_MAPOBJECT::Composed_Parent () const
   {
      return m_Object.qwComposed_Parent;
   }

   const uint8_t* SNEEZE_ABI_MAPOBJECT::Pointer () const
   {
      return reinterpret_cast<const uint8_t*> (&m_Object);
   }
}
