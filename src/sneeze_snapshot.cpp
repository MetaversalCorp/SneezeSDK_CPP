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

// The typed snapshot views. Snapshot_Load parses the Open JSON once into the
// single owned SNAPSHOT_DATA store; FABRIC getters read its sections. Every
// field is defaulted, so a missing, partial, or rearranged blob yields empty
// values rather than a failure. Mirrors SneezeSDK/Rust/src/snapshot.rs.

#include "sneeze_snapshot.h"
#include "sneeze_json.h"

#include <cstdlib>
#include <cstring>
#include <string>

namespace SNEEZE
{
   static SNAPSHOT_DATA g_Snapshot;

   const SNAPSHOT_DATA& Snapshot ()
   {
      return g_Snapshot;
   }

   static const char* Safe (const char* sText)
   {
      return (sText != nullptr) ? sText : "";
   }

   static std::string Member_String (const JSON* pObject, const char* sKey)
   {
      return std::string (Json_As_String (Json_Member (pObject, sKey)));
   }

   static size_t Linear_Memory_Size ()
   {
      return ((size_t) __builtin_wasm_memory_size (0)) * 65536u;
   }

   // Copy the Open snapshot out of guest linear memory. Returns false if the
   // range is invalid (would trap on memcpy).
   static bool Snapshot_Copy (int32_t nOffset, int32_t nSize, std::string* psText)
   {
      bool bResult = false;

      if (psText != nullptr)
      {
         if (nSize > 0)
         {
            if ((nOffset >= 0)  &&  ((size_t) nOffset + (size_t) nSize <= Linear_Memory_Size ()))
            {
               psText->assign (reinterpret_cast<const char*> ((uintptr_t) (uint32_t) nOffset), (size_t) nSize);
               bResult = true;
            }
         }
         else
         {
            psText->clear ();
            bResult = true;
         }
      }

      return bResult;
   }

   // ---------------------------------------------------------------------------
   // Default constructors / getters for the public view classes.
   // ---------------------------------------------------------------------------

   RESOURCE::RESOURCE ()
   {
   }

   uint64_t RESOURCE::Id () const
   {
      return std::strtoull (m_sId.c_str (), nullptr, 10);
   }

   const char* RESOURCE::Name () const
   {
      return m_sName.c_str ();
   }

   const char* RESOURCE::Reference () const
   {
      return m_sReference.c_str ();
   }

   CONTAINER::CONTAINER () :
      m_nTrust (0)
   {
   }

   const char* CONTAINER::Name             () const { return m_sContainer.c_str (); }
   const char* CONTAINER::Organization     () const { return m_sOrganization.c_str (); }
   const char* CONTAINER::OrganizationHash () const { return m_sOrganizationHash.c_str (); }
   const char* CONTAINER::Persona          () const { return m_sPersona.c_str (); }
   const char* CONTAINER::PersonaHash      () const { return m_sPersonaHash.c_str (); }
   const char* CONTAINER::Fingerprint      () const { return m_sFingerprint.c_str (); }
   int32_t     CONTAINER::Trust            () const { return m_nTrust; }

   std::string CONTAINER::DisplayName () const
   {
      const char* sOrg = (m_nTrust >= kSNEEZE_ABI_TRUST_EXPIRED) ? m_sOrganization.c_str () : m_sOrganizationHash.c_str ();

      return std::string (sOrg) + "/" + m_sContainer;
   }

   std::string CONTAINER::DisplayOrganization () const
   {
      std::string sResult;

      if (m_nTrust >= kSNEEZE_ABI_TRUST_EXPIRED)
      {
         sResult = m_sOrganization;
      }
      else
      {
         sResult = m_sOrganizationHash;
      }

      return sResult;
   }

   SIGNATURE::SIGNATURE () :
      m_bSignatureValid (false),
      m_bChainTrusted   (false),
      m_bChainExpired   (false)
   {
   }

