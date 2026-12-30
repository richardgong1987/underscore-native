const assert = require('node:assert/strict')
const { describe, it } = require('node:test')

const underscore = require('underscore')
const _ = require('..')

// The arguments of every iteratee call, in order.
const callsOf = (each, collection) => {
  const calls = []
  each(collection, (...args) => calls.push(args))
  return calls
}

const assertSameCalls = (collection) => {
  assert.deepEqual(callsOf(_.each, collection), callsOf(underscore.each, collection))
}

describe('each', () => {
  it('has the alias forEach', () => {
    assert.equal(_.forEach, _.each)
  })

  it('step 1: visits array elements with (value, index, array)', () => {
    assertSameCalls(['a', 'b', 'c'])
    assertSameCalls([])
  })

  it('step 2: returns the collection itself', () => {
    const list = [1, 2]
    assert.equal(_.each(list, () => {}), list)
  })

  it('step 3: visits object properties with (value, key, object)', () => {
    assertSameCalls({ one: 1, two: 2 })
  })

  it('step 3: skips inherited properties', () => {
    assertSameCalls(Object.assign(Object.create({ inherited: 1 }), { own: 2 }))
  })

  it('step 4: treats any object with a numeric length as a list', () => {
    assertSameCalls({ 0: 'a', 1: 'b', length: 2 })
  })

  it('step 5: does nothing for null and undefined, and returns them', () => {
    for (const nothing of [null, undefined]) {
      assertSameCalls(nothing)
      assert.equal(_.each(nothing, () => {}), nothing)
    }
  })

  it('step 6: uses context as `this`', () => {
    const context = {}
    let receiver
    _.each([1], function () { receiver = this }, context)
    assert.equal(receiver, context)
  })

  it('step 7: lets an exception from the iteratee reach the caller', () => {
    const error = new Error('stop')
    assert.throws(() => _.each([1], () => { throw error }), (thrown) => thrown === error)
  })

  it('visits strings, sparse arrays and numeric keys like Underscore', () => {
    assertSameCalls('abc')
    assertSameCalls([1, , 3])
    assertSameCalls({ 2: 'b', 1: 'a', [Symbol('hidden')]: 'c' })
    assertSameCalls({ length: -1 })
    assertSameCalls(42)
  })

  it('rejects a missing iteratee only when there is something to visit', () => {
    for (const each of [_.each, underscore.each]) {
      assert.throws(() => each([1]), TypeError)
      assert.doesNotThrow(() => each([]))
    }
  })
})
