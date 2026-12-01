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

// The typed API surface: HOST and its subsystem views (CONSOLE, STORAGE, SCENE,
// FABRIC, ...) plus NODE. Each view is a thin, copyable handle that packs and
// sends the matching packet. Everything hangs off a HOST. Mirrors
// SneezeSDK/Rust/src/objects.rs.

#include "sneeze.h"
#include "sneeze_ffi.h"
#include "sneeze_snapshot.h"

#include <vector>

namespace SNEEZE
{
   // ---------------------------------------------------------------------------
   // HOST - the root handle. All subsystem views are reached through it.
   // ---------------------------------------------------------------------------

   HOST::HOST (uint64_t twFabricIx) :
      m_twFabricIx (twFabricIx)
   {
   }

   uint64_t HOST::Index () const { return m_twFabricIx; }

   CONSOLE     HOST::Console     () const { return CONSOLE     (m_twFabricIx); }
   STORAGE     HOST::Storage     () const { return STORAGE     (m_twFabricIx); }
   SCENE       HOST::Scene       () const { return SCENE       (m_twFabricIx); }
   FABRIC      HOST::Fabric      () const { return FABRIC      (m_twFabricIx); }
   DATA        HOST::Data        () const { return DATA        (m_twFabricIx); }
   SERVICES    HOST::Services    () const { return SERVICES    (m_twFabricIx); }
   CHRONO      HOST::Chrono      () const { return CHRONO      (m_twFabricIx); }
   PERFORMANCE HOST::Performance () const { return PERFORMANCE (m_twFabricIx); }
   TIMER       HOST::Timer       () const { return TIMER       (m_twFabricIx); }
   NETWORK     HOST::Network     () const { return NETWORK     (m_twFabricIx); }

   LOCATION HOST::Location () const
   {
      // Reference () is private on RESOURCE; HOST is a friend (mirrors Rust's
      // crate-private RESOURCE::Reference used only to build LOCATION).
      return LOCATION::New (Snapshot ().Resource.Reference ());
   }

   const RESOURCE&  HOST::Resource  () const { return Snapshot ().Resource; }
   const SIGNATURE& HOST::Signature () const { return Snapshot ().Signature; }
   const AGENT&     HOST::Agent     () const { return Snapshot ().Agent; }
   const CONTAINER& HOST::Container () const { return Snapshot ().Container; }

   const std::vector<MODULE>&  HOST::Modules  () const { return Snapshot ().Modules; }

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
   // SERVICES - the fabric's declared services, read-only and on-demand, keyed
   // by service name (the DATA dance, one level by name). Get returns the named
   // service's whole JSON object as text for the module to parse itself.
   // ---------------------------------------------------------------------------

   SERVICES::SERVICES (uint64_t twFabricIx) :
      m_twFabricIx (twFabricIx)
   {
   }

