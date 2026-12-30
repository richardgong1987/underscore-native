#include "wrapper.h"

#include <algorithm>
#include <string>
#include <vector>

#include "addon_data.h"
#include "stateful_function.h"

namespace {

constexpr auto kWrappedKey = "_wrapped";
constexpr auto kChainKey = "_chain";

Napi::Function wrapperOf(Napi::Env env) {
  return env.GetInstanceData<AddonData>()->wrapper.Value();
}

Napi::Object thisObject(const Napi::CallbackInfo& info) { return info.This().ToObject(); }

bool isNullish(Napi::Value value) { return value.IsNull() || value.IsUndefined(); }

std::vector<napi_value> argumentsOf(const Napi::CallbackInfo& info) {
  std::vector<napi_value> arguments;
  arguments.reserve(info.Length());
  for (size_t i = 0; i < info.Length(); ++i) arguments.push_back(info[i]);
  return arguments;
}

bool isWrapper(Napi::Value value, Napi::Function wrapper) {
  return value.IsObject() && value.As<Napi::Object>().InstanceOf(wrapper);
}

// _(value)
Napi::Value wrap(const Napi::CallbackInfo& info) {
  const Napi::Function wrapper = wrapperOf(info.Env());
  if (isWrapper(info[0], wrapper)) return info[0];
  if (!isWrapper(info.This(), wrapper)) return wrapper.New({info[0]});

  thisObject(info).Set(kWrappedKey, info[0]);
  return info.This();
}

Napi::Value unwrap(const Napi::CallbackInfo& info) { return thisObject(info).Get(kWrappedKey); }

Napi::Value wrappedToString(const Napi::CallbackInfo& info) {
  // String(x) accepts symbols; Napi's ToString() throws on them.
  const auto toString = info.Env().Global().Get("String").As<Napi::Function>();
  return toString.Call({unwrap(info)});
}

Napi::Value chain(const Napi::CallbackInfo& info) {
  const Napi::Value instance = wrapperOf(info.Env()).Call({info[0]});
  instance.As<Napi::Object>().Set(kChainKey, true);
  return instance;
}

// Keeps a chain going: the result of a method called on a chained wrapper is wrapped again.
Napi::Value chainResult(const Napi::CallbackInfo& info, Napi::Value result) {
  if (!thisObject(info).Get(kChainKey).ToBoolean()) return result;

  const auto rewrapped = wrapperOf(info.Env()).Call({result}).As<Napi::Object>();
  return rewrapped.Get("chain").As<Napi::Function>().Call(rewrapped, {});
}

// push, pop, ...: change the wrapped array and return it.
Napi::Value callArrayMutator(const Napi::CallbackInfo& info, Napi::Value method) {
  const Napi::Value wrapped = unwrap(info);
  if (!isNullish(wrapped)) method.As<Napi::Function>().Call(wrapped, argumentsOf(info));
  return chainResult(info, wrapped);
}

// shift, splice: as above, but an emptied array-like object also loses its index 0.
Napi::Value callArrayRemover(const Napi::CallbackInfo& info, Napi::Value method) {
  const Napi::Value wrapped = unwrap(info);
  if (!isNullish(wrapped)) {
    method.As<Napi::Function>().Call(wrapped, argumentsOf(info));
    auto list = wrapped.ToObject();
    if (list.Get("length").StrictEquals(Napi::Number::New(info.Env(), 0))) list.Delete(uint32_t{0});
  }
  return chainResult(info, wrapped);
}

// concat, join, slice: return a new value.
Napi::Value callArrayAccessor(const Napi::CallbackInfo& info, Napi::Value method) {
  Napi::Value result = unwrap(info);
  if (!isNullish(result)) result = method.As<Napi::Function>().Call(result, argumentsOf(info));
  return chainResult(info, result);
}

// A function mixed into `_`, called as a method: the wrapped value becomes its first argument.
Napi::Value callMixedIn(const Napi::CallbackInfo& info, Napi::Value function) {
  std::vector<napi_value> arguments = argumentsOf(info);
  arguments.insert(arguments.begin(), unwrap(info));
  return chainResult(info, function.As<Napi::Function>().Call(wrapperOf(info.Env()), arguments));
}

// Names of all function properties, inherited ones included, in JS sort order (UTF-16 code units).
std::vector<std::u16string> functionNames(Napi::Value source) {
  std::vector<std::u16string> names;
  if (!source.IsObject()) return names;

  const auto object = source.As<Napi::Object>();
  const Napi::Array keys = object.GetPropertyNames();
  for (uint32_t i = 0; i < keys.Length(); ++i) {
    const Napi::HandleScope scope(source.Env());
    const Napi::Value key = keys.Get(i);
    if (object.Get(key).IsFunction()) names.push_back(key.As<Napi::String>().Utf16Value());
  }
  std::sort(names.begin(), names.end());
  return names;
}

Napi::Value mixin(const Napi::CallbackInfo& info) {
  const Napi::Function wrapper = wrapperOf(info.Env());
  mixInto(wrapper, info[0]);
  return wrapper;
}

}  // namespace

Napi::Function createWrapper(Napi::Env env) {
  auto wrapper = Napi::Function::New(env, wrap, "_");
  auto prototype = wrapper.Get("prototype").As<Napi::Object>();

  const auto value = Napi::Function::New(env, unwrap, "value");
  prototype.Set("value", value);
  prototype.Set("toJSON", value);
  prototype.Set("valueOf", value);
  prototype.Set("toString", Napi::Function::New(env, wrappedToString, "toString"));

  const auto arrayPrototype =
      env.Global().Get("Array").As<Napi::Object>().Get("prototype").As<Napi::Object>();
  const auto addArrayMethod = [&](const char* name, auto handler) {
    prototype.Set(name, makeStatefulFunction(env, arrayPrototype.Get(name), handler));
  };
  for (const char* name : {"pop", "push", "reverse", "sort", "unshift"}) {
    addArrayMethod(name, callArrayMutator);
  }
  for (const char* name : {"shift", "splice"}) addArrayMethod(name, callArrayRemover);
  for (const char* name : {"concat", "join", "slice"}) addArrayMethod(name, callArrayAccessor);

  return wrapper;
}

void registerWrapperMethods(Napi::Object methods) {
  const Napi::Env env = methods.Env();
  methods.Set("chain", Napi::Function::New(env, chain, "chain"));
  methods.Set("mixin", Napi::Function::New(env, mixin, "mixin"));
}

void mixInto(Napi::Function wrapper, Napi::Value source) {
  const Napi::Env env = wrapper.Env();
  auto prototype = wrapper.Get("prototype").As<Napi::Object>();

  for (const std::u16string& name : functionNames(source)) {
    const Napi::HandleScope scope(env);
    const auto key = Napi::String::New(env, name);
    const Napi::Value function = source.As<Napi::Object>().Get(key);
    wrapper.Set(key, function);
    prototype.Set(key, makeStatefulFunction(env, function, callMixedIn));
  }
}
