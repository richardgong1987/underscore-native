import assert from 'node:assert/strict'
import { it } from 'node:test'

import { mean } from '../index.js'

it('averages the values of a Float64Array', () => {
  assert.equal(mean(new Float64Array([1, 2, 6])), 3)
})

it('respects the offset of a subarray view', () => {
  assert.equal(mean(new Float64Array([100, 2, 4]).subarray(1)), 3)
})

it('rejects anything that is not a single Float64Array', () => {
  assert.throws(() => mean(), TypeError)
  assert.throws(() => mean([1, 2, 3]), TypeError)
  assert.throws(() => mean(new Float32Array([1, 2])), TypeError)
})

it('rejects an empty array', () => {
  assert.throws(() => mean(new Float64Array()), RangeError)
})
