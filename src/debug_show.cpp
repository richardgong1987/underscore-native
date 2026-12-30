#include <napi.h>

#include <string>

// For the debugger only: evaluate `show(value)` at a breakpoint to read a JS value, which otherwise
// appears as a bare pointer. Compiled in Debug builds only, and never called by the addon itself.
std::string show(Napi::Value value);

std::string show(Napi::Value value) {
  const Napi::Env env = value.Env();
  const Napi::HandleScope scope(env);
  try {
    const auto json = env.Global().Get("JSON").As<Napi::Object>();
    const Napi::Value text = json.Get("stringify").As<Napi::Function>().Call(json, {value});
    if (text.IsString()) return text.As<Napi::String>().Utf8Value();
  } catch (const Napi::Error&) {
    // Cyclic objects have no JSON form; String() below still describes them.
  }
  try {
    const auto toString = env.Global().Get("String").As<Napi::Function>();
    return toString.Call({value}).As<Napi::String>().Utf8Value();
  } catch (const Napi::Error&) {
    return "<cannot be shown>";
  }
}
