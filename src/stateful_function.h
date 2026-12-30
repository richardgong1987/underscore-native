#pragma once

#include <napi.h>

#include <memory>
#include <utility>

// Creates a JS function that remembers a JS value.
//
// The value is stored on the function itself, and C++ holds only a weak reference to the function.
// A strong reference would leak whenever `state` refers back to the function, because V8 cannot
// collect a cycle that passes through C++.
//
// `handler` is called as handler(const Napi::CallbackInfo&, Napi::Value state) -> Napi::Value.
template <typename Handler>
Napi::Function makeStatefulFunction(Napi::Env env, Napi::Value state, Handler handler) {
  const auto stateKey = [](Napi::Env callEnv) {
    return Napi::Symbol::For(callEnv, "underscore-native.state");
  };

  auto self = std::make_unique<Napi::FunctionReference>();
  Napi::FunctionReference& selfSlot = *self;

  auto function = Napi::Function::New(
      env, [self = std::move(self), handler = std::move(handler),
            stateKey](const Napi::CallbackInfo& info) -> Napi::Value {
        return handler(info, self->Value().Get(stateKey(info.Env())));
      });

  selfSlot = Napi::Weak(function);
  function.DefineProperty(Napi::PropertyDescriptor::Value(stateKey(env), state, napi_default));
  return function;
}