   bool SERVICES::Has (const char* sName) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_SERVICES, kSNEEZE_ABI_METHOD_SERVICES_HAS);

      Packet.Write_Qword (m_twFabricIx);
      Packet.Write_Text  (sName);

      return Packet.Send () != 0;
   }

   int64_t SERVICES::Get_Into (const char* sName, uint8_t* aByte, int32_t nSize) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_SERVICES, kSNEEZE_ABI_METHOD_SERVICES_GET);

      Packet.Write_Qword (m_twFabricIx);
      Packet.Write_Text  (sName);
      Packet.Write_Bytes (aByte, nSize);

      return Packet.Send ();
   }

   std::optional<std::string> SERVICES::Get (const char* sName) const
   {
      std::optional<std::string> sResult;
      std::vector<uint8_t>       aByte (256);
      int64_t                    nProbe = Get_Into (sName, aByte.data (), (int32_t) aByte.size ());

      if (nProbe > 0)
      {
         size_t nSizeNeeded = (size_t) nProbe;
         bool   bValid      = true;

         if (nSizeNeeded > aByte.size ())
         {
            aByte.assign (nSizeNeeded, 0);

            int64_t nAgain = Get_Into (sName, aByte.data (), (int32_t) aByte.size ());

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
   // SCENE - scene-global state (type 6). Methods (Ambient/Directional/Background
   // get/set) are not implemented yet; the view exists so HOST::Scene () is ready.
   // ---------------------------------------------------------------------------

   SCENE::SCENE (uint64_t twFabricIx) :
      m_twFabricIx (twFabricIx)
   {
   }

   // ---------------------------------------------------------------------------
   // FABRIC - the node-tree API on the fabric's container (type 7). Method order
   // matches sneeze_abi.h.
   // ---------------------------------------------------------------------------

   FABRIC::FABRIC (uint64_t twFabricIx) :
      m_twFabricIx (twFabricIx)
   {
   }

   // Connect a map service. Node_Map_Service takes a caller-filled struct; the _Ex
   // form names a service the host reads from the fabric's Services[name] and
   // fills the struct itself. Both hand the host a SNEEZE_ABI_MAP_SERVICE.
   bool FABRIC::Node_Map_Service (const MAP_SERVICE& service) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_FABRIC, kSNEEZE_ABI_METHOD_FABRIC_NODE_MAP_SERVICE);

      Packet.Write_Qword (m_twFabricIx);
      Packet.Write_Bytes (reinterpret_cast<const uint8_t*> (&service), (int32_t) SNEEZE_ABI_MAP_SERVICE_SIZE);

      return Packet.Send () != 0;
   }

   bool FABRIC::Node_Map_Service_Ex (const char* sName) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_FABRIC, kSNEEZE_ABI_METHOD_FABRIC_NODE_MAP_SERVICE_EX);

      Packet.Write_Qword (m_twFabricIx);
      Packet.Write_Text  (sName);

      return Packet.Send () != 0;
   }

   NODE FABRIC::Node_Map_Data (const char* sPath) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_FABRIC, kSNEEZE_ABI_METHOD_FABRIC_NODE_MAP_DATA);

      Packet.Write_Qword (m_twFabricIx);
      Packet.Write_Text  (sPath);

      return NODE ((uint64_t) Packet.Send ());
   }

   NODE FABRIC::Node_Root (const SNEEZE_ABI_MAPOBJECT& pObject) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_FABRIC, kSNEEZE_ABI_METHOD_FABRIC_NODE_ROOT);

      Packet.Write_Qword (m_twFabricIx);
      Packet.Write_Bytes (pObject.Pointer (), (int32_t) SNEEZE_ABI_MAPOBJECT::SIZE);

      return NODE ((uint64_t) Packet.Send ());
   }

   NODE FABRIC::Node_Open (const SNEEZE_ABI_MAPOBJECT& pObject) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_FABRIC, kSNEEZE_ABI_METHOD_FABRIC_NODE_OPEN);

      Packet.Write_Bytes (pObject.Pointer (), (int32_t) SNEEZE_ABI_MAPOBJECT::SIZE);

      return NODE ((uint64_t) Packet.Send ());
   }

   bool FABRIC::Node_Close (NODE pNode) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_FABRIC, kSNEEZE_ABI_METHOD_FABRIC_NODE_CLOSE);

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

   void NODE::Position_Set (double dX, double dY, double dZ) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NODE, kSNEEZE_ABI_METHOD_NODE_POSITION);

      Packet.Write_Qword  (m_qwComposed);
      Packet.Write_Double (dX);
      Packet.Write_Double (dY);
      Packet.Write_Double (dZ);

      Packet.Send ();
   }

   void NODE::Rotation_Set (double dX, double dY, double dZ, double dW) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NODE, kSNEEZE_ABI_METHOD_NODE_ROTATION);

      Packet.Write_Qword  (m_qwComposed);
      Packet.Write_Double (dX);
      Packet.Write_Double (dY);
      Packet.Write_Double (dZ);
      Packet.Write_Double (dW);

      Packet.Send ();
   }

   void NODE::Scale_Set (double dScale) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NODE, kSNEEZE_ABI_METHOD_NODE_SCALE);

      Packet.Write_Qword  (m_qwComposed);
      Packet.Write_Double (dScale);

      Packet.Send ();
   }

   void NODE::Scale_Axes_Set (double dX, double dY, double dZ) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NODE, kSNEEZE_ABI_METHOD_NODE_SCALE_AXES);

      Packet.Write_Qword  (m_qwComposed);
      Packet.Write_Double (dX);
      Packet.Write_Double (dY);
      Packet.Write_Double (dZ);

      Packet.Send ();
   }

   void NODE::Bound_Set (double dX, double dY, double dZ) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NODE, kSNEEZE_ABI_METHOD_NODE_BOUND);

      Packet.Write_Qword  (m_qwComposed);
      Packet.Write_Double (dX);
      Packet.Write_Double (dY);
      Packet.Write_Double (dZ);

      Packet.Send ();
   }

   void NODE::Name_Set (const char* sName) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NODE, kSNEEZE_ABI_METHOD_NODE_NAME);

      Packet.Write_Qword (m_qwComposed);
      Packet.Write_Text  (sName);

      Packet.Send ();
   }

   void NODE::Resource_Set (const char* sUrl) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NODE, kSNEEZE_ABI_METHOD_NODE_RESOURCE);

      Packet.Write_Qword (m_qwComposed);
      Packet.Write_Text  (sUrl);

      Packet.Send ();
   }

   void NODE::Panel_Set (const char* sRml) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NODE, kSNEEZE_ABI_METHOD_NODE_PANEL);

      Packet.Write_Qword (m_qwComposed);
      Packet.Write_Text  (sRml);

      Packet.Send ();
   }

