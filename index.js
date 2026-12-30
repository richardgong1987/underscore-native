const buildPreset = process.env.ADDON_BUILD ?? 'release'

module.exports = require(`./build/${buildPreset}/addon.node`)