   const char* SIGNATURE::Algorithm      () const { return m_sAlgorithm.c_str (); }
   bool        SIGNATURE::IsValid        () const { return m_bSignatureValid; }
   bool        SIGNATURE::IsChainTrusted () const { return m_bChainTrusted; }
   bool        SIGNATURE::IsChainExpired () const { return m_bChainExpired; }

   AGENT::AGENT ()
   {
   }

   const char* AGENT::Browser_Name    () const { return m_sBrowser_Name.c_str (); }
   const char* AGENT::Browser_Version () const { return m_sBrowser_Version.c_str (); }
   const char* AGENT::Engine_Name     () const { return m_sEngine_Name.c_str (); }
   const char* AGENT::Engine_Version  () const { return m_sEngine_Version.c_str (); }
   const char* AGENT::Platform        () const { return m_sPlatform.c_str (); }
   const char* AGENT::Language        () const { return m_sLanguage.c_str (); }

   SERVICE::SERVICE ()
   {
   }

   const char* SERVICE::Name     () const { return m_sName.c_str (); }
   const char* SERVICE::Type     () const { return m_sType.c_str (); }
   const char* SERVICE::Endpoint () const { return m_sEndpoint.c_str (); }

   const std::vector<std::string>& SERVICE::Modules () const
   {
      return m_aModule;
   }

   MODULE::MODULE ()
   {
   }

   const char* MODULE::Url  () const { return m_sUrl.c_str (); }
   const char* MODULE::Hash () const { return m_sHash.c_str (); }

   LOCATION::LOCATION ()
   {
   }

   LOCATION LOCATION::New (const char* sUrl)
   {
      LOCATION    pLocation;
      const char* sSafe   = Safe (sUrl);
      const char* pScheme = std::strstr (sSafe, "://");

      pLocation.m_sHref     = sSafe;
      pLocation.m_sProtocol = "";
      pLocation.m_sHost     = "";
      pLocation.m_sPathname = "/";

      if (pScheme != nullptr)
      {
         size_t      nScheme = (size_t) (pScheme - sSafe);
         const char* sRest   = pScheme + 3;
         const char* pSlash  = std::strchr (sRest, '/');

         pLocation.m_sProtocol = std::string (sSafe, nScheme) + ":";

         if (pSlash != nullptr)
         {
            pLocation.m_sHost     = std::string (sRest, (size_t) (pSlash - sRest));
            pLocation.m_sPathname = pSlash;
         }
         else
         {
            pLocation.m_sHost = sRest;
         }
      }
      else
      {
         pLocation.m_sPathname = sSafe;
      }

      return pLocation;
   }

   const char* LOCATION::Href     () const { return m_sHref.c_str (); }
   const char* LOCATION::Protocol () const { return m_sProtocol.c_str (); }
   const char* LOCATION::Host     () const { return m_sHost.c_str (); }
   const char* LOCATION::Pathname () const { return m_sPathname.c_str (); }

   std::string LOCATION::Origin () const
   {
      std::string sResult;

      if (!m_sProtocol.empty ())
      {
         sResult = m_sProtocol + "//" + m_sHost;
      }

      return sResult;
   }

   // ---------------------------------------------------------------------------
   // Parse the store. SNAPSHOT_PARSER is a friend of every view class so it can
   // fill private fields (the C++ twin of Rust's crate-private DeJson fields).
   // ---------------------------------------------------------------------------

   struct SNAPSHOT_PARSER
   {
      static void Services_Parse (SNAPSHOT_DATA* pStore, const JSON* pRoot)
      {
         const JSON* pServices = Json_Member (pRoot, "Services");
         int32_t     nService  = Json_Length (pServices);
         int32_t     nIz       = 0;

         while (nIz < nService)
         {
            const JSON* pService  = Json_Index (pServices, nIz);
            const JSON* pModules  = Json_Member (pService, "aModules");
            int32_t     nModule   = Json_Length (pModules);
            SERVICE     pEntry;
            int32_t     nIzModule = 0;

            pEntry.m_sName     = Member_String (pService, "sName");
            pEntry.m_sType     = Member_String (pService, "sType");
            pEntry.m_sEndpoint = Member_String (pService, "sEndpoint");

            while (nIzModule < nModule)
            {
               pEntry.m_aModule.push_back (Json_As_String (Json_Index (pModules, nIzModule)));
               nIzModule++;
            }

            pStore->Services.push_back (pEntry);
            nIz++;
         }
      }

