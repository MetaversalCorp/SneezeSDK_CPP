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
// The object model is rooted at a HOST. The engine hands your INSTANCE::Open a
// HOST* (persistent for that fabric's lifetime); from it you reach CONSOLE,
// STORAGE, DATA, SERVICES, NETWORK, FABRIC (the node-tree API), and the
// immutable Open snapshot views. Nodes are mutated through NODE. Builders are
// SNEEZE_ABI_MAPOBJECT values filled then handed to FABRIC.
//
// You implement the lifecycle by subclassing INSTANCE and placing
// SNEEZE_INSTANCE (YOUR_TYPE) once. Example:
//
//       #include "sneeze.h"
//
//       class MY_MODULE : public SNEEZE::INSTANCE
//       {
//       public:
//          void Open (SNEEZE::HOST* pHost) override
//          {
//             pHost->Console ().Log ("hello from wasm");
//
//             SNEEZE::SNEEZE_ABI_MAPOBJECT pRoot = SNEEZE::SNEEZE_ABI_MAPOBJECT::Physical ();
//             pRoot.Name ("Stool").Reference ("assets/Stool.glb");
//             pHost->Fabric ().Node_Root (pRoot);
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
#include "sneeze_version.h"

namespace SNEEZE
{
   class HOST;
   class FABRIC;
   class CONSOLE;
   class STORAGE;
   class DATA;
   class SERVICES;
   class SCENE;
   class NODE;
   class CHRONO;
   class PERFORMANCE;
   class TIMER;
   class NETWORK;
   class REQUEST;
   class SOCKET;
   class IO;
   class MOMENT;
   class LOCATION;
   class RESOURCE;
   class CONTAINER;
   class SIGNATURE;
   class AGENT;
   class MODULE;
   class SNEEZE_ABI_MAPOBJECT;

   // The map-service connection wire struct (sneeze_abi.h), used by FABRIC's
   // Node_Map_Service. A plain value the caller fills; there is no builder (unlike
   // MAPOBJECT), so the raw ABI struct is aliased here for an ergonomic name.
   typedef SNEEZE_ABI_MAP_SERVICE MAP_SERVICE;

   // ---------------------------------------------------------------------------
   // VERSION - this SDK's own release version, from sneeze_version.h. Distinct
   // from SNEEZE_ABI_VERSION (sneeze_abi.h), which versions the wire framing and
   // moves only on a breaking packet-format change. Use the macros to compile
   // against a minimum, and getSDKVersion for a printable string:
   //
   //    #if SNEEZE_SDK_VERSION_MAJOR >= 1
   //    pHost->Console ().Log (SNEEZE::getSDKVersion ());
   //
   // The returned pointer is a string literal with static storage - never free
   // it. A build may override the version; see sneeze_version.h.
   // ---------------------------------------------------------------------------

   const char* getSDKVersion ();

   // ---------------------------------------------------------------------------
   // INSTANCE - the lifecycle a guest module implements. Subclass and override
   // only what you use; defaults are no-ops. Wire it up with SNEEZE_INSTANCE.
   // Because one WASM instance can serve several fabrics at once, each fabric
   // gets its own persistent HOST* (allocated at Open, freed after Close, stable
   // across every callback in between); key any per-fabric state you retain by
   // the HOST* itself (or HOST::Index ()).
   // ---------------------------------------------------------------------------

   class INSTANCE
   {
   public:
      virtual ~INSTANCE ();

      virtual void Init ();
      virtual void Open (HOST* pHost);
      virtual void Close (HOST* pHost);
      virtual void Shutdown ();

      // A timer armed via HOST::Timer fired. twTimerIx is the id Set/Interval
      // returned; qwParam is the cookie passed when arming. Default: ignore.
      virtual void Timer (HOST* pHost, uint64_t twTimerIx, uint64_t qwParam);

      // A request sent via REQUEST::Send finished. bSuccess distinguishes a
      // completed exchange from a transport failure - it is NOT the HTTP status,
      // so a 404 arrives with bSuccess true and Status () == 404. Read the
      // response through pRequest, then Close it (the guest owns the handle).
      // Default: ignore, which leaks the handle, so override it if you send.
      virtual void Request (HOST* pHost, REQUEST pRequest, bool bSuccess);

