#include <napi.h>

#include <numeric>
#include <span>

namespace {

double mean(std::span<const double> values) {
  const double sum = std::accumulate(values.begin(), values.end(), 0.0);
  return sum / static_cast<double>(values.size());
}

Napi::Value Mean(const Napi::CallbackInfo& info) {
  const Napi::Env env = info.Env();

  if (info.Length() != 1 || !info[0].IsTypedArray() ||
      info[0].As<Napi::TypedArray>().TypedArrayType() != napi_float64_array) {
    throw Napi::TypeError::New(env, "mean expects one Float64Array");
  }

  const auto values = info[0].As<Napi::Float64Array>();
  if (values.ElementLength() == 0) {
    throw Napi::RangeError::New(env, "mean of an empty array is undefined");
  }

  // Borrowed, not copied: V8 owns this memory, so the span must not outlive this call.
  return Napi::Number::New(env, mean({values.Data(), values.ElementLength()}));
}

Napi::Object Init(Napi::Env env, Napi::Object exports) {
  exports.Set("mean", Napi::Function::New(env, Mean, "mean"));
  return exports;
}

}  // namespace

NODE_API_MODULE(addon, Init)
