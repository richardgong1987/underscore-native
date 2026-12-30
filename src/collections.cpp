#include "collections.h"

namespace {

// _.each(collection, iteratee, context)
Napi::Value each(const Napi::CallbackInfo& info) {
  // TODO: implement; test/collections.test.js describes the behaviour step by step.
  throw Napi::Error::New(info.Env(), "each is not implemented yet");
}

}  // namespace

void registerCollectionMethods(Napi::Object methods) {
  const auto eachFunction = Napi::Function::New(methods.Env(), each, "each");
  methods.Set("each", eachFunction);
  methods.Set("forEach", eachFunction);
}