      // The four socket events, mirroring the browser's onopen / onmessage /
      // onerror / onclose. Socket_Received says a message is waiting and how big
      // it is; take it with SOCKET::Recv. Socket_Failed is always followed by
      // Socket_Closed with wCode 1006, because a failure means no closing
      // handshake happened. Defaults: ignore.
      virtual void Socket_Opened   (HOST* pHost, SOCKET pSocket);
      virtual void Socket_Received (HOST* pHost, SOCKET pSocket, bool bBinary, int64_t nSize);
      virtual void Socket_Failed   (HOST* pHost, SOCKET pSocket);
      virtual void Socket_Closed   (HOST* pHost, SOCKET pSocket, int32_t wCode, bool bClean);

      virtual void Io_Opened   (HOST* pHost, IO pIo);
      virtual void Io_Received (HOST* pHost, IO pIo, bool bBinary, int64_t nSize);
      virtual void Io_Failed   (HOST* pHost, IO pIo);
      virtual void Io_Closed   (HOST* pHost, IO pIo, int32_t wCode, bool bClean);
      virtual void Io_Acked    (HOST* pHost, IO pIo, uint64_t qwParam, int64_t nSize);

#ifdef TEMPORARY_DIGIT_KEYS
      // TEMPORARY: digit key 0..9 pressed in the host viewport. Default: ignore.
      virtual void Key (HOST* pHost, int nDigit);
#endif
   };

   // ---------------------------------------------------------------------------
   // SNEEZE_ABI_MAPOBJECT - the 528-byte map-object wire struct and its fluent
   // builder. Fill one in guest memory, then hand it to FABRIC::Node_Root /
   // FABRIC::Node_Open. Layout mirrors sneeze_abi.h field for field.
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

      void Position_Set   (double dX, double dY, double dZ) const;
      void Rotation_Set   (double dX, double dY, double dZ, double dW) const;
      void Scale_Set      (double dScale) const;
      void Scale_Axes_Set (double dX, double dY, double dZ) const;
      void Bound_Set      (double dX, double dY, double dZ) const;
      void Name_Set       (const char* sName) const;
      void Resource_Set   (const char* sUrl) const;
      void Panel_Set      (const char* sRml) const;

      // Original setter names. Same ABI method numbers as the _Set forms, so a
      // module already built against them keeps working. Scheduled for removal.
      [[deprecated ("scheduled for removal; use Position_Set")]]
      void Position   (double dX, double dY, double dZ) const;
      [[deprecated ("scheduled for removal; use Rotation_Set")]]
      void Rotation   (double dX, double dY, double dZ, double dW) const;
      [[deprecated ("scheduled for removal; use Scale_Set")]]
      void Scale      (double dScale) const;
      [[deprecated ("scheduled for removal; use Scale_Axes_Set")]]
      void Scale_Axes (double dX, double dY, double dZ) const;
      [[deprecated ("scheduled for removal; use Bound_Set")]]
      void Bound      (double dX, double dY, double dZ) const;
      [[deprecated ("scheduled for removal; use Name_Set")]]
      void Name       (const char* sName) const;
      [[deprecated ("scheduled for removal; use Resource_Set")]]
      void Resource   (const char* sUrl) const;
      [[deprecated ("scheduled for removal; use Panel_Set")]]
      void Panel      (const char* sRml) const;

      // Reads of the stored values. The bare names are setters only.
      // Numeric reads return false when the node is gone. Scale_Get is
      // d3Scale[0], the factor Scale_Set (dScale) writes on every axis.
      // String reads are empty when unset or the node is gone.
      bool        Position_Get   (double* pX, double* pY, double* pZ) const;
      bool        Rotation_Get   (double* pX, double* pY, double* pZ, double* pW) const;
      bool        Scale_Get      (double* pScale) const;
      bool        Scale_Axes_Get (double* pX, double* pY, double* pZ) const;
      bool        Bound_Get      (double* pX, double* pY, double* pZ) const;
      std::string Name_Get       () const;
      std::string Resource_Get   () const;
      std::string Panel_Get      () const;

   private:
      friend class FABRIC;

