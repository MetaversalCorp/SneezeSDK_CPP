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

// ===========================================================================
// sneeze.h - the guest-side C++ SDK for Sneeze WASM modules.
//
// This is the ergonomic C++ binding that layers on top of the canonical ABI
// (sneeze_abi.h). A module talks to the engine through exactly one host import
// (Sneeze.Call) and a handful of exports; this SDK hides that behind typed
// objects, mirroring the Rust SDK (see SneezeSDK/Rust) class for class.
//
// The object model is rooted at a FABRIC. The engine hands your INSTANCE::Open
// a FABRIC; from it you reach CONSOLE, STORAGE, DATA, SCENE, and the immutable
// Open snapshot views. Nodes are mutated through NODE. Builders are
// SNEEZE_ABI_MAPOBJECT values filled then handed to SCENE.
//
// You implement the lifecycle by subclassing INSTANCE and placing
// SNEEZE_INSTANCE (YOUR_TYPE) once. Example:
//
//       #include "sneeze.h"
//
//       class MY_MODULE : public SNEEZE::INSTANCE
//       {
//       public:
//          void Open (SNEEZE::FABRIC pFabric) override
//          {
//             pFabric.Console ().Log ("hello from wasm");
//
//             SNEEZE::SNEEZE_ABI_MAPOBJECT pRoot = SNEEZE::SNEEZE_ABI_MAPOBJECT::Physical ();
//             pRoot.Name ("Stool").Reference ("assets/Stool.glb");
//             pFabric.Scene ().Node_Root (pRoot);
//          }
//       };
//
//       SNEEZE_INSTANCE (MY_MODULE);
//
// The ABI contract is sneeze_abi.h; this SDK mirrors it.
// ===========================================================================

#ifndef SNEEZE_H
#define SNEEZE_H

#include <cstdint>
#include <string>
#include <optional>
#include <vector>

#include "sneeze_abi.h"

namespace SNEEZE
{
   class FABRIC;
   class CONSOLE;
   class STORAGE;
   class DATA;
   class SCENE;
   class NODE;
   class LOCATION;
   class RESOURCE;
   class CONTAINER;
   class SIGNATURE;
   class AGENT;
   class SERVICE;
   class MODULE;
   class SNEEZE_ABI_MAPOBJECT;

   // ---------------------------------------------------------------------------
   // INSTANCE - the lifecycle a guest module implements. Subclass and override
   // only what you use; defaults are no-ops. Wire it up with SNEEZE_INSTANCE.
   // Because one WASM instance can serve several fabrics at once, key any
   // per-fabric state you retain by FABRIC::Index ().
   // ---------------------------------------------------------------------------

   class INSTANCE
   {
   public:
      virtual ~INSTANCE ();

      virtual void Init ();
      virtual void Open (FABRIC pFabric);
      virtual void Close (FABRIC pFabric);
      virtual void Shutdown ();
   };

   // ---------------------------------------------------------------------------
   // SNEEZE_ABI_MAPOBJECT - the 528-byte map-object wire struct and its fluent
   // builder. Fill one in guest memory, then hand it to SCENE::Node_Root /
   // SCENE::Node_Open. Layout mirrors sneeze_abi.h field for field.
   // ---------------------------------------------------------------------------

   class SNEEZE_ABI_MAPOBJECT
   {
   public:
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

      // dwColor is 0xRRGGBB, packed into fColor's bits (the engine reads the bits).
      SNEEZE_ABI_MAPOBJECT& Properties_Celestial (float fMass, float fGravity, uint32_t dwColor, float fBrightness, float fReflectivity);
      SNEEZE_ABI_MAPOBJECT& Properties_Light     (float fOpeningAngle, float fFalloffAngle, uint32_t dwColor, float fBrightness);

      uint64_t      Composed_Parent () const;
      const uint8_t* Pointer         () const;

   private:
      // Wire layout from sneeze_abi.h (struct tag, not the C++ builder class).
      tagSNEEZE_ABI_MAPOBJECT m_Object;
   };

   // ---------------------------------------------------------------------------
   // NODE - a live scene object, mutated by its composed index.
   // ---------------------------------------------------------------------------

   class NODE
   {
   public:
      NODE ();
      explicit NODE (uint64_t qwComposed);

      uint64_t Composed () const;
      uint16_t Class    () const;
      uint64_t ObjectIx () const;
      bool     IsValid  () const;

      void Position   (double dX, double dY, double dZ) const;
      void Scale      (double dScale) const;
      void Scale_Axes (double dX, double dY, double dZ) const;
      void Bound      (double dX, double dY, double dZ) const;
      void Name       (const char* sName) const;
      void Resource   (const char* sUrl) const;
      void Panel      (const char* sRml) const;

   private:
      friend class SCENE;

      uint64_t m_qwComposed;
   };

   // ---------------------------------------------------------------------------
   // CONSOLE / STORAGE / DATA / SCENE - singleton subsystems off a FABRIC.
   // ---------------------------------------------------------------------------

