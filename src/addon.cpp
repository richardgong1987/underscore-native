#include <napi.h>

#include "each.h"

namespace {

Napi::Object Init(Napi::Env /*env*/, Napi::Object exports) {
  registerEach(exports);
  return exports;
}

}  // namespace

NODE_API_MODULE(addon, Init)
