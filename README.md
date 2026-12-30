# underscore-native

[Underscore.js](https://underscorejs.org) implemented in C++20 as a Node.js native addon, using
Node-API through `node-addon-api`. This is a practice project: the goal is to support every Underscore
method, not to be faster than the original.

Implemented so far: the `_` wrapper, `chain` and `mixin`. See [docs/design.md](docs/design.md) for the plan.

```sh
npm install
npm test                 # release build + our own tests
npm run test:upstream    # Underscore's own test suite; fails until every method exists
npm run test:upstream -- --module Chaining     # one module of it
npm run test:asan        # our tests under AddressSanitizer and UBSan (macOS)
npm run test:upstream:asan
npm run build:debug      # then run with ADDON_BUILD=debug
```

`test:asan` runs the tests in-process because the ASan runtime removes `DYLD_INSERT_LIBRARIES` from
the environment, so child test processes would start without it.

| Path | Role |
| --- | --- |
| `src/addon.cpp` | Entry point: builds `_` and registers the methods |
| `src/wrapper.cpp` | `_`, `chain`, `mixin` and the prototype methods |
| `src/stateful_function.h` | Creates JS functions that remember a value without leaking it |
| `index.js` | Loads the `.node` binary |
| `test/` | Our tests, many comparing against the real `underscore` |
| `test-upstream/` | Underscore's own tests, unmodified |

## Adding a method

1. Write it in the file of its category (see the design document). List a new `.cpp` file in
   `add_library` in `CMakeLists.txt`.
2. Set it, and its aliases, on `methods` in a `register...Methods` function called from `Init`.
   `mixInto` then adds it to both `_` and `_.prototype`.
3. Run the matching upstream module.

## Debugging in CLion

1. Run `npm install`, then enable the `debug` preset in Settings > Build > CMake.
2. Edit the `addon` run configuration: set the executable to the output of `which node`, the program
   arguments to `--test-isolation=none --test`, the working directory to the project root, and the
   environment to `ADDON_BUILD=debug`.
3. Set a breakpoint in `src/addon.cpp` and press Debug.
