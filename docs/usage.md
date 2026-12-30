# User guide

How to install this addon, call it from your own project, and fix common problems. To work on the
addon itself, see [Adding a method](../README.md#adding-a-method) and
[Debugging in CLion](../README.md#debugging-in-clion).

- [Is this for you?](#is-this-for-you)
- [Requirements](#requirements)
- [Install and build](#install-and-build)
- [Use it in your project](#use-it-in-your-project)
- [API](#api)
- [Commands](#commands)
- [Troubleshooting](#troubleshooting)

## Is this for you?

This is a C++ practice project that reimplements [Underscore.js](https://underscorejs.org) 1.13.9 as a
Node.js native addon. **For production code, use the original `underscore` package**: it is complete,
needs no compiler and is usually faster.

Use this one to learn how a native addon works, or to experiment with one. Current limits:

- Only `each` and its alias `forEach` exist.
- `_` is a plain object, not a function. `_(list).each(...)` and `_.chain(list)` do not work.
- It is not published on npm, so you build it from source.
- It runs in Node.js only, not in browsers.
- There are no TypeScript type definitions.

## Requirements

| Tool | Needed | Tested with |
| --- | --- | --- |
| Node.js | a version with Node-API 9 | 26.15.1 |
| CMake | 3.25 or later | 4.5.2 |
| Ninja | any recent version | 1.13.2 |
| C++ compiler | C++20 support | Apple clang 21 |

It has been tested only on macOS with Apple silicon. Linux may work but is untested. Windows with MSVC
is not supported: the build uses Clang and GCC flags.

On macOS:

```sh
xcode-select --install      # the C++ compiler
brew install node cmake ninja
```

## Install and build

```sh
git clone https://github.com/richardgong1987/underscore-native.git
cd underscore-native
npm install                 # downloads the Node-API headers; does not compile
npm run build               # compiles build/release/addon.node
```

Check that it works:

```sh
npm test
```

The summary should end with `fail 0`.

## Use it in your project

Build the addon first, as above. Then install it by path from your own project:

```sh
cd ../my-project
npm install ../underscore-native
```

npm creates a link to the folder, not a copy. So keep the folder where it is, and after changing the
C++ code only run `npm run build` there again.

CommonJS:

```js
const _ = require('underscore-native')

_.each(['a', 'b'], (value) => console.log(value))
```

ES modules must use the default import. `import { each } from 'underscore-native'` fails, because
Node cannot see the names inside a native addon.

```js
import _ from 'underscore-native'

_.each(['a', 'b'], (value) => console.log(value))
```

## API

### `_.each(collection, iteratee, [context])`

Alias: `forEach`. Calls `iteratee` once for each element, in order, and returns `collection` itself.

| Parameter | Meaning |
| --- | --- |
| `collection` | What to go through: see the table below |
| `iteratee` | Function called as `iteratee(value, key, collection)` |
| `context` | Optional. The value of `this` inside `iteratee`; arrow functions ignore it |

| `collection` | What is visited | `key` |
| --- | --- | --- |
| Array, string, or object with a numeric `length` (0 to 2^53 − 1) | indexes 0 to `length` − 1 | the index, a number |
| Any other object | its own enumerable properties, without symbols | the property name, a string |
| `null`, `undefined`, a number or a boolean | nothing | |

**An array**

```js
_.each(['a', 'b'], (value, index) => console.log(index, value))
// 0 a
// 1 b
```

**An object**

```js
_.each({ one: 1, two: 2 }, (value, key) => console.log(key, value))
// one 1
// two 2
```

**With a context.** Use `function`, not an arrow function:

```js
const totals = { sum: 0 }
_.each([1, 2, 3], function (value) { this.sum += value }, totals)
console.log(totals.sum)
// 6
```

**Things to know**

- **You cannot stop early.** `break` does not exist here, and `return false` has no effect. Use
  `for...of` when you need to stop.
- **It does not wait for promises.** An `async` iteratee is started for every element at once.
- **An object with a numeric `length` is treated as a list**, so its other properties are skipped:

  ```js
  _.each({ length: 1, 0: 'x', name: 'y' }, (value, key) => console.log(key, value))
  // 0 x
  ```

- **Holes in sparse arrays are visited** as `undefined`, unlike with `Array.prototype.forEach`.

**Errors.** An exception thrown by `iteratee` stops the loop and reaches your code unchanged. If
`iteratee` is not a function, `each` throws a `TypeError`, but only when there is an element to visit.

## Commands

Run these in the `underscore-native` folder.

| Command | What it does |
| --- | --- |
| `npm run build` | Release build, in `build/release/` |
| `npm run build:debug` | Debug build, in `build/debug/` |
| `npm test` | Release build, then the tests |
| `npm run test:asan` | Tests with memory and undefined-behaviour checks (macOS only) |
| `node playground/each.js` | Runs a small example; build first |

`index.js` loads the release build by default. The environment variable `ADDON_BUILD` selects another:

```sh
npm run build:debug
ADDON_BUILD=debug node playground/each.js
```

## Troubleshooting

| Message | Cause | Fix |
| --- | --- | --- |
| `Cannot find module './build/release/addon.node'` | The addon is not compiled | `npm run build` |
| `Cannot find module './build/debug/addon.node'` | `ADDON_BUILD=debug` is set, but there is no debug build | `npm run build:debug` |
| `Node-API headers not found` | Dependencies are missing | `npm install` |
| `unable to find a build program corresponding to "Ninja"` | Ninja is not installed | `brew install ninja` |
| `Named export 'each' not found` | A named import was used | `import _ from 'underscore-native'` |
| `_ is not a function` | `_(...)` is not implemented | Call `_.each(list, ...)` |
| `_.map is not a function` (or another method) | That method is not implemented yet | Use the original `underscore` |
| `iteratee is not a function` | The second argument is missing or not a function | Pass a function |

**A C++ change has no effect.** Rebuild, and check that you rebuilt the build you are running: `npm run
build` does not update the debug build. Then restart Node, which keeps a loaded addon until it exits.

**The build fails after moving the folder or upgrading tools.** CMake remembers old paths. Delete the
`build/` folder and build again.
