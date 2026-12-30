#include <napi.h>

#include "collections.h"

namespace {

Napi::Object Init(Napi::Env /*env*/, Napi::Object exports) {
  registerCollectionMethods(exports);
  return exports;
}

}  // namespace

NODE_API_MODULE(addon, Init)
