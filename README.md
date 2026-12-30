# node-addons

Practice project for Node.js native addons in C++20, using Node-API through `node-addon-api`.

```sh
npm install
npm test            # release build + tests
npm run test:asan   # same tests under AddressSanitizer and UBSan (macOS)
npm run build:debug # then run with ADDON_BUILD=debug
```

`test:asan` runs the tests in-process because the ASan runtime removes `DYLD_INSERT_LIBRARIES` from
the environment, so child test processes would start without it.

| Path | Role |
| --- | --- |
| `src/addon.cpp` | C++ code and its JavaScript bindings |
| `index.js` | Loads the `.node` binary and exports its functions |
| `test/` | Tests, run from JavaScript with `node --test` |

## Adding a function

1. Write it in `src/addon.cpp` and register it in `Init`.
2. Export it from `index.js`.
3. Test it in `test/`.

New `.cpp` files must be listed in `add_library` in `CMakeLists.txt`.

## Debugging in CLion

1. Run `npm install`, then enable the `debug` preset in Settings > Build > CMake.
2. Edit the `addon` run configuration: set the executable to the output of `which node`, the program
   arguments to `--test-isolation=none --test`, the working directory to the project root, and the
   environment to `ADDON_BUILD=debug`.
3. Set a breakpoint in `src/addon.cpp` and press Debug.
