#pragma once

#include <napi.h>

// State of one loaded copy of the addon. Node loads one copy per thread, so this must not be static.
struct AddonData {
  Napi::FunctionReference wrapper;  // the `_` function
};
