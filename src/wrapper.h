#pragma once

#include <napi.h>

// Creates `_` with its own prototype methods (value, toString, push, concat, ...).
Napi::Function createWrapper(Napi::Env env);

// Adds `chain` and `mixin` to `methods`.
void registerWrapperMethods(Napi::Object methods);

// Copies every function of `source` onto `_` and, as a method taking the wrapped value first,
// onto its prototype.
void mixInto(Napi::Function wrapper, Napi::Value source);