      static void Modules_Parse (SNAPSHOT_DATA* pStore, const JSON* pRoot)
      {
         const JSON* pModules = Json_Member (pRoot, "Modules");
         int32_t     nModule  = Json_Length (pModules);
         int32_t     nIz      = 0;

         while (nIz < nModule)
         {
            const JSON* pModule = Json_Index (pModules, nIz);
            MODULE      pEntry;

            pEntry.m_sUrl  = Member_String (pModule, "sUrl");
            pEntry.m_sHash = Member_String (pModule, "sHash");

            pStore->Modules.push_back (pEntry);
            nIz++;
         }
      }

      static SNAPSHOT_DATA Build (const JSON* pRoot)
      {
         SNAPSHOT_DATA pStore;
         const JSON*   pResource  = Json_Member (pRoot, "Resource");
         const JSON*   pContainer = Json_Member (pRoot, "Container");
         const JSON*   pSignature = Json_Member (pRoot, "Signature");
         const JSON*   pAgent     = Json_Member (pRoot, "Agent");

         pStore.Resource.m_sId        = Member_String (pResource, "qwResource");
         pStore.Resource.m_sName      = Member_String (pResource, "sName");
         pStore.Resource.m_sReference = Member_String (pResource, "sReference");

         pStore.Container.m_sContainer        = Member_String (pContainer, "sContainer");
         pStore.Container.m_sOrganization     = Member_String (pContainer, "sOrganization");
         pStore.Container.m_sOrganizationHash = Member_String (pContainer, "sOrganizationHash");
         pStore.Container.m_sPersona          = Member_String (pContainer, "sPersona");
         pStore.Container.m_sPersonaHash      = Member_String (pContainer, "sPersonaHash");
         pStore.Container.m_sFingerprint      = Member_String (pContainer, "sFingerprint");
         pStore.Container.m_nTrust            = (int32_t) Json_As_Number (Json_Member (pContainer, "eTrust"));

         pStore.Signature.m_sAlgorithm      = Member_String (pSignature, "sAlgorithm");
         pStore.Signature.m_bSignatureValid = Json_As_Bool (Json_Member (pSignature, "bSignatureValid"));
         pStore.Signature.m_bChainTrusted   = Json_As_Bool (Json_Member (pSignature, "bChainTrusted"));
         pStore.Signature.m_bChainExpired   = Json_As_Bool (Json_Member (pSignature, "bChainExpired"));

         pStore.Agent.m_sBrowser_Name    = Member_String (pAgent, "sBrowser_Name");
         pStore.Agent.m_sBrowser_Version = Member_String (pAgent, "sBrowser_Version");
         pStore.Agent.m_sEngine_Name     = Member_String (pAgent, "sEngine_Name");
         pStore.Agent.m_sEngine_Version  = Member_String (pAgent, "sEngine_Version");
         pStore.Agent.m_sPlatform        = Member_String (pAgent, "sPlatform");
         pStore.Agent.m_sLanguage        = Member_String (pAgent, "sLanguage");

         Services_Parse (&pStore, pRoot);
         Modules_Parse  (&pStore, pRoot);

         return pStore;
      }
   };

   void Snapshot_Load (int32_t nOffset, int32_t nSize)
   {
      std::string sText;
      bool        bCopied = Snapshot_Copy (nOffset, nSize, &sText);
      const char* sParse  = "{}";

      if (bCopied)
      {
         sParse = sText.c_str ();
      }

      {
         JSON*         pRoot  = Json_Parse (sParse);
         SNAPSHOT_DATA pStore = SNAPSHOT_PARSER::Build (pRoot);

         g_Snapshot = pStore;

         Json_Free (pRoot);
      }
   }
}
