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

// The typed API surface: FABRIC and its subsystems (CONSOLE, STORAGE, SCENE)
// plus NODE. Each object is a thin, copyable handle that packs and sends the
// matching packet. Everything hangs off a FABRIC. Mirrors
// SneezeSDK/Rust/src/objects.rs.

#include "sneeze.h"
#include "sneeze_ffi.h"
#include "sneeze_snapshot.h"

#include <vector>

namespace SNEEZE
{
   // ---------------------------------------------------------------------------
   // FABRIC - the root handle. All subsystems are reached through it.
   // ---------------------------------------------------------------------------

   FABRIC::FABRIC (uint64_t twFabricIx) :
      m_twFabricIx (twFabricIx)
   {
   }

   uint64_t FABRIC::Index () const { return m_twFabricIx; }

   CONSOLE     FABRIC::Console     () const { return CONSOLE     (m_twFabricIx); }
   STORAGE     FABRIC::Storage     () const { return STORAGE     (m_twFabricIx); }
   SCENE       FABRIC::Scene       () const { return SCENE       (m_twFabricIx); }
   DATA        FABRIC::Data        () const { return DATA        (m_twFabricIx); }
   CHRONO      FABRIC::Chrono      () const { return CHRONO      (m_twFabricIx); }
   PERFORMANCE FABRIC::Performance () const { return PERFORMANCE (m_twFabricIx); }
   TIMER       FABRIC::Timer       () const { return TIMER       (m_twFabricIx); }

   LOCATION FABRIC::Location () const
   {
      // Reference () is private on RESOURCE; FABRIC is a friend (mirrors Rust's
      // crate-private RESOURCE::Reference used only to build LOCATION).
      return LOCATION::New (Snapshot ().Resource.Reference ());
   }

   const RESOURCE&  FABRIC::Resource  () const { return Snapshot ().Resource; }
   const SIGNATURE& FABRIC::Signature () const { return Snapshot ().Signature; }
   const AGENT&     FABRIC::Agent     () const { return Snapshot ().Agent; }
   const CONTAINER& FABRIC::Container () const { return Snapshot ().Container; }

   const std::vector<SERVICE>& FABRIC::Services () const { return Snapshot ().Services; }
   const std::vector<MODULE>&  FABRIC::Modules  () const { return Snapshot ().Modules; }

   // ---------------------------------------------------------------------------
   // CONSOLE - developer console, forwarded to the container's stream.
   // ---------------------------------------------------------------------------

   CONSOLE::CONSOLE (uint64_t twFabricIx) :
      m_twFabricIx (twFabricIx)
   {
   }

