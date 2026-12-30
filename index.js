import { createRequire } from 'node:module'

// Native addons can only be loaded through require(), not import.
const require = createRequire(import.meta.url)
const buildPreset = process.env.ADDON_BUILD ?? 'release'

export const { mean } = require(`./build/${buildPreset}/addon.node`)
