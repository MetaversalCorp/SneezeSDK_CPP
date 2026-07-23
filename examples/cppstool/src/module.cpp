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

// A minimal guest module: subclass INSTANCE, override the hooks you need, and
// place SNEEZE_INSTANCE once. The twin of the Rust doc example in
// SneezeSDK/Rust/src/lib.rs and the C example in SneezeSDK_C/examples/cstool.

#include "sneeze.h"

class MY_MODULE : public SNEEZE::INSTANCE
{
public:
   void Open (SNEEZE::FABRIC pFabric) override
   {
      SNEEZE::SNEEZE_ABI_MAPOBJECT pRoot = SNEEZE::SNEEZE_ABI_MAPOBJECT::Physical ();
      SNEEZE::NODE                pNode;

      pFabric.Console ().Log ("hello from wasm");

      pRoot.Name ("Stool").Reference ("assets/Stool.glb");

      pNode = pFabric.Scene ().Node_Root (pRoot);

      if (pNode.IsValid ())
      {
         pNode.Scale (2.0);
      }
   }
};

SNEEZE_INSTANCE (MY_MODULE);
