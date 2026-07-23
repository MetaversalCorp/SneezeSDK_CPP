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

// A tiny, dependency-free JSON reader used to parse the Open snapshot. The Rust
// SDK uses nanoserde for this; C++ has no standard JSON facility the SDK can
// depend on without coupling guests, so the SDK carries its own minimal parser
// (the backend is a private detail, not part of the ABI). It builds an owned
// value tree copied out of the source text, so the tree outlives the transient
// snapshot blob.

#ifndef SNEEZE_JSON_H
#define SNEEZE_JSON_H

#include <cstdint>

namespace SNEEZE
{
   enum eJSON_TYPE
   {
      kJSON_TYPE_NULL                                    =  0,
      kJSON_TYPE_BOOL                                    =  1,
      kJSON_TYPE_NUMBER                                  =  2,
      kJSON_TYPE_STRING                                  =  3,
      kJSON_TYPE_ARRAY                                   =  4,
      kJSON_TYPE_OBJECT                                  =  5,
   };

   struct JSON
   {
      int                                                   eType;
      bool                                                  bValue;     // BOOL
      double                                                dValue;     // NUMBER
      char*                                                 sValue;     // STRING (owned)
      char*                                                 sKey;       // member key inside an OBJECT (owned)
      JSON*                                                 pChild;     // first ARRAY element / OBJECT member
      JSON*                                                 pNext;      // next sibling
   };

   // Parse whole text into a value tree (nullptr on malformed input). Free with
   // Json_Free. Parsing is tolerant of trailing content after the root value.
   JSON*      Json_Parse (const char* sText);
   void       Json_Free  (JSON* pJson);

   // Navigation. Missing lookups return nullptr / empty; never crash on a null node.
   const JSON* Json_Member (const JSON* pJson, const char* sKey);
   const JSON* Json_Index  (const JSON* pJson, int32_t nIz);
   int32_t     Json_Length (const JSON* pJson);

   const char* Json_As_String (const JSON* pJson);      // "" when absent / not a string
   bool        Json_As_Bool   (const JSON* pJson);      // false when absent / not a bool
   double      Json_As_Number (const JSON* pJson);      // 0 when absent / not a number
}

#endif // SNEEZE_JSON_H
