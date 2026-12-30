#pragma once

#include <napi.h>

// Adds the collection methods (`each`, ...) and their aliases to `methods`.
void registerCollectionMethods(Napi::Object methods);
