#include <napi.h>

#include <memory>

#include "addon_data.h"
#include "wrapper.h"

namespace {

constexpr auto kUnderscoreVersion = "1.13.9";

Napi::Object Init(Napi::Env env, Napi::Object /*exports*/) {
  Napi::Function wrapper = createWrapper(env);

  auto data = std::make_unique<AddonData>();
  data->wrapper = Napi::Persistent(wrapper);
  env.SetInstanceData(data.release());  // Node-API owns it now and deletes it on unload.

  auto methods = Napi::Object::New(env);
  registerWrapperMethods(methods);
  methods.Set("default", wrapper);
  mixInto(wrapper, methods);

  wrapper.Set("VERSION", kUnderscoreVersion);
  wrapper.Set("_", wrapper);
  return wrapper;  // Replaces `exports`, so require() returns `_` itself.
}

}  // namespace

NODE_API_MODULE(addon, Init)