   class CONSOLE
   {
   public:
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

   private:
      friend class FABRIC;

      explicit CONSOLE (uint64_t twFabricIx);

      void Message (uint16_t wMethod, const char* sText) const;

      uint64_t m_twFabricIx;
   };

   class STORAGE
   {
   public:
      bool                     Has    (eSNEEZE_ABI_SILO_SCOPE eScope, const char* sPath) const;
      std::optional<std::string> Get  (eSNEEZE_ABI_SILO_SCOPE eScope, const char* sPath) const;
      bool                     Set    (eSNEEZE_ABI_SILO_SCOPE eScope, const char* sPath, const char* sJson) const;
      bool                     Remove (eSNEEZE_ABI_SILO_SCOPE eScope, const char* sPath) const;

   private:
      friend class FABRIC;

      explicit STORAGE (uint64_t twFabricIx);

      int64_t Get_Into (eSNEEZE_ABI_SILO_SCOPE eScope, const char* sPath, uint8_t* aByte, int32_t nSize) const;

      uint64_t m_twFabricIx;
   };

   class DATA
   {
   public:
      bool                     Has (const char* sPath) const;
      std::optional<std::string> Get (const char* sPath) const;

   private:
      friend class FABRIC;

      explicit DATA (uint64_t twFabricIx);

      int64_t Get_Into (const char* sPath, uint8_t* aByte, int32_t nSize) const;

      uint64_t m_twFabricIx;
   };

   class SCENE
   {
   public:
      NODE Node_Root  (const SNEEZE_ABI_MAPOBJECT& pObject) const;
      NODE Node_Map   (const char* sPath) const;
      NODE Node_Open  (const SNEEZE_ABI_MAPOBJECT& pObject) const;
      bool Node_Close (NODE pNode) const;

   private:
      friend class FABRIC;

      explicit SCENE (uint64_t twFabricIx);

      uint64_t m_twFabricIx;
   };

   // ---------------------------------------------------------------------------
   // Snapshot views - immutable Open snapshot, parsed once before Open runs.
   // String getters return pointers valid until the next Open (never NULL;
   // missing fields yield ""). DisplayName / DisplayOrganization / Origin return
   // owned strings, matching the Rust SDK.
   // ---------------------------------------------------------------------------

   class LOCATION
   {
   public:
      static LOCATION New (const char* sUrl);

      const char* Href     () const;
      const char* Protocol () const;
      const char* Host     () const;
      const char* Pathname () const;
      std::string Origin   () const;

   private:
      friend class FABRIC;

      LOCATION ();

      std::string m_sHref;
      std::string m_sProtocol;
      std::string m_sHost;
      std::string m_sPathname;
   };

   class RESOURCE
   {
   public:
      uint64_t    Id   () const;
      const char* Name () const;

   private:
      friend class FABRIC;
      friend struct SNAPSHOT_DATA;
      friend struct SNAPSHOT_PARSER;

      RESOURCE ();

      const char* Reference () const;

      std::string m_sId;
      std::string m_sName;
      std::string m_sReference;
   };

   class CONTAINER
   {
   public:
      const char* Name                () const;
      const char* Organization        () const;
      const char* OrganizationHash    () const;
      const char* Persona             () const;
      const char* PersonaHash         () const;
      const char* Fingerprint         () const;
      int32_t     Trust               () const;
      std::string DisplayName         () const;
      std::string DisplayOrganization () const;

   private:
      friend struct SNAPSHOT_DATA;
      friend struct SNAPSHOT_PARSER;

      CONTAINER ();

      std::string m_sContainer;
      std::string m_sOrganization;
      std::string m_sOrganizationHash;
      std::string m_sPersona;
      std::string m_sPersonaHash;
      std::string m_sFingerprint;
      int32_t     m_nTrust;
   };

   class SIGNATURE
   {
   public:
      const char* Algorithm      () const;
      bool        IsValid        () const;
      bool        IsChainTrusted () const;
      bool        IsChainExpired () const;

   private:
      friend struct SNAPSHOT_DATA;
      friend struct SNAPSHOT_PARSER;

      SIGNATURE ();

      std::string m_sAlgorithm;
      bool        m_bSignatureValid;
      bool        m_bChainTrusted;
      bool        m_bChainExpired;
   };

   class AGENT
   {
   public:
      const char* Browser_Name    () const;
      const char* Browser_Version () const;
      const char* Engine_Name     () const;
      const char* Engine_Version  () const;
      const char* Platform        () const;
      const char* Language        () const;

   private:
      friend struct SNAPSHOT_DATA;
      friend struct SNAPSHOT_PARSER;

      AGENT ();

      std::string m_sBrowser_Name;
      std::string m_sBrowser_Version;
      std::string m_sEngine_Name;
      std::string m_sEngine_Version;
      std::string m_sPlatform;
      std::string m_sLanguage;
   };

   class SERVICE
   {
   public:
      const char*              Name     () const;
      const char*              Type     () const;
      const char*              Endpoint () const;
      const std::vector<std::string>& Modules () const;

