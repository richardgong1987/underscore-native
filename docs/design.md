# Native Underscore: Design

Status: step 1 of the [order of work](#order-of-work) is done.

## Problem

Implement every method of [Underscore.js](https://underscorejs.org) in C++ as a Node.js addon.
The purpose is to practise C++ and Node-API. Speed is not a goal, for the reason given in
[Performance](#performance).

Let $U$ be the set of names exported by `underscore@1.13.9`, $N$ the set exported by this addon, and
$f_U$, $f_N$ the two implementations of a function $f$. The project is done when

$$
N = U \quad\wedge\quad \forall f \in U,\ \forall x:\ f_N(x) \equiv f_U(x)
$$

where $\equiv$ means the same return value, the same exception and the same calls to user callbacks,
in the same order. For `random`, `sample`, `shuffle`, `now` and `uniqueId`, it means the same
contract, not the same value.

$|U| = 147$: two values (`VERSION`, `templateSettings`) and 145 function names. Many names are
aliases (`map` = `collect`), so there are 124 distinct functions: `_` itself and 123 methods.

**Out of scope:** browsers, the UMD build and `noConflict`, old-engine workarounds (IE 11,
`hasEnumBug`), and tree-shaking.

## Approach

All behaviour lives in C++. `index.js` only loads the binary and exports it.

```
index.js → addon.cpp (Init) → register functions of each category → JS engine through Node-API
```

### Files

One file per Underscore category, so a method is found where its documentation is.

| File | Methods |
| --- | --- |
| `src/arrays.cpp` | `first` `initial` `last` `rest` `compact` `flatten` `without` `union` `intersection` `difference` `uniq` `zip` `unzip` `object` `chunk` `range` `indexOf` `lastIndexOf` `sortedIndex` `findIndex` `findLastIndex` |
| `src/collections.cpp` | `each` `map` `reduce` `reduceRight` `find` `filter` `findWhere` `where` `reject` `every` `some` `contains` `invoke` `pluck` `max` `min` `sortBy` `groupBy` `indexBy` `countBy` `partition` `shuffle` `sample` `toArray` `size` |
| `src/functions.cpp` | `bind` `bindAll` `partial` `memoize` `delay` `defer` `throttle` `debounce` `once` `after` `before` `wrap` `negate` `compose` `restArguments` |
| `src/objects.cpp` | `keys` `allKeys` `values` `pairs` `invert` `functions` `mapObject` `create` `extend` `extendOwn` `defaults` `pick` `omit` `clone` `tap` `get` `has` `property` `propertyOf` `matcher` `toPath` `findKey` `isMatch` `isEmpty` |
| `src/predicates.cpp` | `isElement` `isArray` `isObject` `isArguments` `isFunction` `isString` `isNumber` `isFinite` `isNaN` `isBoolean` `isDate` `isRegExp` `isError` `isSymbol` `isMap` `isWeakMap` `isSet` `isWeakSet` `isArrayBuffer` `isDataView` `isTypedArray` `isNull` `isUndefined` |
| `src/is_equal.cpp` | `isEqual` (long enough to stand alone) |
| `src/utility.cpp` | `identity` `constant` `noop` `times` `random` `now` `uniqueId` `iteratee` `escape` `unescape` `result` `template` |
| `src/wrapper.cpp` | `_` `chain` `mixin`, and the prototype methods (`value`, `push`, `concat`, …) |

Shared internals (`cb`, `isArrayLike`, `toPath`, `flatten`) go in a header only once a second file
needs them.

### Decisions

**1. Work on JS values, not on C++ copies.** Most methods accept any type and must keep object
identity, so converting to `std::vector` first would be wrong as well as slow. C++ containers are for
internal state only.

**2. Returned functions keep their state on themselves.** `partial`, `memoize`, `throttle` and others
return a function that remembers JS values. `makeStatefulFunction` in `src/stateful_function.h`
creates all of them. The obvious way, capturing a strong
`Napi::FunctionReference` in a lambda, leaks when the callback also refers to the returned function:

$$
\text{returned function} \to \text{strong reference} \to \text{callback} \to \text{returned function}
$$

V8 treats the strong reference as a root, so it can never collect the cycle. Instead, the captured
values are stored in a non-enumerable property on the returned function, and the lambda holds only a
*weak* reference to that function. In the prototype, 1000 such cycles were created and then collected:

| Design | Collected |
| --- | --- |
| Strong reference | 0 / 1000 |
| State on the function, weak self-reference | 1000 / 1000 |

**3. No global or `static` JS references.** Node can load an addon several times in one process
(worker threads). Per-environment state, such as the `_` constructor and the `uniqueId` counter, goes
in one struct (`AddonData`) registered with `env.SetInstanceData`.

**4. One handle scope per loop iteration.** Handles created in a native call otherwise live until it
returns, so a loop over $n$ elements would hold $O(n)$ handles instead of $O(1)$.

**5. JS errors pass through C++ as exceptions.** With `NAPI_CPP_EXCEPTIONS`, a throwing callback
unwinds the C++ stack, so RAII cleans up. The prototype confirmed that the same `Error` object, or a
thrown primitive, reaches the caller.

**6. Use the engine for what only the engine can do.** The addon calls JS built-ins for regular
expressions, `setTimeout`, and compiling a `template` (`new Function`). Rewriting those would change
behaviour. Like the original, `template` executes its input as code, so it must never be given
untrusted templates.

### Rejected

- **Hybrid JS and C++** (native only where faster): a better product, but it misses the goal.
- **Raw C Node-API:** more boilerplate, and handles would need our own RAII wrappers.
- **V8 API directly:** faster, but breaks between Node versions.

## Performance

**Expect most methods to be slower than the original.** Every property read and callback crosses the
JS/C++ boundary, while V8 inlines plain JS. Prototype results for $10^6$ numbers on this machine,
best of five:

| Method | Underscore | Native | Ratio |
| --- | --- | --- | --- |
| `map(a, x => x + 1)` | 3.1 ms | 101.0 ms | 33× slower |
| `indexOf(a, -1)` | 0.7 ms | 38.1 ms | 54× slower |

C++ pays off when it crosses the boundary once and then works on raw memory. Typed arrays allow that
through `std::span`. Such fast paths (`max`, `min`, `indexOf`) are a later exercise
and need a benchmark to justify them.

## Testing

Upstream's own QUnit suite defines correctness. Its files are copied unmodified, with their MIT
licence, and `require('..')` resolves to this addon.

- **Baseline:** 206 tests run in Node 26. Two of them (`noConflict (node vm)` and `Legacy Node API`)
  test the UMD file and are skipped, so the target is **204**. The cross-document tests need a browser and do not run.
- **Early passes mean little:** alias tests such as `_.head === _.first` pass while both are missing,
  because `undefined === undefined`. The pass count is only meaningful for implemented methods.
- **API check:** a test asserts $N = U$ against the real `underscore` package, a dev dependency
  pinned to 1.13.9, and asserts that aliases are the same function.
- **Memory:** both suites also run under ASan and UBSan. A test in `test/wrapper.test.js` repeats
  the cycle experiment from decision 2.

## Order of work

Each step ends with its part of the upstream suite passing. Steps depend only on earlier ones, except
that upstream tests often use `_(x)`, so the wrapper comes first.

| Step | Content | What it practises |
| --- | --- | --- |
| 1 | Test harness, `_`, `mixin`, `chain` | constructors, prototypes, instance data |
| 2 | Predicates | value types, tags |
| 3 | Objects | property access, key enumeration |
| 4 | `iteratee`, collections | callbacks, handle scopes, exceptions |
| 5 | Arrays | algorithms on JS arrays |
| 6 | Functions | references, garbage collection, timers |
| 7 | `isEqual` | explicit stack, cycle detection |
| 8 | Utility, `template` | strings, UTF-16, calling JS built-ins |
| 9 | Typed-array fast paths | `std::span`, benchmarks |

## Risks

- **Subtle semantics.** `-0`, `NaN`, sparse arrays, surrogate pairs and `length` getters are easy to
  get wrong. The upstream suite covers many cases, not all, so doubtful ones are compared directly
  with the real package.
- **Function metadata.** Native functions report `length` 0, unlike the originals. This matters only
  to code that inspects `length`; it is an accepted difference unless a test needs it.
- **Upstream changes.** The target stays at 1.13.9 until deliberately raised.
