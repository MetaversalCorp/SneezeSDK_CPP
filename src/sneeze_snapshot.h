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

// Internal snapshot plumbing. The engine pushes one immutable JSON document at
// Open; Snapshot_Load parses it once (privately) into the module's single
// snapshot store, before user code runs. Modules never call this - they read
// the parsed sections through FABRIC's typed views. Mirrors the private
// SNAPSHOT_STORE in SneezeSDK/Rust/src/lib.rs and the typed views in
// SneezeSDK/Rust/src/snapshot.rs.

#ifndef SNEEZE_SNAPSHOT_H
#define SNEEZE_SNAPSHOT_H

#include "sneeze.h"

#include <vector>

namespace SNEEZE
{
   // The whole Open snapshot parsed into owned records. Crate-internal: FABRIC
   // hands out references into its sections; a module never sees this aggregate
   // or the raw JSON.
   struct SNAPSHOT_DATA
   {
      RESOURCE              Resource;
      CONTAINER             Container;
      SIGNATURE             Signature;
      AGENT                 Agent;
      std::vector<SERVICE>  Services;
      std::vector<MODULE>   Modules;
   };

   const SNAPSHOT_DATA& Snapshot ();
}

#endif // SNEEZE_SNAPSHOT_H
