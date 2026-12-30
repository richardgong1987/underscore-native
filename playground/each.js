// A small program to step through in the debugger. Change it freely.
const _ = require('..')

_.each(['a', 'b'], (value, index) => console.log('array ', index, value))
_.each({ one: 1, two: 2 }, (value, key) => console.log('object', key, value))
_.each(null, () => console.log('never printed'))
