// These two read underscore-umd.js, a bundle this addon does not have.
const umdTests = new Set(['noConflict (node vm)', 'Legacy Node API'])

const runTest = QUnit.test
QUnit.test = Object.assign(
  (name, callback) => (umdTests.has(name) ? QUnit.skip(name) : runTest(name, callback)),
  runTest,
)