   void CONSOLE::Message (uint16_t wMethod, const char* sText) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_CONSOLE, wMethod);

      Packet.Write_Qword (m_twFabricIx);
      Packet.Write_Text  (sText);

      Packet.Send ();
   }

   void CONSOLE::Log             (const char* sText) const { Message (kSNEEZE_ABI_METHOD_CONSOLE_LOG,             sText); }
   void CONSOLE::Debug           (const char* sText) const { Message (kSNEEZE_ABI_METHOD_CONSOLE_DEBUG,           sText); }
   void CONSOLE::Info            (const char* sText) const { Message (kSNEEZE_ABI_METHOD_CONSOLE_INFO,            sText); }
   void CONSOLE::Warn            (const char* sText) const { Message (kSNEEZE_ABI_METHOD_CONSOLE_WARN,            sText); }
   void CONSOLE::Error           (const char* sText) const { Message (kSNEEZE_ABI_METHOD_CONSOLE_ERROR,           sText); }
   void CONSOLE::Group           (const char* sText) const { Message (kSNEEZE_ABI_METHOD_CONSOLE_GROUP,           sText); }
   void CONSOLE::Group_Collapsed (const char* sText) const { Message (kSNEEZE_ABI_METHOD_CONSOLE_GROUP_COLLAPSED, sText); }
   void CONSOLE::Count           (const char* sText) const { Message (kSNEEZE_ABI_METHOD_CONSOLE_COUNT,           sText); }
   void CONSOLE::Count_Reset     (const char* sText) const { Message (kSNEEZE_ABI_METHOD_CONSOLE_COUNT_RESET,     sText); }
   void CONSOLE::Time            (const char* sText) const { Message (kSNEEZE_ABI_METHOD_CONSOLE_TIME,            sText); }
   void CONSOLE::Time_End        (const char* sText) const { Message (kSNEEZE_ABI_METHOD_CONSOLE_TIME_END,        sText); }
   void CONSOLE::Time_Log        (const char* sText) const { Message (kSNEEZE_ABI_METHOD_CONSOLE_TIME_LOG,        sText); }

   void CONSOLE::Assert (bool bCondition, const char* sText) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_CONSOLE, kSNEEZE_ABI_METHOD_CONSOLE_ASSERT);

      Packet.Write_Qword  (m_twFabricIx);
      Packet.Write_Number (bCondition ? 1 : 0);
      Packet.Write_Text   (sText);

      Packet.Send ();
   }

   void CONSOLE::Group_End () const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_CONSOLE, kSNEEZE_ABI_METHOD_CONSOLE_GROUP_END);

      Packet.Write_Qword (m_twFabricIx);

      Packet.Send ();
   }

   // ---------------------------------------------------------------------------
   // STORAGE - persistent JSON document store. An empty path ("") addresses the
   // scope's whole root document.
   // ---------------------------------------------------------------------------

   STORAGE::STORAGE (uint64_t twFabricIx) :
      m_twFabricIx (twFabricIx)
   {
   }

   bool STORAGE::Has (eSNEEZE_ABI_SILO_SCOPE eScope, const char* sPath) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_STORAGE, kSNEEZE_ABI_METHOD_STORAGE_HAS);

      Packet.Write_Qword  (m_twFabricIx);
      Packet.Write_Number ((int32_t) eScope);
      Packet.Write_Text   (sPath);

      return Packet.Send () != 0;
   }

   bool STORAGE::Set (eSNEEZE_ABI_SILO_SCOPE eScope, const char* sPath, const char* sJson) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_STORAGE, kSNEEZE_ABI_METHOD_STORAGE_SET);

      Packet.Write_Qword  (m_twFabricIx);
      Packet.Write_Number ((int32_t) eScope);
      Packet.Write_Text   (sPath);
      Packet.Write_Text   (sJson);

      return Packet.Send () != 0;
   }

   bool STORAGE::Remove (eSNEEZE_ABI_SILO_SCOPE eScope, const char* sPath) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_STORAGE, kSNEEZE_ABI_METHOD_STORAGE_REMOVE);

      Packet.Write_Qword  (m_twFabricIx);
      Packet.Write_Number ((int32_t) eScope);
      Packet.Write_Text   (sPath);

      return Packet.Send () != 0;
   }

   int64_t STORAGE::Get_Into (eSNEEZE_ABI_SILO_SCOPE eScope, const char* sPath, uint8_t* aByte, int32_t nSize) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_STORAGE, kSNEEZE_ABI_METHOD_STORAGE_GET);

      Packet.Write_Qword  (m_twFabricIx);
      Packet.Write_Number ((int32_t) eScope);
      Packet.Write_Text   (sPath);
      Packet.Write_Bytes  (aByte, nSize);

      return Packet.Send ();
   }

   std::optional<std::string> STORAGE::Get (eSNEEZE_ABI_SILO_SCOPE eScope, const char* sPath) const
   {
      std::optional<std::string> sResult;
      std::vector<uint8_t>       aByte (256);
      int64_t                    nProbe = Get_Into (eScope, sPath, aByte.data (), (int32_t) aByte.size ());

      if (nProbe > 0)
      {
         size_t nSizeNeeded = (size_t) nProbe;
         bool   bValid      = true;

         if (nSizeNeeded > aByte.size ())
         {
            aByte.assign (nSizeNeeded, 0);

            int64_t nAgain = Get_Into (eScope, sPath, aByte.data (), (int32_t) aByte.size ());

            if (nAgain > 0)
            {
               nSizeNeeded = (size_t) nAgain;
            }
            else
            {
               bValid = false;
            }
         }

         if (bValid)
         {
            size_t nCount = (nSizeNeeded < aByte.size ()) ? nSizeNeeded : aByte.size ();

            sResult = std::string (reinterpret_cast<const char*> (aByte.data ()), nCount);
         }
      }

      return sResult;
   }

   // ---------------------------------------------------------------------------
   // DATA - the fabric's read-only config "Data" tree (Has and Get only, no scope).
   // ---------------------------------------------------------------------------

   DATA::DATA (uint64_t twFabricIx) :
      m_twFabricIx (twFabricIx)
   {
   }

   bool DATA::Has (const char* sPath) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_DATA, kSNEEZE_ABI_METHOD_DATA_HAS);

      Packet.Write_Qword (m_twFabricIx);
      Packet.Write_Text  (sPath);

      return Packet.Send () != 0;
   }

   int64_t DATA::Get_Into (const char* sPath, uint8_t* aByte, int32_t nSize) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_DATA, kSNEEZE_ABI_METHOD_DATA_GET);

      Packet.Write_Qword (m_twFabricIx);
      Packet.Write_Text  (sPath);
      Packet.Write_Bytes (aByte, nSize);

      return Packet.Send ();
   }

   std::optional<std::string> DATA::Get (const char* sPath) const
   {
      std::optional<std::string> sResult;
      std::vector<uint8_t>       aByte (256);
      int64_t                    nProbe = Get_Into (sPath, aByte.data (), (int32_t) aByte.size ());

      if (nProbe > 0)
      {
         size_t nSizeNeeded = (size_t) nProbe;
         bool   bValid      = true;

         if (nSizeNeeded > aByte.size ())
         {
            aByte.assign (nSizeNeeded, 0);

            int64_t nAgain = Get_Into (sPath, aByte.data (), (int32_t) aByte.size ());

            if (nAgain > 0)
            {
               nSizeNeeded = (size_t) nAgain;
            }
            else
            {
               bValid = false;
            }
         }

         if (bValid)
         {
            size_t nCount = (nSizeNeeded < aByte.size ()) ? nSizeNeeded : aByte.size ();

            sResult = std::string (reinterpret_cast<const char*> (aByte.data ()), nCount);
         }
      }

      return sResult;
   }

   // ---------------------------------------------------------------------------
   // SCENE - node-tree construction on the fabric's container.
   // ---------------------------------------------------------------------------

   SCENE::SCENE (uint64_t twFabricIx) :
      m_twFabricIx (twFabricIx)
   {
   }

   NODE SCENE::Node_Root (const SNEEZE_ABI_MAPOBJECT& pObject) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_SCENE, kSNEEZE_ABI_METHOD_SCENE_NODE_ROOT);

      Packet.Write_Qword (m_twFabricIx);
      Packet.Write_Bytes (pObject.Pointer (), (int32_t) SNEEZE_ABI_MAPOBJECT::SIZE);

      return NODE ((uint64_t) Packet.Send ());
   }

   NODE SCENE::Node_Map (const char* sPath) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_SCENE, kSNEEZE_ABI_METHOD_SCENE_NODE_MAP);

      Packet.Write_Qword (m_twFabricIx);
      Packet.Write_Text  (sPath);

      return NODE ((uint64_t) Packet.Send ());
   }

   NODE SCENE::Node_Open (const SNEEZE_ABI_MAPOBJECT& pObject) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_SCENE, kSNEEZE_ABI_METHOD_SCENE_NODE_OPEN);

      Packet.Write_Bytes (pObject.Pointer (), (int32_t) SNEEZE_ABI_MAPOBJECT::SIZE);

      return NODE ((uint64_t) Packet.Send ());
   }

   bool SCENE::Node_Close (NODE pNode) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_SCENE, kSNEEZE_ABI_METHOD_SCENE_NODE_CLOSE);

      Packet.Write_Qword (pNode.Composed ());

      return Packet.Send () != 0;
   }

   // ---------------------------------------------------------------------------
   // NODE - a live scene object, mutated by its composed index.
   // ---------------------------------------------------------------------------

   NODE::NODE () :
      m_qwComposed (SNEEZE_OBJECTIX_ERROR)
   {
   }

   NODE::NODE (uint64_t qwComposed) :
      m_qwComposed (qwComposed)
   {
   }

   uint64_t NODE::Composed () const { return m_qwComposed; }
   uint16_t NODE::Class    () const { return SNEEZE_OBJECTIX_CLASS (m_qwComposed); }
   uint64_t NODE::ObjectIx () const { return SNEEZE_OBJECTIX_INDEX (m_qwComposed); }

   bool NODE::IsValid () const
   {
      return (m_qwComposed != SNEEZE_OBJECTIX_ERROR)  &&  (m_qwComposed != 0);
   }

   void NODE::Position (double dX, double dY, double dZ) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NODE, kSNEEZE_ABI_METHOD_NODE_POSITION);

      Packet.Write_Qword  (m_qwComposed);
      Packet.Write_Double (dX);
      Packet.Write_Double (dY);
      Packet.Write_Double (dZ);

      Packet.Send ();
   }

   void NODE::Rotation (double dX, double dY, double dZ, double dW) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NODE, kSNEEZE_ABI_METHOD_NODE_ROTATION);

      Packet.Write_Qword  (m_qwComposed);
      Packet.Write_Double (dX);
      Packet.Write_Double (dY);
      Packet.Write_Double (dZ);
      Packet.Write_Double (dW);

      Packet.Send ();
   }

   void NODE::Scale (double dScale) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NODE, kSNEEZE_ABI_METHOD_NODE_SCALE);

      Packet.Write_Qword  (m_qwComposed);
      Packet.Write_Double (dScale);

      Packet.Send ();
   }

   void NODE::Scale_Axes (double dX, double dY, double dZ) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NODE, kSNEEZE_ABI_METHOD_NODE_SCALE_AXES);

      Packet.Write_Qword  (m_qwComposed);
      Packet.Write_Double (dX);
      Packet.Write_Double (dY);
      Packet.Write_Double (dZ);

      Packet.Send ();
   }

   void NODE::Bound (double dX, double dY, double dZ) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NODE, kSNEEZE_ABI_METHOD_NODE_BOUND);

      Packet.Write_Qword  (m_qwComposed);
      Packet.Write_Double (dX);
      Packet.Write_Double (dY);
      Packet.Write_Double (dZ);

      Packet.Send ();
   }

   void NODE::Name (const char* sName) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NODE, kSNEEZE_ABI_METHOD_NODE_NAME);

      Packet.Write_Qword (m_qwComposed);
      Packet.Write_Text  (sName);

      Packet.Send ();
   }

   void NODE::Resource (const char* sUrl) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NODE, kSNEEZE_ABI_METHOD_NODE_RESOURCE);

      Packet.Write_Qword (m_qwComposed);
      Packet.Write_Text  (sUrl);

      Packet.Send ();
   }

   void NODE::Panel (const char* sRml) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NODE, kSNEEZE_ABI_METHOD_NODE_PANEL);

      Packet.Write_Qword (m_qwComposed);
      Packet.Write_Text  (sRml);

      Packet.Send ();
   }

   // ---------------------------------------------------------------------------
   // CHRONO - the wall clock. Bare scalars (Time/Date) skip the struct; Now fills
   // a fresh MOMENT. The civil breakdown / formatting / parsing of a MOMENT lives
   // in sneeze_moment.cpp (fabric-agnostic); only the wall-clock reads here carry
   // the fabric.
   // ---------------------------------------------------------------------------

   CHRONO::CHRONO (uint64_t twFabricIx) :
      m_twFabricIx (twFabricIx)
   {
   }

   int64_t CHRONO::Time () const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_CHRONO, kSNEEZE_ABI_METHOD_CHRONO_TIME);

      Packet.Write_Qword (m_twFabricIx);

      return Packet.Send ();
   }

   int64_t CHRONO::Date () const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_CHRONO, kSNEEZE_ABI_METHOD_CHRONO_DATE);

      Packet.Write_Qword (m_twFabricIx);

      return Packet.Send ();
   }

   MOMENT CHRONO::Now () const { return MOMENT::From_Now (m_twFabricIx); }

   // ---------------------------------------------------------------------------
   // PERFORMANCE - the monotonic high-resolution clock, with a per-fabric origin.
   // ---------------------------------------------------------------------------

   PERFORMANCE::PERFORMANCE (uint64_t twFabricIx) :
      m_twFabricIx (twFabricIx)
   {
   }

   int64_t PERFORMANCE::Now () const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_PERFORMANCE, kSNEEZE_ABI_METHOD_PERFORMANCE_NOW);

      Packet.Write_Qword (m_twFabricIx);

      return Packet.Send ();
   }

   MOMENT PERFORMANCE::Origin () const { return MOMENT::From_Origin (m_twFabricIx); }

   // ---------------------------------------------------------------------------
   // TIMER - one-shot (Set) and repeating (Interval) callbacks. Both arm via
   // TIMER_SET with a bRepeat flag and return a twTimerIx (0 = failure).
   // ---------------------------------------------------------------------------

   TIMER::TIMER (uint64_t twFabricIx) :
      m_twFabricIx (twFabricIx)
   {
   }

   uint64_t TIMER::Arm (int32_t nValue, eSNEEZE_ABI_TIMER_UNIT eUnit, uint64_t qwParam, bool bRepeat) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_TIMER, kSNEEZE_ABI_METHOD_TIMER_SET);

      Packet.Write_Qword  (m_twFabricIx);
      Packet.Write_Number ((int32_t) eUnit);
      Packet.Write_Number (nValue);
      Packet.Write_Qword  (qwParam);
      Packet.Write_Number (bRepeat ? 1 : 0);

      return (uint64_t) Packet.Send ();
   }

   uint64_t TIMER::Set (int32_t nValue, eSNEEZE_ABI_TIMER_UNIT eUnit, uint64_t qwParam) const
   {
      return Arm (nValue, eUnit, qwParam, false);
   }
   
   uint64_t TIMER::Interval (int32_t nValue, eSNEEZE_ABI_TIMER_UNIT eUnit, uint64_t qwParam) const
   {
      return Arm (nValue, eUnit, qwParam, true);
   }

   bool TIMER::Clear (uint64_t twTimerIx) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_TIMER, kSNEEZE_ABI_METHOD_TIMER_CLEAR);

      Packet.Write_Qword (m_twFabricIx);
      Packet.Write_Qword (twTimerIx);

      return Packet.Send () != 0;
   }
}
