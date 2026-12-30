# underscore-native

[Underscore.js](https://underscorejs.org) implemented in C++20 as a Node.js native addon, using
Node-API through `node-addon-api`. This is a practice project: the goal is to support every Underscore
method, not to be faster than the original.

**New here? Read the [user guide](docs/usage.md)**: installation, use from your own project, API and
troubleshooting.

Implemented so far: `each`. See [docs/design.md](docs/design.md) for the long-term plan. The `full-scaffold`
branch holds an earlier version with the `_` wrapper, `chain` and `mixin`.

```sh
npm install
npm test                 # release build + our own tests
npm run test:asan        # our tests under AddressSanitizer and UBSan (macOS)
npm run build:debug      # then run with ADDON_BUILD=debug
```

`test:asan` runs the tests in-process because the ASan runtime removes `DYLD_INSERT_LIBRARIES` from
the environment, so child test processes would start without it.

| Path | Role |
| --- | --- |
| `src/addon.cpp` | Entry point: registers every method |
| `src/each.cpp` | `each`; every method has its own file |
| `src/debug_show.cpp` | `show(value)`, for reading JS values in the debugger; Debug builds only |
| `index.js` | Loads the `.node` binary |
| `playground/` | Small programs to step through in the debugger |
| `test/` | Our tests, comparing against the real `underscore` |

## Adding a method

1. Write it in `src/<method>.cpp`, and list that file in `add_library` in `CMakeLists.txt`.
2. In the same file, write `register<Method>`, which sets the method and its aliases on `methods`.
   Declare it in `src/<method>.h` and call it from `Init` in `src/addon.cpp`.
3. Add tests in `test/<method>.test.js` that compare it with the real `underscore`, then run `npm test`.
4. Add `playground/<method>.js`, and a table here of what the debugger shows at each stop.

## Debugging in CLion

A `.node` file is a library, so it cannot run alone. CLion starts `node`, and `node` loads the addon.

### Setup, once

1. Run `npm install`.
2. In Settings > Build, Execution, Deployment > CMake, enable the `debug` preset profile and disable
   the default `Debug` profile. **The default one builds into `cmake-build-debug/`, which `index.js`
   never loads**, so your breakpoints would not match the code that runs.
3. In Run > Edit Configurations, edit the CMake Application `addon`:

   | Field | Value |
   | --- | --- |
   | Target | `addon` |
   | Executable | the output of `which node` |
   | Program arguments | `playground/each.js` |
   | Working directory | the project root |
   | Environment variables | `ADDON_BUILD=debug` |

   Keep the Build step under "Before launch", so your latest code is always compiled first.

### Every time

1. Choose `addon` with the `debug` profile in the toolbar.
2. Click in the gutter of `src/each.cpp` to set a breakpoint.
3. Press Debug (the bug icon), not Run.

To debug the tests instead, set the program arguments to `--test-isolation=none --test`. Without
`--test-isolation=none`, the tests run in child processes that the debugger does not follow.

### Reading JS values

A `Napi::Value` only shows a pointer (`_value = 0x...`), because the data lives inside V8. At a
breakpoint, open Evaluate Expression and call the helper from `src/debug_show.cpp`:

```
show(key)
show(value)
show(collection)
```

Evaluate a variable only after the line that declares it has run. In the LLDB console, write
`expr show(key)`.

### A walk through `each`

Debug `playground/each.js` with a breakpoint on the first line of `visit`. It stops four times:

| Stop | `show(key)` | `show(collection)` |
| --- | --- | --- |
| 1 | `0` | `["a","b"]` |
| 2 | `1` | `["a","b"]` |
| 3 | `"one"` | `{"one":1,"two":2}` |
| 4 | `"two"` | `{"one":1,"two":2}` |

`_.each(null, ...)` never stops there: it returns at the `isNullish` check.

At each stop, click `each` in the call stack, one frame below `visit`, to see which loop called it.

### Without CLion

```sh
npm run build:debug
ADDON_BUILD=debug lldb -- "$(which node)" playground/each.js
(lldb) breakpoint set -f each.cpp -n each
(lldb) run
```

LLDB first says the breakpoint is pending. That is normal: the addon is not loaded yet.

## Licence

[MIT](LICENSE). The behaviour follows [Underscore.js](https://github.com/jashkenas/underscore), which is
also MIT-licensed.