      uint64_t m_qwComposed;
   };

   // ---------------------------------------------------------------------------
   // MOMENT - the 44-byte guest-resident wall-clock value produced by CHRONO.
   // Held by value and read locally: a constructor fills both scalar forms (tm,
   // dt) plus the full UTC and local calendar breakdowns in one host call, so
   // every getter reads a cached field with no crossing. Setters re-cross (the
   // host owns all civil normalization) and rewrite the struct in place, matching
   // JavaScript Date's mutable semantics. A default MOMENT (IsValid () == false)
   // is the zeroed invalid sentinel. Sub-second is stored once as dwFraction in
   // 100 ns units; Tick (1/64 s) and Milli (ms) are derived views.
   // ---------------------------------------------------------------------------

   class MOMENT
   {
   public:
      static constexpr size_t SIZE = SNEEZE_ABI_MOMENT_SIZE;

      MOMENT ();                                             // zeroed invalid sentinel

      static MOMENT From_Time  (int64_t tm);                 // tm: 1/64 s since 1601, UTC
      static MOMENT From_Date  (int64_t dt);                 // dt: Unix ms, UTC
      static MOMENT From_Parts (int32_t nYear, int32_t nMonth, int32_t nDay, int32_t nHour, int32_t nMinute, int32_t nSecond, eSNEEZE_ABI_CHRONO_ZONE eZone);
      static MOMENT Parse      (const char* sText, eSNEEZE_ABI_CHRONO_ZONE eZone);

      bool    IsValid     () const;                          // false for the zeroed sentinel
      int64_t Time        () const;                          // tm scalar (1/64 s since 1601)
      int64_t Date        () const;                          // dt scalar (Unix ms)
      int32_t Zone_Offset () const;                          // local offset from UTC, minutes

      // Local calendar accessors (JS Date getFullYear/getMonth/... family).
      int32_t Year    () const;
      int32_t Month   () const;                              // 1-12
      int32_t Day     () const;
      int32_t Weekday () const;                              // 0-6 (0 = Sunday)
      int32_t Hour    () const;
      int32_t Minute  () const;
      int32_t Second  () const;
      int32_t Milli   () const;                              // sub-second, ms
      int32_t Tick    () const;                              // sub-second, 1/64 s

      // UTC calendar accessors (JS Date getUTCFullYear/... family).
      int32_t Year_Utc    () const;
      int32_t Month_Utc   () const;
      int32_t Day_Utc     () const;
      int32_t Weekday_Utc () const;
      int32_t Hour_Utc    () const;
      int32_t Minute_Utc  () const;
      int32_t Second_Utc  () const;
      int32_t Milli_Utc   () const;
      int32_t Tick_Utc    () const;

      // Local mutators (JS Date set* family). Each substitutes one component into
      // the cached local breakdown and re-sends the whole set; the host
      // renormalizes and rewrites both breakdowns + scalars in place.
      void Year_Set   (int32_t nYear);
      void Month_Set  (int32_t nMonth);
      void Day_Set    (int32_t nDay);
      void Hour_Set   (int32_t nHour);
      void Minute_Set (int32_t nMinute);
      void Second_Set (int32_t nSecond);
      void Milli_Set  (int32_t nMilli);
      void Tick_Set   (int32_t nTick);

      // UTC mutators (JS Date setUTC* family).
      void Year_Utc_Set   (int32_t nYear);
      void Month_Utc_Set  (int32_t nMonth);
      void Day_Utc_Set    (int32_t nDay);
      void Hour_Utc_Set   (int32_t nHour);
      void Minute_Utc_Set (int32_t nMinute);
      void Second_Utc_Set (int32_t nSecond);
      void Milli_Utc_Set  (int32_t nMilli);
      void Tick_Utc_Set   (int32_t nTick);

      void Date_Set (int64_t dt);                            // whole instant from dt (JS setTime)

      // Formatters. String_Iso / Json render guest-side from the cached UTC
      // breakdown (no host crossing); Format / String / String_Utc cross to the
      // host formatter.
      std::string String_Iso () const;                      // YYYY-MM-DDTHH:MM:SS.mmmZ (JS toISOString)
      std::string Json       () const;                      // same as String_Iso (JS toJSON)
      std::string Format     (eSNEEZE_ABI_CHRONO_ZONE eZone, const char* sSpec) const;
      std::string String     () const;                      // local default (JS toString)
      std::string String_Utc () const;                      // UTC default (JS toUTCString)

      const uint8_t* Pointer () const;

   private:
      friend class CHRONO;
      friend class PERFORMANCE;

      static MOMENT From_Now    (uint64_t twFabricIx);
      static MOMENT From_Origin (uint64_t twFabricIx);

      void    Scalar      (int32_t eSource, int64_t qwValue);
      void    Set_Civil   (int32_t eZone, int32_t nYear, int32_t nMonth, int32_t nDay, int32_t nHour, int32_t nMinute, int32_t nSecond, int32_t nFraction);
      int64_t Format_Into (eSNEEZE_ABI_CHRONO_ZONE eZone, const char* sSpec, uint8_t* aByte, int32_t nSize) const;

      // Wire layout from sneeze_abi.h (struct tag, not this C++ MOMENT class).
      tagSNEEZE_ABI_MOMENT m_Moment;
   };

   // ---------------------------------------------------------------------------
   // CONSOLE / STORAGE / DATA / SERVICES / FABRIC - subsystem views off
   // a HOST. Each is a thin handle carrying the fabric index.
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
      friend class HOST;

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
      friend class HOST;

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
      friend class HOST;

      explicit DATA (uint64_t twFabricIx);

      int64_t Get_Into (const char* sPath, uint8_t* aByte, int32_t nSize) const;

      uint64_t m_twFabricIx;
   };

   // SERVICES - the fabric's declared services, read-only and on-demand, keyed
   // by service name (the DATA model, one level by name rather than a dotted
   // path). A service object may carry any fields the fabric author chose, so
   // Get returns the named service's whole JSON object as text for the module to
   // parse itself (std::nullopt for an absent service).
   class SERVICES
   {
   public:
      bool                       Has (const char* sName) const;
      std::optional<std::string> Get (const char* sName) const;

   private:
      friend class HOST;

      explicit SERVICES (uint64_t twFabricIx);

      int64_t Get_Into (const char* sName, uint8_t* aByte, int32_t nSize) const;

      uint64_t m_twFabricIx;
   };

   // ---------------------------------------------------------------------------
   // SCENE - scene-global state: ambient light, directional light, and
   // background. Its methods (the Ambient/Directional/Background get/set pairs)
   // are not implemented yet; this view exists so HOST::Scene () is ready for
   // them. Reached through HOST::Scene ().
   // ---------------------------------------------------------------------------

   class SCENE
   {
   private:
      friend class HOST;

      explicit SCENE (uint64_t twFabricIx);

      [[maybe_unused]] uint64_t m_twFabricIx;
   };

   // ---------------------------------------------------------------------------
   // FABRIC - the node-tree API. Build and manage the fabric's nodes on its
   // container, or hand the fabric to a browser-assigned map service. Reached
   // through HOST::Fabric ().
   // ---------------------------------------------------------------------------

   class FABRIC
   {
   public:
      // Connect a map service. Node_Map_Service takes a caller-filled MAP_SERVICE
      // (from the module's own knowledge, or from HOST::Services ().Get (name),
      // which it parses); Node_Map_Service_Ex names a service the host reads from
      // the fabric's Services[name] and fills the struct itself. Both return true
      // if the host accepted the connection. After either, the module no longer
      // mutates this fabric's nodes directly.
      bool Node_Map_Service    (const MAP_SERVICE& service) const;
      bool Node_Map_Service_Ex (const char* sName) const;

      NODE Node_Map_Data (const char* sPath) const;
      NODE Node_Root     (const SNEEZE_ABI_MAPOBJECT& pObject) const;
      NODE Node_Open     (const SNEEZE_ABI_MAPOBJECT& pObject) const;
      bool Node_Close    (NODE pNode) const;

   private:
      friend class HOST;

      explicit FABRIC (uint64_t twFabricIx);

      uint64_t m_twFabricIx;
   };

   // ---------------------------------------------------------------------------
   // CHRONO - the wall clock and the calendar (civil) logic behind a MOMENT.
   // Bare scalars (Time/Date) skip the struct; Now fills a fresh MOMENT.
   // ---------------------------------------------------------------------------

   class CHRONO
   {
   public:
      int64_t Time () const;                                 // tm scalar (1/64 s since 1601, UTC)
      int64_t Date () const;                                 // dt scalar (Unix ms, UTC)
      MOMENT  Now  () const;                                 // "now" as a filled MOMENT

   private:
      friend class HOST;

      explicit CHRONO (uint64_t twFabricIx);

      uint64_t m_twFabricIx;
   };

   // ---------------------------------------------------------------------------
   // PERFORMANCE - the monotonic high-resolution clock (JS performance). Now is
   // a 100 ns count since a per-fabric origin; Origin is the wall MOMENT at t0.
   // ---------------------------------------------------------------------------

   class PERFORMANCE
   {
   public:
      int64_t Now    () const;                               // 100 ns since origin, monotonic
      MOMENT  Origin () const;                               // wall MOMENT at t0 (JS timeOrigin)

   private:
      friend class HOST;

      explicit PERFORMANCE (uint64_t twFabricIx);

      uint64_t m_twFabricIx;
   };

   // ---------------------------------------------------------------------------
   // TIMER - one-shot (Set) and repeating (Interval) callbacks. Both return a
   // twTimerIx (0 = failure) and echo qwParam on the fire delivered to
   // INSTANCE::Timer. nValue is interpreted per eUnit (ticks 1/64 s, ms, Hertz).
   // ---------------------------------------------------------------------------

   class TIMER
   {
   public:
      uint64_t Set      (int32_t nValue, eSNEEZE_ABI_TIMER_UNIT eUnit, uint64_t qwParam) const;
      uint64_t Interval (int32_t nValue, eSNEEZE_ABI_TIMER_UNIT eUnit, uint64_t qwParam) const;
      bool     Clear    (uint64_t twTimerIx) const;

   private:
      friend class HOST;

      explicit TIMER (uint64_t twFabricIx);

      uint64_t Arm (int32_t nValue, eSNEEZE_ABI_TIMER_UNIT eUnit, uint64_t qwParam, bool bRepeat) const;

      uint64_t m_twFabricIx;
   };

   // ---------------------------------------------------------------------------
   // REQUEST - one HTTP exchange, shaped like the browser's XMLHttpRequest. Open
   // one from HOST::Network (), configure it, Send it, and read the answer when
   // INSTANCE::Request fires. A REQUEST is a thin copyable handle, so passing it
   // around costs nothing and every copy names the same exchange.
   //
   //    SNEEZE::REQUEST pRequest = pHost->Network ().Request_Open (SNEEZE::kSNEEZE_ABI_REQUEST_VERB_GET, "api/state");
   //    pRequest.Send ();
   //    ...
   //    void Request (SNEEZE::HOST* pHost, SNEEZE::REQUEST pRequest, bool bSuccess) override
   //    {
   //       if (bSuccess  &&  pRequest.Status () == 200) pHost->Console ().Log (pRequest.Text ().c_str ());
   //       pRequest.Close ();
   //    }
   //
   // Lifetime is the guest's: Close is the mirror of Request_Open and must be
   // called, or the host keeps the response buffered for the fabric's life. A GET
   // is cached like any other engine fetch; every other verb bypasses the cache.
   // ---------------------------------------------------------------------------

   class REQUEST
   {
   public:
      REQUEST ();
      explicit REQUEST (uint64_t twRequestIx);

      uint64_t Index   () const;
      bool     IsValid () const;

      // Configuration, all of it before Send.
      bool Header_Set  (const char* sName, const char* sValue) const;
      bool Timeout_Set (int32_t nMilli) const;

      // Issue it - once per REQUEST. A body is meaningless on a GET or HEAD.
      bool Send       () const;
      bool Send_Text  (const char* sText) const;
      bool Send_Bytes (const uint8_t* aByte, int32_t nSize) const;

      // Abort stops delivery to this module but leaves the handle alive to be
      // read and Closed; Close releases it and discards the response.
      bool Abort () const;
      bool Close () const;

      // The answer. Meaningful once INSTANCE::Request has fired; before that
      // State () reports IDLE or SENDING and the rest read empty or zero.
      eSNEEZE_ABI_REQUEST_STATE State        () const;
      int32_t                   Status       () const;   // HTTP status, 0 if it never answered
      std::string               Status_Text  () const;   // reason phrase for Status ()
      std::string               Url          () const;   // final URL, after redirects
      std::string               Header       (const char* sName) const;   // "" if absent
      std::string               Header_All   () const;   // CRLF-separated "Name: value" lines
      std::vector<uint8_t>      Body         () const;
      std::string               Text         () const;   // Body as text (XHR responseText)
      int64_t                   Size         () const;
      std::string               Content_Type () const;
      std::string               Error        () const;   // transport error, "" on success
      bool                      IsCached     () const;

   private:
      int64_t     Scalar    (uint16_t wMethod) const;
      int64_t     Text_Into (uint16_t wMethod, uint8_t* aByte, int32_t nSize) const;
      std::string Text_Get  (uint16_t wMethod) const;
      bool        Issue     (const uint8_t* aByte, int32_t nSize) const;

      uint64_t m_twRequestIx;
   };

   // ---------------------------------------------------------------------------
   // SOCKET - one WebSocket connection, shaped like the browser's. Open one from
   // HOST::Network (), then let the four INSTANCE hooks drive it: Socket_Opened,
   // Socket_Received, Socket_Failed, Socket_Closed. Like REQUEST it is a thin
   // copyable handle, so every copy names the same connection.
   //
   //    SNEEZE::SOCKET pSocket = pHost->Network ().Socket_Open ("wss://example.com/chat");
   //    ...
   //    void Socket_Opened (SNEEZE::HOST* pHost, SNEEZE::SOCKET pSocket) override
   //    {
   //       pSocket.Send_Text ("hello");
   //    }
   //
   //    void Socket_Received (SNEEZE::HOST* pHost, SNEEZE::SOCKET pSocket, bool bBinary, int64_t nSize) override
   //    {
   //       pHost->Console ().Log (pSocket.Recv_Text ().c_str ());
   //    }
   //
   // Two calls end a socket, and they are not the same one. Close runs the
   // closing handshake and leaves the handle readable, so a guest can still ask
   // what the close code was. Free is the mirror of Socket_Open and must be
   // called, or the host holds the connection for the fabric's life.
   //
   // Every Socket_Received must be followed by a Recv: a message stays queued
   // until it is taken, and a guest that stops taking them eventually overflows
   // the queue, after which messages are dropped and Error () says so.
   // ---------------------------------------------------------------------------

   class SOCKET
   {
   public:
      SOCKET ();
      explicit SOCKET (uint64_t twSocketIx);

      uint64_t Index   () const;
      bool     IsValid () const;

      // Sending. Both refuse anything but an OPEN socket.
      bool Send_Text  (const char* sText) const;
      bool Send_Bytes (const uint8_t* aByte, int32_t nSize) const;

      // Taking the head of the receive queue, as text or as bytes. Empty when
      // nothing is waiting.
      std::vector<uint8_t> Recv      () const;
      std::string          Recv_Text () const;

      // Ending it. Close is the handshake (1000 is a normal closure, and the
      // protocol caps the reason at 123 bytes); Free retires the handle.
      bool Close () const;
      bool Close (int32_t wCode, const char* sReason) const;
      bool Free  () const;

      // State. Url is known immediately; Protocol is empty until the socket
      // opens, and stays empty if no subprotocol was negotiated.
      eSNEEZE_ABI_SOCKET_STATE State    () const;
      int64_t                  Buffered () const;   // bytes queued but not yet sent
      std::string              Url      () const;
      std::string              Protocol () const;
      std::string              Error    () const;   // "" unless something failed

   private:
      int64_t     Scalar    (uint16_t wMethod) const;
      int64_t     Text_Into (uint16_t wMethod, uint8_t* aByte, int32_t nSize) const;
      std::string Text_Get  (uint16_t wMethod) const;
      bool        Issue     (uint16_t wMethod, const uint8_t* aByte, int32_t nSize) const;

      uint64_t m_twSocketIx;
   };

   // ---------------------------------------------------------------------------
   // IO - one Socket.IO connection. The host runs official socket.io-client.
   // Emit is fire-and-forget; Emit_Ex requests an ack and echoes qwParam on
   // Io_Acked. Recv_Event then Recv drain the event queue; Recv_Ack drains the
   // ack queue. Close disconnects; Free retires the handle.
   // ---------------------------------------------------------------------------

   class IO
   {
   public:
      IO ();
      explicit IO (uint64_t twIoIx);

      uint64_t Index   () const;
      bool     IsValid () const;

      bool Emit_Text     (const char* sEvent, const char* sText) const;
      bool Emit_Bytes    (const char* sEvent, const uint8_t* aByte, int32_t nSize) const;
      bool Emit_Text_Ex  (const char* sEvent, const char* sText, uint64_t qwParam) const;
      bool Emit_Bytes_Ex (const char* sEvent, const uint8_t* aByte, int32_t nSize, uint64_t qwParam) const;

      std::string          Recv_Event    () const;
      std::vector<uint8_t> Recv          () const;
      std::string          Recv_Text     () const;
      std::vector<uint8_t> Recv_Ack      () const;
      std::string          Recv_Ack_Text () const;

      bool Close () const;
      bool Free  () const;

      eSNEEZE_ABI_IO_STATE State    () const;
      int64_t              Buffered () const;
      std::string          Url      () const;
      std::string          Error    () const;

   private:
      int64_t     Scalar    (uint16_t wMethod) const;
      int64_t     Text_Into (uint16_t wMethod, uint8_t* aByte, int32_t nSize) const;
      std::string Text_Get  (uint16_t wMethod) const;
      bool        Issue     (uint16_t wMethod, const char* sEvent, const uint8_t* aByte, int32_t nSize, bool bAck, uint64_t qwParam) const;
      std::vector<uint8_t> Pop (uint16_t wMethod) const;

      uint64_t m_twIoIx;
   };

   // ---------------------------------------------------------------------------
   // NETWORK - the fabric's window onto the network: HTTP through REQUEST,
   // WebSockets through SOCKET, and Socket.IO through IO. Reached through
   // HOST::Network ().
   //
   // A request URL is resolved against the fabric's own URL, exactly like a
   // node's resource or a module reference, so "api/state" means the fabric's
   // folder and "/api/state" means the host root. Request_Open_Ex additionally
   // pins the response to a subresource-integrity hash ("sha256-<hex>"), which
   // fails the request if the bytes do not match.
   //
   // A socket URL is not resolved: it must be an absolute ws:// or wss:// URL,
   // the same rule the browser's WebSocket constructor applies. Socket_Open_Ex
   // offers subprotocols, comma-separated in order of preference.
   // ---------------------------------------------------------------------------

   class NETWORK
   {
   public:
      REQUEST Request_Open    (eSNEEZE_ABI_REQUEST_VERB eVerb, const char* sUrl) const;
      REQUEST Request_Open_Ex (eSNEEZE_ABI_REQUEST_VERB eVerb, const char* sUrl, const char* sIntegrity) const;

      SOCKET  Socket_Open     (const char* sUrl) const;
      SOCKET  Socket_Open_Ex  (const char* sUrl, const char* sProtocol) const;

      IO      Io_Open         (const char* sUrl) const;

   private:
      friend class HOST;

      explicit NETWORK (uint64_t twFabricIx);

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
      friend class HOST;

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
      friend class HOST;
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
   // HOST - the root handle: the browser host as the guest module sees it. The
   // engine allocates one per fabric at Open and hands your INSTANCE a HOST*
   // that stays valid until after Close. Every subsystem view is reached through
   // it. Scene node construction lives on the FABRIC view (Fabric ()).
   // ---------------------------------------------------------------------------

   class HOST
   {
   public:
      explicit HOST (uint64_t twFabricIx);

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

      LOCATION                 Location  () const;
      const RESOURCE&          Resource  () const;
      const SIGNATURE&         Signature () const;
      const AGENT&             Agent     () const;
      const CONTAINER&         Container () const;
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

   // Internal: the per-fabric HOST registry the SNEEZE_INSTANCE exports drive.
   // Host_Acquire creates (or returns) the fabric's HOST at Open; Host_Find
   // returns it during a callback; Host_Release destroys it after Close.
   HOST* Host_Acquire (uint64_t twFabricIx);
   HOST* Host_Find    (uint64_t twFabricIx);
   void  Host_Release (uint64_t twFabricIx);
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
      SNEEZE::Instance_Get ()->Open (SNEEZE::Host_Acquire (twFabricIx));       \
   }                                                                           \
   extern "C" __attribute__ ((export_name ("Close")))                          \
   void Sneeze_Export_Close (uint64_t twFabricIx)                              \
   {                                                                           \
      Sneeze_Instance_Register ();                                             \
      SNEEZE::Instance_Get ()->Close (SNEEZE::Host_Find (twFabricIx));         \
      SNEEZE::Host_Release (twFabricIx);                                       \
   }                                                                           \
   extern "C" __attribute__ ((export_name ("Shutdown"), noinline))             \
   void Sneeze_Export_Shutdown (void)                                          \
   {                                                                           \
      Sneeze_Instance_Register ();                                             \
      SNEEZE::Instance_Get ()->Shutdown ();                                    \
   }

#endif // SNEEZE_H
