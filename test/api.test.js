const assert = require('node:assert/strict')
const { it } = require('node:test')

const underscore = require('underscore')
const _ = require('..')

// Own properties only: every function inherits names such as `bind`.
const isExported = (name) => Object.hasOwn(_, name)

it('exports nothing that Underscore does not', () => {
  assert.deepEqual(Object.keys(_).filter((name) => !Object.hasOwn(underscore, name)), [])
})

it('reports the Underscore version it implements', () => {
  assert.equal(_.VERSION, underscore.VERSION)
})

it('makes the same names aliases of each other', () => {
  const names = Object.keys(underscore).filter(isExported)
  for (const a of names) {
    for (const b of names) {
      assert.equal(_[a] === _[b], underscore[a] === underscore[b], `${a} and ${b}`)
    }
  }
})

// Remove `todo` when the last method is in.
it('exports everything that Underscore does', { todo: true }, () => {
  const missing = Object.keys(underscore).filter((name) => !isExported(name))
  assert.ok(missing.length === 0, `${missing.length} names still missing`)
})