   private:
      friend struct SNAPSHOT_DATA;
      friend struct SNAPSHOT_PARSER;

      SERVICE ();

      std::string              m_sName;
      std::string              m_sType;
      std::string              m_sEndpoint;
      std::vector<std::string> m_aModule;
   };

   class MODULE
   {
   public:
      const char* Url  () const;
      const char* Hash () const;

   private:
      friend struct SNAPSHOT_DATA;
      friend struct SNAPSHOT_PARSER;

      MODULE ();

      std::string m_sUrl;
      std::string m_sHash;
   };

   // ---------------------------------------------------------------------------
   // FABRIC - the root handle. All subsystems are reached through it.
   // ---------------------------------------------------------------------------

   class FABRIC
   {
   public:
      explicit FABRIC (uint64_t twFabricIx);

      uint64_t Index () const;

      CONSOLE Console () const;
      STORAGE Storage () const;
      SCENE   Scene   () const;
      DATA    Data    () const;

      LOCATION                 Location  () const;
      const RESOURCE&          Resource  () const;
      const SIGNATURE&         Signature () const;
      const AGENT&             Agent     () const;
      const CONTAINER&         Container () const;
      const std::vector<SERVICE>& Services () const;
      const std::vector<MODULE>&  Modules  () const;

   private:
      uint64_t m_twFabricIx;
   };

   // Internal: parse the Open snapshot blob before INSTANCE::Open runs.
   void Snapshot_Load (int32_t nOffset, int32_t nSize);

   // Internal: memory exports and runtime init used by SNEEZE_INSTANCE.
   void    Runtime_Init ();
   int32_t Alloc  (int32_t nSize);
   void    Free   (int32_t nOffset, int32_t nSize);
   int64_t Notify (int32_t nOffset, int32_t nSize);

   INSTANCE* Instance_Get ();
   void      Instance_Set (INSTANCE* pInstance);
}

// ---------------------------------------------------------------------------
// SNEEZE_INSTANCE - generates the exports the engine looks up, delegating the
// lifecycle to a type that subclasses SNEEZE::INSTANCE. Place once in the
// module's translation unit.
// ---------------------------------------------------------------------------

#define SNEEZE_INSTANCE(T)                                                     \
   static T g_Sneeze_Instance;                                                 \
   static void Sneeze_Instance_Register ()                                     \
   {                                                                           \
      SNEEZE::Runtime_Init ();                                                 \
      SNEEZE::Instance_Set (&g_Sneeze_Instance);                               \
   }                                                                           \
   extern "C" __attribute__ ((export_name ("Alloc")))                          \
   int32_t Sneeze_Export_Alloc (int32_t nSize)                                 \
   {                                                                           \
      Sneeze_Instance_Register ();                                             \
      return SNEEZE::Alloc (nSize);                                            \
   }                                                                           \
   extern "C" __attribute__ ((export_name ("Free")))                           \
   void Sneeze_Export_Free (int32_t nOffset, int32_t nSize)                    \
   {                                                                           \
      Sneeze_Instance_Register ();                                             \
      SNEEZE::Free (nOffset, nSize);                                           \
   }                                                                           \
   extern "C" __attribute__ ((export_name ("Notify")))                         \
   int64_t Sneeze_Export_Notify (int32_t nOffset, int32_t nSize)               \
   {                                                                           \
      Sneeze_Instance_Register ();                                             \
      return SNEEZE::Notify (nOffset, nSize);                                  \
   }                                                                           \
   extern "C" __attribute__ ((export_name ("Init"), noinline))                 \
   void Sneeze_Export_Init (void)                                              \
   {                                                                           \
      Sneeze_Instance_Register ();                                             \
      SNEEZE::Instance_Get ()->Init ();                                        \
   }                                                                           \
   extern "C" __attribute__ ((export_name ("Open")))                           \
   void Sneeze_Export_Open (uint64_t twFabricIx, int32_t nOffset, int32_t nSize)\
   {                                                                           \
      Sneeze_Instance_Register ();                                             \
      SNEEZE::Snapshot_Load (nOffset, nSize);                                  \
      SNEEZE::Instance_Get ()->Open (SNEEZE::FABRIC (twFabricIx));             \
   }                                                                           \
   extern "C" __attribute__ ((export_name ("Close")))                          \
   void Sneeze_Export_Close (uint64_t twFabricIx)                              \
   {                                                                           \
      Sneeze_Instance_Register ();                                             \
      SNEEZE::Instance_Get ()->Close (SNEEZE::FABRIC (twFabricIx));            \
   }                                                                           \
   extern "C" __attribute__ ((export_name ("Shutdown"), noinline))             \
   void Sneeze_Export_Shutdown (void)                                          \
   {                                                                           \
      Sneeze_Instance_Register ();                                             \
      SNEEZE::Instance_Get ()->Shutdown ();                                    \
   }

#endif // SNEEZE_H
