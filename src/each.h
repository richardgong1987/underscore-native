#pragma once

#include <napi.h>

// Adds `each` and its alias `forEach` to `methods`.
void registerEach(Napi::Object methods);
