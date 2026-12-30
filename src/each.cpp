#include "each.h"

#include <optional>

namespace {

constexpr double kMaxSafeInteger = 9007199254740991;  // 2^53 - 1

bool isNullish(Napi::Value value) { return value.IsNull() || value.IsUndefined(); }

// The length of an array-like object, or nothing if `object` is not array-like.
std::optional<double> arrayLikeLength(Napi::Object object) {
  const Napi::Value length = object.Get("length");
  if (!length.IsNumber()) return std::nullopt;

  const double count = length.As<Napi::Number>().DoubleValue();
  if (count >= 0 && count <= kMaxSafeInteger) return count;
  return std::nullopt;
}

// Same as Object.keys(). Napi's GetPropertyNames() would include inherited keys.
Napi::Array ownKeys(Napi::Object object) {
  const Napi::Env env = object.Env();
  constexpr auto kFilter = static_cast<napi_key_filter>(napi_key_enumerable | napi_key_skip_symbols);

  napi_value keys = nullptr;
  const napi_status status = napi_get_all_property_names(
      env, object, napi_key_own_only, kFilter, napi_key_numbers_to_strings, &keys);
  if (status != napi_ok) throw Napi::Error::New(env);
  return Napi::Array(env, keys);
}

// _.each(collection, iteratee, context)
Napi::Value each(const Napi::CallbackInfo& info) {
  const Napi::Env env = info.Env();
  const Napi::Value collection = info[0];
  const Napi::Value iteratee = info[1];
  const Napi::Value context = info[2];  // undefined when the caller leaves it out

  if (isNullish(collection)) return collection;
  const Napi::Object object = collection.ToObject();

  const auto visit = [&](Napi::Value key) {
    const Napi::Value value = object.Get(key);
    // Checked per visit, not up front: Underscore accepts a bad iteratee for an empty collection.
    if (!iteratee.IsFunction()) throw Napi::TypeError::New(env, "iteratee is not a function");
    iteratee.As<Napi::Function>().Call(context, {value, key, collection});
  };

  if (const std::optional<double> length = arrayLikeLength(object)) {
    for (double i = 0; i < *length; ++i) {
      // Frees this iteration's JS handles; otherwise they pile up until `each` returns.
      const Napi::HandleScope scope(env);
      visit(Napi::Number::New(env, i));
    }
  } else {
    const Napi::Array keys = ownKeys(object);
    for (uint32_t i = 0; i < keys.Length(); ++i) {
      const Napi::HandleScope scope(env);
      visit(keys.Get(i));
    }
  }
  return collection;
}

}  // namespace

void registerEach(Napi::Object methods) {
  const auto eachFunction = Napi::Function::New(methods.Env(), each, "each");
  methods.Set("each", eachFunction);
  methods.Set("forEach", eachFunction);
}