#if defined (_MSC_VER) && !defined (__clang__)
#pragma warning (push)
#pragma warning (disable: 4996)
#elif defined (__GNUC__) || defined (__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif

   void NODE::Position (double dX, double dY, double dZ) const
   {
      Position_Set (dX, dY, dZ);
   }

   void NODE::Rotation (double dX, double dY, double dZ, double dW) const
   {
      Rotation_Set (dX, dY, dZ, dW);
   }

   void NODE::Scale (double dScale) const
   {
      Scale_Set (dScale);
   }

   void NODE::Scale_Axes (double dX, double dY, double dZ) const
   {
      Scale_Axes_Set (dX, dY, dZ);
   }

   void NODE::Bound (double dX, double dY, double dZ) const
   {
      Bound_Set (dX, dY, dZ);
   }

   void NODE::Name (const char* sName) const
   {
      Name_Set (sName);
   }

   void NODE::Resource (const char* sUrl) const
   {
      Resource_Set (sUrl);
   }

   void NODE::Panel (const char* sRml) const
   {
      Panel_Set (sRml);
   }

#if defined (_MSC_VER) && !defined (__clang__)
#pragma warning (pop)
#elif defined (__GNUC__) || defined (__clang__)
#pragma GCC diagnostic pop
#endif

   static bool Node_Doubles (uint64_t qwComposed, uint16_t wMethod, double* pValue, int32_t nCount)
   {
      bool bResult = false;

      if (pValue  &&  nCount > 0)
      {
         PACKET Packet (kSNEEZE_ABI_TYPE_NODE, wMethod);

         Packet.Write_Qword (qwComposed);
         Packet.Write_Bytes (pValue, nCount * (int32_t) sizeof (double));

         bResult = Packet.Send () == (int64_t) nCount * (int64_t) sizeof (double);
      }

      return bResult;
   }

   static std::string Node_Text (uint64_t qwComposed, uint16_t wMethod)
   {
      std::string          sResult;
      std::vector<uint8_t> aByte (256);
      PACKET               Packet (kSNEEZE_ABI_TYPE_NODE, wMethod);

      Packet.Write_Qword (qwComposed);
      Packet.Write_Bytes (aByte.data (), (int32_t) aByte.size ());

      int64_t nProbe = Packet.Send ();

      if (nProbe > 0)
      {
         size_t nSizeNeeded = (size_t) nProbe;
         bool   bValid      = true;

         if (nSizeNeeded > aByte.size ())
         {
            aByte.assign (nSizeNeeded, 0);

            PACKET PacketAgain (kSNEEZE_ABI_TYPE_NODE, wMethod);

            PacketAgain.Write_Qword (qwComposed);
            PacketAgain.Write_Bytes (aByte.data (), (int32_t) aByte.size ());

            int64_t nAgain = PacketAgain.Send ();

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

            sResult.assign (reinterpret_cast<const char*> (aByte.data ()), nCount);
         }
      }

      return sResult;
   }

   bool NODE::Position_Get (double* pX, double* pY, double* pZ) const
   {
      double aValue[3] = { 0.0, 0.0, 0.0 };
      bool   bResult   = Node_Doubles (m_qwComposed, kSNEEZE_ABI_METHOD_NODE_POSITION_GET, aValue, 3);

      if (bResult)
      {
         if (pX) *pX = aValue[0];
         if (pY) *pY = aValue[1];
         if (pZ) *pZ = aValue[2];
      }

      return bResult;
   }

   bool NODE::Rotation_Get (double* pX, double* pY, double* pZ, double* pW) const
   {
      double aValue[4] = { 0.0, 0.0, 0.0, 1.0 };
      bool   bResult   = Node_Doubles (m_qwComposed, kSNEEZE_ABI_METHOD_NODE_ROTATION_GET, aValue, 4);

      if (bResult)
      {
         if (pX) *pX = aValue[0];
         if (pY) *pY = aValue[1];
         if (pZ) *pZ = aValue[2];
         if (pW) *pW = aValue[3];
      }

      return bResult;
   }

   bool NODE::Scale_Get (double* pScale) const
   {
      double dScale  = 0.0;
      bool   bResult = Node_Doubles (m_qwComposed, kSNEEZE_ABI_METHOD_NODE_SCALE_GET, &dScale, 1);

      if (bResult  &&  pScale)
         *pScale = dScale;

      return bResult;
   }

   bool NODE::Scale_Axes_Get (double* pX, double* pY, double* pZ) const
   {
      double aValue[3] = { 0.0, 0.0, 0.0 };
      bool   bResult   = Node_Doubles (m_qwComposed, kSNEEZE_ABI_METHOD_NODE_SCALE_AXES_GET, aValue, 3);

      if (bResult)
      {
         if (pX) *pX = aValue[0];
         if (pY) *pY = aValue[1];
         if (pZ) *pZ = aValue[2];
      }

      return bResult;
   }

   bool NODE::Bound_Get (double* pX, double* pY, double* pZ) const
   {
      double aValue[3] = { 0.0, 0.0, 0.0 };
      bool   bResult   = Node_Doubles (m_qwComposed, kSNEEZE_ABI_METHOD_NODE_BOUND_GET, aValue, 3);

      if (bResult)
      {
         if (pX) *pX = aValue[0];
         if (pY) *pY = aValue[1];
         if (pZ) *pZ = aValue[2];
      }

      return bResult;
   }

   std::string NODE::Name_Get () const
   {
      return Node_Text (m_qwComposed, kSNEEZE_ABI_METHOD_NODE_NAME_GET);
   }

   std::string NODE::Resource_Get () const
   {
      return Node_Text (m_qwComposed, kSNEEZE_ABI_METHOD_NODE_RESOURCE_GET);
   }

   std::string NODE::Panel_Get () const
   {
      return Node_Text (m_qwComposed, kSNEEZE_ABI_METHOD_NODE_PANEL_GET);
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

   // ---------------------------------------------------------------------------
   // NETWORK - the fabric's window onto the network. Request_Open hands back a
   // REQUEST handle (0 = refused); the URL is resolved host-side against the
   // fabric's own URL.
   // ---------------------------------------------------------------------------

   NETWORK::NETWORK (uint64_t twFabricIx) :
      m_twFabricIx (twFabricIx)
   {
   }

   REQUEST NETWORK::Request_Open (eSNEEZE_ABI_REQUEST_VERB eVerb, const char* sUrl) const
   {
      return Request_Open_Ex (eVerb, sUrl, "");
   }

   REQUEST NETWORK::Request_Open_Ex (eSNEEZE_ABI_REQUEST_VERB eVerb, const char* sUrl, const char* sIntegrity) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NETWORK, kSNEEZE_ABI_METHOD_NETWORK_REQUEST_OPEN);

      Packet.Write_Qword  (m_twFabricIx);
      Packet.Write_Number ((int32_t) eVerb);
      Packet.Write_Text   (sUrl);
      Packet.Write_Text   (sIntegrity);

      return REQUEST ((uint64_t) Packet.Send ());
   }

   SOCKET NETWORK::Socket_Open (const char* sUrl) const
   {
      return Socket_Open_Ex (sUrl, "");
   }

   SOCKET NETWORK::Socket_Open_Ex (const char* sUrl, const char* sProtocol) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NETWORK, kSNEEZE_ABI_METHOD_NETWORK_SOCKET_OPEN);

      Packet.Write_Qword (m_twFabricIx);
      Packet.Write_Text  (sUrl);
      Packet.Write_Text  (sProtocol);

      return SOCKET ((uint64_t) Packet.Send ());
   }

   IO NETWORK::Io_Open (const char* sUrl) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NETWORK, kSNEEZE_ABI_METHOD_NETWORK_IO_OPEN);

      Packet.Write_Qword (m_twFabricIx);
      Packet.Write_Text  (sUrl);

      return IO ((uint64_t) Packet.Send ());
   }

   // ---------------------------------------------------------------------------
   // REQUEST - one HTTP exchange. Every method past OPEN is addressed by the
   // request handle alone, so the packets are uniform: the handle, then whatever
   // that method needs.
   // ---------------------------------------------------------------------------

   REQUEST::REQUEST () :
      m_twRequestIx (0)
   {
   }

   REQUEST::REQUEST (uint64_t twRequestIx) :
      m_twRequestIx (twRequestIx)
   {
   }

   uint64_t REQUEST::Index   () const { return m_twRequestIx; }
   bool     REQUEST::IsValid () const { return m_twRequestIx != 0; }

   // The shape shared by every handle-only scalar read (State/Status/Size/cached).
   int64_t REQUEST::Scalar (uint16_t wMethod) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NETWORK, wMethod);

      Packet.Write_Qword (m_twRequestIx);

      return Packet.Send ();
   }

   bool REQUEST::Header_Set (const char* sName, const char* sValue) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NETWORK, kSNEEZE_ABI_METHOD_NETWORK_REQUEST_HEADER_SET);

      Packet.Write_Qword (m_twRequestIx);
      Packet.Write_Text  (sName);
      Packet.Write_Text  (sValue);

      return Packet.Send () != 0;
   }

   bool REQUEST::Timeout_Set (int32_t nMilli) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NETWORK, kSNEEZE_ABI_METHOD_NETWORK_REQUEST_TIMEOUT_SET);

      Packet.Write_Qword  (m_twRequestIx);
      Packet.Write_Number (nMilli);

      return Packet.Send () != 0;
   }

   bool REQUEST::Issue (const uint8_t* aByte, int32_t nSize) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NETWORK, kSNEEZE_ABI_METHOD_NETWORK_REQUEST_SEND);

      Packet.Write_Qword (m_twRequestIx);
      Packet.Write_Bytes (aByte, nSize);

      return Packet.Send () != 0;
   }

   bool REQUEST::Send () const
   {
      return Issue (nullptr, 0);
   }

   bool REQUEST::Send_Text (const char* sText) const
   {
      int32_t nSize = 0;

      while (sText != nullptr  &&  sText[nSize] != '\0')
         ++nSize;

      return Issue (reinterpret_cast<const uint8_t*> (sText), nSize);
   }

   bool REQUEST::Send_Bytes (const uint8_t* aByte, int32_t nSize) const
   {
      return Issue (aByte, nSize);
   }

   bool REQUEST::Abort () const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NETWORK, kSNEEZE_ABI_METHOD_NETWORK_REQUEST_ABORT);

      Packet.Write_Qword (m_twRequestIx);

      return Packet.Send () != 0;
   }

   bool REQUEST::Close () const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NETWORK, kSNEEZE_ABI_METHOD_NETWORK_REQUEST_CLOSE);

      Packet.Write_Qword (m_twRequestIx);

      return Packet.Send () != 0;
   }

   eSNEEZE_ABI_REQUEST_STATE REQUEST::State () const
   {
      return (eSNEEZE_ABI_REQUEST_STATE) Scalar (kSNEEZE_ABI_METHOD_NETWORK_REQUEST_STATE);
   }

   int32_t REQUEST::Status   () const { return (int32_t) Scalar (kSNEEZE_ABI_METHOD_NETWORK_REQUEST_STATUS); }
   int64_t REQUEST::Size     () const { return           Scalar (kSNEEZE_ABI_METHOD_NETWORK_REQUEST_SIZE); }
   bool    REQUEST::IsCached () const { return           Scalar (kSNEEZE_ABI_METHOD_NETWORK_REQUEST_IS_CACHED) != 0; }

   int64_t REQUEST::Text_Into (uint16_t wMethod, uint8_t* aByte, int32_t nSize) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NETWORK, wMethod);

      Packet.Write_Qword (m_twRequestIx);
      Packet.Write_Bytes (aByte, nSize);

      return Packet.Send ();
   }

   // The STORAGE/DATA dance: one probe into a small buffer, then one exact
   // re-read if the value did not fit. Every string here is header-sized, so the
   // probe almost always wins.
   std::string REQUEST::Text_Get (uint16_t wMethod) const
   {
      std::string          sResult;
      std::vector<uint8_t> aByte (256);
      int64_t              nProbe = Text_Into (wMethod, aByte.data (), (int32_t) aByte.size ());

      if (nProbe > 0)
      {
         size_t nSizeNeeded = (size_t) nProbe;
         bool   bValid      = true;

         if (nSizeNeeded > aByte.size ())
         {
            aByte.assign (nSizeNeeded, 0);

            int64_t nAgain = Text_Into (wMethod, aByte.data (), (int32_t) aByte.size ());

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

   std::string REQUEST::Status_Text  () const { return Text_Get (kSNEEZE_ABI_METHOD_NETWORK_REQUEST_STATUS_TEXT); }
   std::string REQUEST::Url          () const { return Text_Get (kSNEEZE_ABI_METHOD_NETWORK_REQUEST_URL); }
   std::string REQUEST::Header_All   () const { return Text_Get (kSNEEZE_ABI_METHOD_NETWORK_REQUEST_HEADER_ALL); }
   std::string REQUEST::Content_Type () const { return Text_Get (kSNEEZE_ABI_METHOD_NETWORK_REQUEST_CONTENT_TYPE); }
   std::string REQUEST::Error        () const { return Text_Get (kSNEEZE_ABI_METHOD_NETWORK_REQUEST_ERROR); }

   std::string REQUEST::Header (const char* sName) const
   {
      std::string          sResult;
      std::vector<uint8_t> aByte (256);
      bool                 bValid = true;
      int64_t              nProbe = 0;

      {
         PACKET Packet (kSNEEZE_ABI_TYPE_NETWORK, kSNEEZE_ABI_METHOD_NETWORK_REQUEST_HEADER_GET);

         Packet.Write_Qword (m_twRequestIx);
         Packet.Write_Text  (sName);
         Packet.Write_Bytes (aByte.data (), (int32_t) aByte.size ());

         nProbe = Packet.Send ();
      }

      if (nProbe > 0)
      {
         size_t nSizeNeeded = (size_t) nProbe;

         if (nSizeNeeded > aByte.size ())
         {
            aByte.assign (nSizeNeeded, 0);

            PACKET Packet (kSNEEZE_ABI_TYPE_NETWORK, kSNEEZE_ABI_METHOD_NETWORK_REQUEST_HEADER_GET);

            Packet.Write_Qword (m_twRequestIx);
            Packet.Write_Text  (sName);
            Packet.Write_Bytes (aByte.data (), (int32_t) aByte.size ());

            int64_t nAgain = Packet.Send ();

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

   // Bodies are the one read that can be megabytes, so this asks for the size
   // first (a zero-length buffer is a size query the host answers without
   // writing) and then reads it exactly, rather than probing into a small buffer
   // the way the header-sized strings above do.
   std::vector<uint8_t> REQUEST::Body () const
   {
      std::vector<uint8_t> aResult;
      int64_t              nNeeded = Text_Into (kSNEEZE_ABI_METHOD_NETWORK_REQUEST_BODY, nullptr, 0);

      if (nNeeded > 0)
      {
         aResult.assign ((size_t) nNeeded, 0);

         int64_t nRead = Text_Into (kSNEEZE_ABI_METHOD_NETWORK_REQUEST_BODY, aResult.data (), (int32_t) aResult.size ());

         // The body cannot grow between the two calls (the host snapshots it on
         // completion), so a short read means the handle went away underneath us.
         if (nRead <= 0)
         {
            aResult.clear ();
         }
         else if ((size_t) nRead < aResult.size ())
         {
            aResult.resize ((size_t) nRead);
         }
      }

      return aResult;
   }

   std::string REQUEST::Text () const
   {
      std::vector<uint8_t> aBody = Body ();

      return std::string (reinterpret_cast<const char*> (aBody.data ()), aBody.size ());
   }

   // ---------------------------------------------------------------------------
   // SOCKET - one WebSocket connection. Same uniform packet shape as REQUEST: the
   // handle, then whatever the method needs.
   // ---------------------------------------------------------------------------

   SOCKET::SOCKET () :
      m_twSocketIx (0)
   {
   }

   SOCKET::SOCKET (uint64_t twSocketIx) :
      m_twSocketIx (twSocketIx)
   {
   }

   uint64_t SOCKET::Index   () const { return m_twSocketIx; }
   bool     SOCKET::IsValid () const { return m_twSocketIx != 0; }

   int64_t SOCKET::Scalar (uint16_t wMethod) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NETWORK, wMethod);

      Packet.Write_Qword (m_twSocketIx);

      return Packet.Send ();
   }

   int64_t SOCKET::Text_Into (uint16_t wMethod, uint8_t* aByte, int32_t nSize) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NETWORK, wMethod);

      Packet.Write_Qword (m_twSocketIx);
      Packet.Write_Bytes (aByte, nSize);

      return Packet.Send ();
   }

   std::string SOCKET::Text_Get (uint16_t wMethod) const
   {
      std::string          sResult;
      std::vector<uint8_t> aByte (256);
      int64_t              nProbe = Text_Into (wMethod, aByte.data (), (int32_t) aByte.size ());

      if (nProbe > 0)
      {
         size_t nSizeNeeded = (size_t) nProbe;
         bool   bValid      = true;

         if (nSizeNeeded > aByte.size ())
         {
            aByte.assign (nSizeNeeded, 0);

            int64_t nAgain = Text_Into (wMethod, aByte.data (), (int32_t) aByte.size ());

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

   bool SOCKET::Issue (uint16_t wMethod, const uint8_t* aByte, int32_t nSize) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NETWORK, wMethod);

      Packet.Write_Qword (m_twSocketIx);
      Packet.Write_Bytes (aByte, nSize);

      return Packet.Send () != 0;
   }

   bool SOCKET::Send_Text (const char* sText) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NETWORK, kSNEEZE_ABI_METHOD_NETWORK_SOCKET_SEND_TEXT);

      Packet.Write_Qword (m_twSocketIx);
      Packet.Write_Text  (sText);

      return Packet.Send () != 0;
   }

   bool SOCKET::Send_Bytes (const uint8_t* aByte, int32_t nSize) const
   {
      return Issue (kSNEEZE_ABI_METHOD_NETWORK_SOCKET_SEND_BINARY, aByte, nSize);
   }

   // A message is only taken once it has somewhere to fit, so the size query
   // first is not merely an optimization - it is what keeps a message that would
   // not fit from being consumed and lost.
   std::vector<uint8_t> SOCKET::Recv () const
   {
      std::vector<uint8_t> aResult;
      int64_t              nNeeded = Text_Into (kSNEEZE_ABI_METHOD_NETWORK_SOCKET_RECV, nullptr, 0);

      if (nNeeded > 0)
      {
         aResult.assign ((size_t) nNeeded, 0);

         int64_t nRead = Text_Into (kSNEEZE_ABI_METHOD_NETWORK_SOCKET_RECV, aResult.data (), (int32_t) aResult.size ());

         if (nRead <= 0)
         {
            aResult.clear ();
         }
         else if ((size_t) nRead < aResult.size ())
         {
            aResult.resize ((size_t) nRead);
         }
      }

      return aResult;
   }

   std::string SOCKET::Recv_Text () const
   {
      std::vector<uint8_t> aData = Recv ();

      return std::string (reinterpret_cast<const char*> (aData.data ()), aData.size ());
   }

   bool SOCKET::Close () const
   {
      return Close (1000, "");
   }

   bool SOCKET::Close (int32_t wCode, const char* sReason) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NETWORK, kSNEEZE_ABI_METHOD_NETWORK_SOCKET_CLOSE);

      Packet.Write_Qword  (m_twSocketIx);
      Packet.Write_Number (wCode);
      Packet.Write_Text   (sReason);

      return Packet.Send () != 0;
   }

   bool SOCKET::Free () const
   {
      return Scalar (kSNEEZE_ABI_METHOD_NETWORK_SOCKET_FREE) != 0;
   }

   eSNEEZE_ABI_SOCKET_STATE SOCKET::State () const
   {
      return (eSNEEZE_ABI_SOCKET_STATE) Scalar (kSNEEZE_ABI_METHOD_NETWORK_SOCKET_STATE);
   }

   int64_t SOCKET::Buffered () const { return Scalar (kSNEEZE_ABI_METHOD_NETWORK_SOCKET_BUFFERED); }

   std::string SOCKET::Url      () const { return Text_Get (kSNEEZE_ABI_METHOD_NETWORK_SOCKET_URL); }
   std::string SOCKET::Protocol () const { return Text_Get (kSNEEZE_ABI_METHOD_NETWORK_SOCKET_PROTOCOL); }
   std::string SOCKET::Error    () const { return Text_Get (kSNEEZE_ABI_METHOD_NETWORK_SOCKET_ERROR); }

   // ---------------------------------------------------------------------------
   // IO - one Socket.IO connection.
   // ---------------------------------------------------------------------------

   IO::IO () :
      m_twIoIx (0)
   {
   }

   IO::IO (uint64_t twIoIx) :
      m_twIoIx (twIoIx)
   {
   }

   uint64_t IO::Index   () const { return m_twIoIx; }
   bool     IO::IsValid () const { return m_twIoIx != 0; }

   int64_t IO::Scalar (uint16_t wMethod) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NETWORK, wMethod);

      Packet.Write_Qword (m_twIoIx);

      return Packet.Send ();
   }

   int64_t IO::Text_Into (uint16_t wMethod, uint8_t* aByte, int32_t nSize) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NETWORK, wMethod);

      Packet.Write_Qword (m_twIoIx);
      Packet.Write_Bytes (aByte, nSize);

      return Packet.Send ();
   }

   std::string IO::Text_Get (uint16_t wMethod) const
   {
      std::string          sResult;
      std::vector<uint8_t> aByte (256);
      int64_t              nProbe = Text_Into (wMethod, aByte.data (), (int32_t) aByte.size ());

      if (nProbe > 0)
      {
         size_t nSizeNeeded = (size_t) nProbe;
         bool   bValid      = true;

         if (nSizeNeeded > aByte.size ())
         {
            aByte.assign (nSizeNeeded, 0);

            int64_t nAgain = Text_Into (wMethod, aByte.data (), (int32_t) aByte.size ());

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

   bool IO::Issue (uint16_t wMethod, const char* sEvent, const uint8_t* aByte, int32_t nSize, bool bAck, uint64_t qwParam) const
   {
      PACKET Packet (kSNEEZE_ABI_TYPE_NETWORK, wMethod);

      Packet.Write_Qword (m_twIoIx);
      Packet.Write_Text  (sEvent);
      Packet.Write_Bytes (aByte, nSize);

      if (bAck)
      {
         Packet.Write_Qword (qwParam);
      }

      return Packet.Send () != 0;
   }

   std::vector<uint8_t> IO::Pop (uint16_t wMethod) const
   {
      std::vector<uint8_t> aResult;
      int64_t              nNeeded = Text_Into (wMethod, nullptr, 0);

      if (nNeeded > 0)
      {
         aResult.assign ((size_t) nNeeded, 0);

         int64_t nRead = Text_Into (wMethod, aResult.data (), (int32_t) aResult.size ());

         if (nRead <= 0)
         {
            aResult.clear ();
         }
         else if ((size_t) nRead < aResult.size ())
         {
            aResult.resize ((size_t) nRead);
         }
      }

      return aResult;
   }

   bool IO::Emit_Text (const char* sEvent, const char* sText) const
   {
      int32_t nSize = 0;

      while (sText != nullptr  &&  sText[nSize] != '\0')
      {
         ++nSize;
      }

      return Issue (kSNEEZE_ABI_METHOD_NETWORK_IO_EMIT_TEXT, sEvent, reinterpret_cast<const uint8_t*> (sText), nSize, false, 0);
   }

   bool IO::Emit_Bytes (const char* sEvent, const uint8_t* aByte, int32_t nSize) const
   {
      return Issue (kSNEEZE_ABI_METHOD_NETWORK_IO_EMIT_BINARY, sEvent, aByte, nSize, false, 0);
   }

   bool IO::Emit_Text_Ex (const char* sEvent, const char* sText, uint64_t qwParam) const
   {
      int32_t nSize = 0;

      while (sText != nullptr  &&  sText[nSize] != '\0')
      {
         ++nSize;
      }

      return Issue (kSNEEZE_ABI_METHOD_NETWORK_IO_EMIT_TEXT_EX, sEvent, reinterpret_cast<const uint8_t*> (sText), nSize, true, qwParam);
   }

   bool IO::Emit_Bytes_Ex (const char* sEvent, const uint8_t* aByte, int32_t nSize, uint64_t qwParam) const
   {
      return Issue (kSNEEZE_ABI_METHOD_NETWORK_IO_EMIT_BINARY_EX, sEvent, aByte, nSize, true, qwParam);
   }

   std::string          IO::Recv_Event    () const { return Text_Get (kSNEEZE_ABI_METHOD_NETWORK_IO_RECV_EVENT); }
   std::vector<uint8_t> IO::Recv          () const { return Pop (kSNEEZE_ABI_METHOD_NETWORK_IO_RECV); }
   std::string          IO::Recv_Text     () const { std::vector<uint8_t> aData = Recv (); return std::string (reinterpret_cast<const char*> (aData.data ()), aData.size ()); }
   std::vector<uint8_t> IO::Recv_Ack      () const { return Pop (kSNEEZE_ABI_METHOD_NETWORK_IO_RECV_ACK); }
   std::string          IO::Recv_Ack_Text () const { std::vector<uint8_t> aData = Recv_Ack (); return std::string (reinterpret_cast<const char*> (aData.data ()), aData.size ()); }

   bool IO::Close () const { return Scalar (kSNEEZE_ABI_METHOD_NETWORK_IO_CLOSE) != 0; }
   bool IO::Free  () const { return Scalar (kSNEEZE_ABI_METHOD_NETWORK_IO_FREE) != 0; }

   eSNEEZE_ABI_IO_STATE IO::State    () const { return (eSNEEZE_ABI_IO_STATE) Scalar (kSNEEZE_ABI_METHOD_NETWORK_IO_STATE); }
   int64_t              IO::Buffered () const { return Scalar (kSNEEZE_ABI_METHOD_NETWORK_IO_BUFFERED); }
   std::string          IO::Url      () const { return Text_Get (kSNEEZE_ABI_METHOD_NETWORK_IO_URL); }
   std::string          IO::Error    () const { return Text_Get (kSNEEZE_ABI_METHOD_NETWORK_IO_ERROR); }
}
