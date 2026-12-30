const assert = require('node:assert/strict')
const { it } = require('node:test')
const { setFlagsFromString } = require('node:v8')
const { runInNewContext } = require('node:vm')
const { Worker } = require('node:worker_threads')

const underscore = require('underscore')
const _ = require('..')

// Runs the same scenario on both libraries and expects the same outcome.
const assertSameAsUnderscore = (scenario) => {
  const outcomeOf = (library) => {
    try {
      return { returned: scenario(library) }
    } catch (error) {
      return { threw: error?.constructor?.name ?? error }
    }
  }
  assert.deepEqual(outcomeOf(_), outcomeOf(underscore))
}

it('wraps with and without new, and never wraps twice', () => {
  const instance = _([1])
  assert.ok(instance instanceof _)
  assert.ok(new _([1]) instanceof _)
  assert.equal(_(instance), instance)
  assert.equal(new _(instance), instance)
})

it('supports subclasses', () => {
  class Sub extends _ {}
  assert.ok(new Sub(1) instanceof Sub)
  assert.equal(new Sub(1).value(), 1)
})

it('converts wrapped values like Underscore', () => {
  for (const value of [1, 'a', null, undefined, [1, 2], { a: 1 }, Symbol('s')]) {
    assertSameAsUnderscore((lib) => lib(value).toString())
    assertSameAsUnderscore((lib) => lib(value).valueOf())
    assertSameAsUnderscore((lib) => JSON.stringify(lib(value)))
  }
})

it('applies array methods like Underscore', () => {
  assertSameAsUnderscore((lib) => lib([3, 1, 2]).sort())
  assertSameAsUnderscore((lib) => lib([1, 2]).concat([3], 4))
  assertSameAsUnderscore((lib) => lib('abc').slice(1))
  assertSameAsUnderscore((lib) => lib(null).push(1))
  assertSameAsUnderscore((lib) => lib({ 0: 'a', length: 1 }).shift())
  assertSameAsUnderscore((lib) => lib({ 0: 'a', length: 1 }).splice(0, 1))
  assertSameAsUnderscore((lib) => lib(5).join())
  assertSameAsUnderscore((lib) => lib([1, 2, 3]).chain().reverse().push(0).join('-').value())
})

it('passes the wrapped value first to mixed-in functions', () => {
  const inherited = Object.create({ nativeTestJoin: (...parts) => parts.join() })
  inherited.notAFunction = 1
  assertSameAsUnderscore((lib) => {
    const returned = lib.mixin(inherited)
    const results = [lib('a').nativeTestJoin('b', 'c'), lib('a').chain().nativeTestJoin('b').value()]
    const wasSkipped = !('notAFunction' in lib)
    delete lib.nativeTestJoin
    delete lib.prototype.nativeTestJoin
    return [returned === lib, results, wasSkipped]
  })
})

it('accepts anything as a mixin source', () => {
  for (const source of [null, undefined, 1, 'abc', {}]) {
    assertSameAsUnderscore((lib) => lib.mixin(source) === lib)
  }
})

it('lets the exact error of a mixed-in function through', () => {
  for (const thrown of [new Error('boom'), 42]) {
    _.mixin({ nativeTestThrow: () => { throw thrown } })
    assert.throws(() => _(1).nativeTestThrow(), (caught) => caught === thrown)
  }
  delete _.nativeTestThrow
  delete _.prototype.nativeTestThrow
})

it('does not leak a mixed-in function that refers to its own method', async () => {
  setFlagsFromString('--expose-gc')
  const collectGarbage = runInNewContext('gc')
  const cycleCount = 100
  let collectedCount = 0
  const registry = new FinalizationRegistry(() => { collectedCount += 1 })

  const createCycle = () => {
    let method
    const callback = () => method
    _.mixin({ nativeTestCycle: callback })
    method = _.prototype.nativeTestCycle
    registry.register(callback)
  }
  for (let i = 0; i < cycleCount; i++) createCycle()
  delete _.nativeTestCycle
  delete _.prototype.nativeTestCycle

  for (let i = 0; i < 20 && collectedCount < cycleCount; i++) {
    collectGarbage()
    await new Promise((resolve) => setTimeout(resolve, 10))
  }
  // Optimised code or the stack may keep the last one alive.
  assert.ok(collectedCount >= cycleCount - 1, `collected ${collectedCount} of ${cycleCount}`)
})

it('works in worker threads', async () => {
  const source = `
    const _ = require(${JSON.stringify(require.resolve('..'))})
    require('node:worker_threads').parentPort.postMessage(_([1]).chain().push(2).value())`
  const received = await new Promise((resolve, reject) => {
    const worker = new Worker(source, { eval: true })
    worker.on('error', reject)
    worker.on('message', resolve)
  })
  assert.deepEqual(received, [1, 2])
  assert.deepEqual(_([3]).push(4), [3, 4])
})
