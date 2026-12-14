// The WebAssembly artifact, loaded in Node and held to the numbers the native
// suite is held to.
//
//   node --test wasm/smoke.test.mjs
//
// TOUCHSTONE_WASM names the built `touchstone.mjs`; the default is the build
// directory the README's commands create. Nothing here is a second
// implementation of anything: every expected value is read from a committed
// fixture, or is another entry point of the same module, or is a bound the
// library's own documentation states.

import { test } from 'node:test'
import assert from 'node:assert/strict'
import { readFileSync } from 'node:fs'
import { dirname, resolve } from 'node:path'
import { fileURLToPath, pathToFileURL } from 'node:url'

const root = resolve(dirname(fileURLToPath(import.meta.url)), '..')
const artifact = resolve(process.env.TOUCHSTONE_WASM ?? resolve(root, 'build-wasm/wasm/touchstone.mjs'))
const { default: createTouchstone } = await import(pathToFileURL(artifact).href)
const touchstone = await createTouchstone()

/** A committed JSON file. Python writes NaN as a bare token, which JSON has not got. */
const fixture = (path) =>
  JSON.parse(readFileSync(resolve(root, path), 'utf8').replace(/([:[,]\s*)NaN\b/g, '$1null'))

/** `golden/SCHEMA.md`'s comparison: absolute below 1, relative above. */
const scaledError = (actual, reference) => Math.abs(actual - reference) / Math.max(1, Math.abs(reference))

const rng = fixture('golden/rng-known-answers.json')
const golden = fixture('golden/bs_vanilla.json')
const paths = fixture('golden/paths-known-answers.json')
const experiment = fixture('experiments/2_11_where_it_breaks.json')
const normal = fixture('golden/normal-known-answers.json')
const sviSlices = fixture('golden/svi_slice.json')
const sviRecord = fixture('golden/svi_fit_touchstone.json')
const sviMarket = fixture(`golden/${sviRecord.market}`)
const sviQuantLib = fixture('golden/svi_fit.json')
const sviKnown = fixture('golden/svi-known-answers.json')

const goldenField = { dividendRho: 'dividend_rho' }

const option = (row) => ({ strike: row.strike, expiryYears: row.expiry_years, type: row.type })
const quoted = (row) => ({ spot: row.spot, rate: row.rate, dividendYield: row.dividend_yield })
const market = (row) => ({ ...quoted(row), vol: row.vol })
/** What a sweep through the row holds fixed. */
const sweepOf = (row) => ({ strike: row.strike, type: row.type, vol: row.vol, rate: row.rate, dividendYield: row.dividend_yield })

/** One golden row reproduced on its own, chosen by label so it reads as itself. */
const namedRow = golden.edge_cases.find((row) => row.label === 'one-day-atm')

const base = { strike: 100, expiryYears: 1, type: 'call' }
const baseMarket = { spot: 100, vol: 0.2, rate: 0.05, dividendYield: 0.02 }

/** The closed form's seven outputs, by the module's own names for them. */
const greekFields = Object.keys(touchstone.priceAndGreeks(base, baseMarket))

/** Worst scaled error of the seven closed-form outputs on one golden row. */
const rowError = (row) => {
  const ours = touchstone.priceAndGreeks(option(row), market(row))
  return Math.max(...greekFields.map((field) => scaledError(ours[field], row[goldenField[field] ?? field])))
}

/** The RNG fixture, in full: uniforms to the bit, normals to `docs/rng.md` §6's 1e-12. */
const rngFixtureWorstNormal = () => {
  let worst = 0
  for (const vector of rng.vectors) {
    assert.deepEqual(Array.from(touchstone.uniforms(vector.seed, rng.count)), vector.uniforms,
      `uniforms, seed ${vector.seed}`)
    const normals = touchstone.normals(vector.seed, rng.count)
    vector.normals.forEach((z, i) => { worst = Math.max(worst, Math.abs(normals[i] - z)) })
  }
  return worst
}

test("the module says which version of the library it is: the project's", () => {
  const project = readFileSync(resolve(root, 'CMakeLists.txt'), 'utf8').match(/project\(touchstone\s+VERSION\s+([0-9.]+)/)
  assert.ok(project, 'CMakeLists.txt states a project version')
  assert.equal(touchstone.version, project[1])
})

test('the RNG fixture: uniforms to the bit, normals to 1e-12', () => {
  const worst = rngFixtureWorstNormal()
  assert.ok(worst <= 1e-12, `worst normal difference ${worst}`)
  console.log(`# rng: ${rng.vectors.length} seeds x ${rng.count}; uniforms exact; worst normal difference ${worst}`)
})

test('one golden price, and its Greeks, to the file\'s own tolerance', () => {
  const error = rowError(namedRow)
  assert.ok(error <= golden.tolerances.edge_cases, `worst scaled error ${error}`)
  console.log(`# golden '${namedRow.label}': price ${touchstone.priceAndGreeks(option(namedRow), market(namedRow)).price}` +
    ` against ${namedRow.price}; worst of seven ${error}`)
})

test('every golden row, to the file\'s own tolerances', () => {
  for (const [block, tolerance] of [['cases', golden.tolerances.cases], ['edge_cases', golden.tolerances.edge_cases]]) {
    let worst = 0
    for (const row of golden[block]) worst = Math.max(worst, rowError(row))
    assert.ok(worst <= tolerance, `${block}: worst scaled error ${worst} against ${tolerance}`)
    console.log(`# golden ${block}: ${golden[block].length} rows, worst scaled error ${worst} (tolerance ${tolerance})`)
  }
})

test('the path fixture, Brownian and GBM, to its own tolerance', () => {
  let worst = 0
  const compare = (ours, reference) => {
    assert.equal(ours.length, reference.length)
    reference.forEach((value, i) => { worst = Math.max(worst, scaledError(ours[i], value)) })
  }
  for (const p of paths.brownian) compare(touchstone.brownianPath(p), p.path)
  for (const p of paths.gbm) compare(touchstone.gbmPath(p), p.path)
  assert.ok(worst <= paths.tolerance.value, `worst ${worst}`)
  console.log(`# paths: ${paths.brownian.length} Brownian, ${paths.gbm.length} GBM; worst scaled difference ${worst}`)
})

test('page 2.11\'s committed trace, iterate by iterate', () => {
  const p = experiment.params
  const committed = experiment.results.solver.base_case
  const target = experiment.results.d9.quotes['price_at_100_vol_0.40']
  const result = touchstone.impliedVol({ strike: p.K, expiryYears: p.T, type: 'call' },
    { spot: p.S0, rate: p.r, dividendYield: p.q }, target, { trace: true })

  assert.equal(result.status, committed.status)
  assert.equal(result.iterations, committed.iterations)
  assert.equal(result.bisections, committed.bisections)
  assert.equal(result.trace.length, committed.trace.length)
  let worst = 0
  committed.trace.forEach((step, i) => {
    const ours = result.trace[i]
    assert.equal(ours.iteration, step.iteration)
    worst = Math.max(worst, Math.abs(ours.vol - step.sigma), scaledError(ours.price, step.price),
      scaledError(ours.priceError, step.price_error))
  })
  assert.ok(worst <= 1e-12, `worst ${worst}`)
  assert.ok(scaledError(result.bounds.lower, committed.lower_bound) <= 1e-12)
  assert.equal(result.bounds.upper, committed.upper_bound)
  console.log(`# 2.11 trace: ${result.trace.length} iterates, worst difference ${worst}`)
})

test('page 2.11\'s refusals come back with their status and no NaN', () => {
  const p = experiment.params
  const contract = { strike: p.K, expiryYears: p.T, type: 'call' }
  const quoted = { spot: p.S0, rate: p.r, dividendYield: p.q }
  for (const [key, committed] of Object.entries(experiment.results.solver.bounds_base_case.refusals)) {
    const result = touchstone.impliedVol(contract, quoted, Number(key.slice('price_'.length)))
    assert.equal(result.status, committed.status, key)
    assert.ok(!Number.isNaN(result.vol) && !Number.isNaN(result.priceResidual) && !Number.isNaN(result.vega), key)
    if (result.status === 'below_lower_bound') assert.equal(result.vol, 0)
    if (result.status === 'above_upper_bound') assert.equal(result.vol, Infinity)
  }
  assert.equal(touchstone.impliedVol(contract, quoted, 10).trace, undefined, 'no trace unless asked')
})

test('no-arbitrage bounds are the price at zero volatility and its limit at infinity', () => {
  const quoted = { spot: baseMarket.spot, rate: baseMarket.rate, dividendYield: baseMarket.dividendYield }
  const bounds = touchstone.noArbitrageBounds(base, quoted)
  assert.equal(bounds.lower, touchstone.priceAndGreeks(base, { ...baseMarket, vol: 0 }).price)
  assert.equal(bounds.upper, baseMarket.spot * Math.exp(-baseMarket.dividendYield * base.expiryYears))
})

test('Monte Carlo: within three standard errors of the closed form, and the same from the same seed', () => {
  const exact = touchstone.priceAndGreeks(base, baseMarket)
  for (const settings of [{}, { scheme: 'euler', steps: 64, paths: 8192, antithetic: true }]) {
    const mc = touchstone.monteCarlo(base, baseMarket, settings)
    assert.ok(Math.abs(mc.price - exact.price) <= 3 * mc.priceStandardError, JSON.stringify(mc))
    assert.ok(Math.abs(mc.delta - exact.delta) <= 3 * mc.deltaStandardError, JSON.stringify(mc))
    assert.deepEqual(touchstone.monteCarlo(base, baseMarket, settings), mc)
  }
  assert.deepEqual(touchstone.monteCarlo(base, baseMarket), touchstone.monteCarlo(base, baseMarket, touchstone.defaults().monteCarlo))
})

test('the grid: European at the closed form, American above it, both at the payoff\'s floor', () => {
  const put = { ...base, type: 'put' }
  const exact = touchstone.priceAndGreeks(put, baseMarket)
  const european = touchstone.crankNicolson(put, baseMarket)
  const american = touchstone.crankNicolson({ ...put, exercise: 'american' }, baseMarket)
  assert.ok(scaledError(european.price, exact.price) <= 1e-4, `${european.price} against ${exact.price}`)
  assert.ok(american.price > european.price)
  assert.ok(american.price >= put.strike - baseMarket.spot)
})

test('the grid\'s surface: every level read, today\'s the price', () => {
  const settings = { spaceIntervals: 128, timeSteps: 40 }
  const surface = touchstone.crankNicolsonSurface(base, baseMarket, settings, { everySteps: 8 })
  const price = touchstone.crankNicolson(base, baseMarket, settings)
  assert.equal(surface.logSpots.length, surface.nodes)
  assert.equal(surface.timesToExpiry.length, surface.levels)
  assert.equal(surface.values.length, surface.levels * surface.nodes)
  assert.equal(surface.levels, 1 + 40 / 8)
  assert.equal(surface.timesToExpiry[0], 0)
  assert.equal(surface.logSpots[surface.result.spotIndex], Math.log(baseMarket.spot))
  assert.equal(surface.values[(surface.levels - 1) * surface.nodes + surface.result.spotIndex], price.price)
  assert.deepEqual(surface.result, price)

  // A stride that does not divide the steps still ends on today.
  const uneven = touchstone.crankNicolsonSurface(base, baseMarket, settings, { everySteps: 7 })
  assert.equal(uneven.levels, 1 + Math.floor(40 / 7) + 1)
  assert.equal(uneven.timesToExpiry[uneven.levels - 1], surface.timesToExpiry[surface.levels - 1])
  assert.equal(uneven.values[(uneven.levels - 1) * uneven.nodes + uneven.result.spotIndex], price.price)
})

test('bump Greeks over each pricer', () => {
  const analytic = touchstone.priceAndGreeks(base, baseMarket)
  const closed = touchstone.bumpGreeks(base, baseMarket)
  for (const field of greekFields) {
    assert.ok(scaledError(closed[field], analytic[field]) <= 1e-6, `${field}: ${closed[field]} against ${analytic[field]}`)
  }
  const grid = touchstone.bumpGreeks(base, baseMarket, {}, { method: 'crankNicolson', settings: { spaceIntervals: 256, timeSteps: 128 } })
  assert.ok(scaledError(grid.delta, analytic.delta) <= 1e-3, `grid delta ${grid.delta}`)
  const americanPut = touchstone.bumpGreeks({ ...base, type: 'put', exercise: 'american' }, baseMarket, {},
    { method: 'crankNicolson', settings: { spaceIntervals: 256, timeSteps: 128 } })
  assert.ok(americanPut.delta < 0 && americanPut.delta > -1, `American put delta ${americanPut.delta}`)
  const paths = touchstone.bumpGreeks(base, baseMarket, { spotRelative: 1e-2 }, { method: 'monteCarlo' })
  assert.ok(Math.abs(paths.delta - analytic.delta) <= 0.05, `Monte Carlo delta ${paths.delta}`)
})

/** A fixture's or a header's snake_case name, as the module's camelCase field. */
const camel = (name) => name.replace(/_(\w)/g, (_, letter) => letter.toUpperCase())

/** A fixture's object with its keys as the module names them, to any depth. */
const camelObject = (value) => Array.isArray(value)
  ? value.map(camelObject)
  : value !== null && typeof value === 'object'
    ? Object.fromEntries(Object.entries(value).map(([key, field]) => [camel(key), camelObject(field)]))
    : value

/**
 * The default member initialisers of a struct in a library header, by the
 * module's name for each field: `{ type, init }`, the header's own text. Read
 * so that the header's numbers are not written here a second time.
 */
const headerDefaults = (header, struct) => {
  const text = readFileSync(resolve(root, 'include/touchstone', header), 'utf8')
  const body = text.match(new RegExp(`struct ${struct} \\{([\\s\\S]*?)\\n\\};`))
  assert.ok(body, `${header} defines struct ${struct}`)
  const fields = {}
  for (const [, type, name, init] of body[1].matchAll(/^\s*([\w:<>]+)\s+(\w+)\{([^}]*)\};/gm)) {
    fields[camel(name)] = { type, init: init.trim() }
  }
  return fields
}

/** A header's default as a value: a number, a named constant of `svi.hpp`, or a list of numbers. */
const headerValue = ({ type, init }) => {
  const number = (text) => {
    const constant = readFileSync(resolve(root, 'include/touchstone/svi.hpp'), 'utf8')
      .match(new RegExp(`constexpr double ${text.trim()} = ([^;]+);`))
    return Number(constant ? constant[1] : text)
  }
  if (type === 'std::vector<double>') return Float64Array.from(init.split(','), number)
  if (type === 'SimplexSearch') {
    const fields = Object.keys(headerDefaults('minimise.hpp', 'SimplexSearch'))
    const values = init.split(',').map(number)
    assert.equal(values.length, fields.length, 'one initialiser for each field of SimplexSearch')
    return Object.fromEntries(fields.map((field, i) => [field, values[i]]))
  }
  return number(init)
}

const fromHeader = (header, struct) =>
  Object.fromEntries(Object.entries(headerDefaults(header, struct)).map(([field, d]) => [field, headerValue(d)]))

test('the library\'s defaults are the module\'s', () => {
  const defaults = touchstone.defaults()
  assert.deepEqual(Object.keys(defaults).sort(),
    ['bumpSizes', 'crankNicolson', 'impliedVol', 'impliedVolNewtonBrent', 'monteCarlo', 'surfaceSampling', 'sviFit', 'sviScan'])
  assert.deepEqual(defaults.sviFit, fromHeader('svi_fit.hpp', 'SviFitSettings'))
  assert.deepEqual(defaults.sviScan, fromHeader('svi.hpp', 'ScanSettings'))
  assert.deepEqual(defaults.surfaceSampling, { everySteps: 1 })
  assert.equal(defaults.impliedVol.initialVol, experiment.params.solver.sigma0)
  assert.equal(defaults.impliedVol.maxIterations, experiment.params.solver.max_iter)
  assert.deepEqual(Object.keys(defaults.impliedVolNewtonBrent).sort(), ['maxIterations', 'maxVol', 'priceTolerance'])
})

// --- What the demos draw from: the payoff, N(x), a sample of paths, the closed
// form at many points, and the second solver ---------------------------------

test('the payoff at many spots, either direction, below zero included', () => {
  assert.deepEqual(Array.from(touchstone.payoff({ strike: 100, type: 'call' }, [80, 100, 120])), [0, 0, 20])
  assert.deepEqual(Array.from(touchstone.payoff({ strike: 100, type: 'put' }, new Float64Array([-5, 80, 120]))), [105, 20, 0])
  assert.ok(touchstone.payoff(base, [1]) instanceof Float64Array)
  assert.equal(touchstone.payoff({ strike: 100, type: 'put' }, []).length, 0)
})

test('N(x) and the density, to the references and tolerances the native suite reads', () => {
  const relative = (actual, reference) => Math.abs(actual - reference) / Math.abs(reference)
  for (const [block, fn] of [['cdf', touchstone.normCdf], ['pdf', touchstone.normPdf]]) {
    assert.ok(normal[block].length > 0)
    for (const { x, value, relative_tolerance: tolerance } of normal[block]) {
      assert.ok(relative(fn(x), value) <= tolerance, `${block}(${x}) = ${fn(x)} against ${value}`)
    }
  }
  assert.ok(Number.isNaN(touchstone.normCdf(NaN)) && Number.isNaN(touchstone.normPdf(NaN)))
})

test('a sample of paths: the fixture\'s samples, and path 0 is gbmPath\'s at the seed', () => {
  let worst = 0
  for (const sample of paths.samples) {
    const { seed, path_count: count, steps, horizon, spot, drift, vol, scheme } = sample
    const flat = touchstone.gbmPaths({ horizon, steps, spot, drift, vol, scheme }, touchstone.normals(seed, count * steps))
    assert.equal(flat.length, count * (steps + 1))
    sample.paths.forEach((reference, p) => {
      reference.forEach((value, k) => { worst = Math.max(worst, scaledError(flat[p * (steps + 1) + k], value)) })
    })
    assert.deepEqual(flat.subarray(0, steps + 1), touchstone.gbmPath({ seed, horizon, steps, spot, drift, vol, scheme }))
  }
  assert.ok(paths.samples.length > 0)
  assert.ok(worst <= paths.tolerance.value, `worst ${worst}`)
  console.log(`# samples: ${paths.samples.length}; worst scaled difference ${worst}`)
})

test('the closed form at many points is priceAndGreeks at each, over the golden file', () => {
  // The file's rows, grouped by what a sweep holds fixed, as the native suite
  // groups them, each point held to the one-point export to the bit.
  const sweeps = new Map()
  for (const row of [...golden.cases, ...golden.edge_cases]) {
    const key = JSON.stringify(sweepOf(row))
    if (!sweeps.has(key)) sweeps.set(key, [])
    sweeps.get(key).push(row)
  }
  let points = 0
  for (const rows of sweeps.values()) {
    const columns = touchstone.priceAndGreeksAt(sweepOf(rows[0]),
      rows.map((row) => row.spot), new Float64Array(rows.map((row) => row.expiry_years)))
    rows.forEach((row, i) => {
      const one = touchstone.priceAndGreeks(option(row), market(row))
      for (const field of greekFields) assert.equal(columns[field][i], one[field], `${row.label ?? ''} ${field}`)
      points++
    })
  }
  assert.equal(points, golden.cases.length + golden.edge_cases.length)
  console.log(`# priceAndGreeksAt: ${sweeps.size} sweeps of ${points} points, each identical to priceAndGreeks`)
})

test('Newton then Brent: the price round trip over the golden file, and Brent alone', () => {
  // tests/test_implied_vol.cpp's exit criterion, through the module: every row
  // with a solution repriced inside 1e-8; the rest refused as a RangeError.
  const repriceError = (row, vol) => scaledError(touchstone.priceAndGreeks(option(row), { ...quoted(row), vol }).price, row.price)
  let worst = 0
  let solved = 0
  let refused = 0
  const methods = { newton: 0, brent: 0, exact: 0 }
  for (const row of [...golden.cases, ...golden.edge_cases]) {
    let found
    try {
      found = touchstone.impliedVolNewtonBrent(option(row), quoted(row), row.price)
    } catch (error) {
      assert.ok(error instanceof RangeError, error.message)
      refused++
      continue
    }
    assert.equal(found.converged, true)
    methods[found.method]++
    solved++
    worst = Math.max(worst, repriceError(row, found.vol))
  }
  assert.ok(solved > 7000 && worst <= 1e-8, `${solved} solved, worst ${worst}`)

  // One Newton step allowed: Brent finishes, inside the same criterion.
  let fellBack = 0
  let rows = 0
  let worstBrent = 0
  for (let i = 0; i < golden.cases.length; i += 7) {
    const row = golden.cases[i]
    let found
    try { found = touchstone.impliedVolNewtonBrent(option(row), quoted(row), row.price, { maxIterations: 1 }) } catch { continue }
    rows++
    if (found.method === 'brent') fellBack++
    worstBrent = Math.max(worstBrent, repriceError(row, found.vol))
  }
  assert.ok(fellBack > rows * 0.9 && worstBrent <= 1e-8, `${fellBack} of ${rows} in Brent, worst ${worstBrent}`)
  console.log(`# impliedVolNewtonBrent: ${solved} rows solved (${refused} refused), worst scaled reprice ${worst};` +
    ` Newton ${methods.newton}, Brent ${methods.brent}, exact ${methods.exact};` +
    ` with one Newton step ${fellBack} of ${rows} in Brent, worst ${worstBrent}`)
})

/** `call()` must throw an instance of `Kind` whose message contains `words`, or is `words` if `whole`. */
const refuses = (call, Kind, words, { whole = false } = {}) =>
  assert.throws(call, (error) => {
    assert.ok(error instanceof Kind, `expected a ${Kind.name}: ${error}`)
    if (whole) assert.equal(error.message, words)
    else assert.ok(error.message.includes(words), `'${error.message}' does not contain '${words}'`)
    return true
  })

// --- The volatility surface: held to the slice file, the record of the native
// library's fit, the market's quotes and prices, and the known answers ---------

/** The slice a row of a fixture is valued on, as the module takes it. */
const sliceOf = ({ a, b, rho, m, sigma, expiry_years: expiryYears }) => ({ a, b, rho, m, sigma, expiryYears })

/** A slice of the slice file by its label, from its first row, which carries its expiry in years. */
const sliceRows = [...sviSlices.cases, ...sviSlices.edge_cases]
const namedSlice = (label) => sliceOf(sliceRows.find((row) => row.label === label))

/** A slice as the known-answers file writes it: five numbers, or a label at its own expiry or another. */
const knownSlice = (j) => j.slice === undefined
  ? sliceOf(j)
  : { ...namedSlice(j.slice), ...(j.expiry_years === undefined ? {} : { expiryYears: j.expiry_years }) }

const sviQuoted = { spot: sviMarket.market.spot, rate: sviMarket.market.rate, dividendYield: sviMarket.market.dividend_yield }

/** Each of the market's expiries: its quotes, and the forward and each `k` through the module. */
const marketExpiries = sviMarket.market.expiry_days.map((days) => {
  const quotes = sviMarket.quotes.filter((quote) => quote.expiry_days === days)
  const expiryYears = quotes[0].expiry_years
  const forward = touchstone.forward(sviQuoted, expiryYears)
  return {
    days, expiryYears, quotes, forward,
    ks: touchstone.logStrikeOverForward(quotes.map((quote) => quote.strike), forward),
    vols: quotes.map((quote) => quote.vol)
  }
})

let marketFitsMemo
/** The module's fit of each expiry at the defaults. */
const marketFits = () => (marketFitsMemo ??= marketExpiries.map((e) => touchstone.sviFit(e.ks, e.vols, e.expiryYears)))
const fittedSurface = () => ({ slices: marketFits().map((found) => found.slice) })

/** A surface as the known-answers file writes it: its `slices`, in order. */
const surfaceOf = (j) => ({ slices: j.slices.map(knownSlice) })

/** A surface of the known-answers file by its label. */
const knownSurface = (label) => {
  const j = sviKnown.surfaces.find((surface) => surface.label === label)
  assert.ok(j, `the known-answers file has a surface '${label}'`)
  return j.fitted ? fittedSurface() : surfaceOf(j)
}

/**
 * A report's stretches against known ones, as many and in order: each end to the
 * known-answer tolerance, scaled, and whether it is the range's end, exactly.
 * Returns the worst difference of the ends.
 */
const knownStretches = (got, expected) => {
  assert.equal(got.length, expected.length)
  let worst = 0
  expected.forEach((stretch, i) => {
    for (const end of ['lower', 'upper']) worst = Math.max(worst, scaledError(got[i][end], stretch[end]))
    assert.equal(got[i].lowerIsRangeEnd, stretch.lower_is_range_end)
    assert.equal(got[i].upperIsRangeEnd, stretch.upper_is_range_end)
  })
  assert.ok(worst <= sviKnown.known_answer_tolerance, `a stretch's end ${worst} from its known answer`)
  return worst
}

test('every volatility in the slice file, through logStrikeOverForward and sviSlice, to the file\'s own tolerance', () => {
  let rows = 0
  for (const block of ['cases', 'edge_cases']) {
    const tolerance = sviSlices.tolerances[block]
    const bySlice = new Map()
    for (const row of sviSlices[block]) {
      const key = JSON.stringify([sliceOf(row), row.forward])
      if (!bySlice.has(key)) bySlice.set(key, [])
      bySlice.get(key).push(row)
    }
    let worst = 0
    for (const group of bySlice.values()) {
      const ks = touchstone.logStrikeOverForward(group.map((row) => row.strike), group[0].forward)
      const { vol } = touchstone.sviSlice(sliceOf(group[0]), ks)
      group.forEach((row, i) => { worst = Math.max(worst, scaledError(vol[i], row.vol)) })
      rows += group.length
    }
    assert.ok(worst <= tolerance, `${block}: worst scaled error ${worst} against ${tolerance}`)
    console.log(`# svi ${block}: ${sviSlices[block].length} rows in ${bySlice.size} calls, worst scaled error ${worst} (tolerance ${tolerance})`)
  }
  assert.equal(rows, sviSlices.counts.total)
})

test('the fit of each of the market\'s expiries: against the native library\'s record, the quotes and QuantLib\'s fit', () => {
  const { fitted_vol: tolerance, quoted_vol: quotedTolerance } = sviRecord.tolerances
  const quantLibTolerance = sviQuantLib.tolerances.fitted_vol
  let worst = 0
  let worstQuoted = 0
  let worstQuantLib = 0
  let worstFive = 0
  let worstReport = 0
  let quotes = 0
  marketExpiries.forEach((e, i) => {
    const found = marketFits()[i]
    const { vol } = touchstone.sviSlice(found.slice, e.ks)
    const recorded = sviRecord.fits.filter((row) => row.expiry_days === e.days)
    const quantLib = sviQuantLib.fits.filter((row) => row.expiry_days === e.days)
    assert.equal(recorded.length, e.quotes.length)
    assert.equal(quantLib.length, e.quotes.length)
    e.quotes.forEach((quote, j) => {
      assert.equal(recorded[j].strike, quote.strike)
      assert.equal(quantLib[j].strike, quote.strike)
      worst = Math.max(worst, Math.abs(vol[j] - recorded[j].vol))
      worstQuoted = Math.max(worstQuoted, Math.abs(vol[j] - quote.vol))
      worstQuantLib = Math.max(worstQuantLib, Math.abs(vol[j] - quantLib[j].vol))
      quotes++
    })
    const slice = sviRecord.slices.find((row) => row.expiry_days === e.days)
    for (const field of ['a', 'b', 'rho', 'm', 'sigma']) worstFive = Math.max(worstFive, scaledError(found.slice[field], slice[field]))
    // The report's two errors are differences of the volatilities held here, so they are held as those are.
    for (const field of ['max_error', 'rms_error']) worstReport = Math.max(worstReport, Math.abs(found.report[camel(field)] - slice[field]))
    assert.deepEqual(found.report.onLimit, camelObject(slice.on_limit), `${e.days}d: the limits the fit sits on`)
    assert.equal(found.slice.expiryYears, e.expiryYears)
  })
  assert.equal(quotes, sviRecord.counts.fits)

  let worstBetween = 0
  for (const point of sviRecord.between) {
    const { vol } = touchstone.sviSurface(fittedSurface(), [point.k], point.expiry_years)
    worstBetween = Math.max(worstBetween, Math.abs(vol[0] - point.vol))
  }
  assert.equal(sviRecord.between.length, sviRecord.counts.between)

  assert.ok(worst <= tolerance, `fitted vol ${worst} from the record's, against ${tolerance}`)
  assert.ok(worstBetween <= tolerance, `vol between expiries ${worstBetween} from the record's, against ${tolerance}`)
  assert.ok(worstReport <= tolerance, `the report's errors ${worstReport} from the record's, against ${tolerance}`)
  assert.ok(worstQuoted <= quotedTolerance, `fitted vol ${worstQuoted} from a quote, against ${quotedTolerance}`)
  assert.ok(worstQuantLib <= quantLibTolerance, `fitted vol ${worstQuantLib} from QuantLib's, against ${quantLibTolerance}`)
  console.log(`# sviFit: ${quotes} quotes; against the record (${sviRecord.compiler}, ${sviRecord.platform}) worst ${worst}` +
    ` and ${worstBetween} at ${sviRecord.between.length} points between expiries, against ${tolerance};` +
    ` against the quotes ${worstQuoted} (${quotedTolerance}); against QuantLib's fit ${worstQuantLib} (${quantLibTolerance});` +
    ` the five numbers, scaled, reported and not held: worst ${worstFive}`)
  console.log(`# sviFit's report: maxError and rmsError against the record's, worst ${worstReport} against ${tolerance};` +
    ` onLimit the record's at each of ${marketExpiries.length} expiries`)
})

test('each of the market\'s quotes, repriced from the module\'s fitted surface', () => {
  const tolerance = sviRecord.tolerances.repriced
  const surface = fittedSurface()
  let worst = 0
  for (const quote of sviMarket.quotes) {
    const price = touchstone.priceFromSurface({ strike: quote.strike, expiryYears: quote.expiry_years, type: quote.type },
      sviQuoted, surface)
    worst = Math.max(worst, Math.abs(price - quote.price))
  }
  assert.ok(worst <= tolerance, `worst ${worst} against ${tolerance}`)
  console.log(`# priceFromSurface: ${sviMarket.quotes.length} quotes, worst difference in price ${worst} against ${tolerance}`)
})

test('the butterfly test\'s known answers, of slices and of a surface between expiries', () => {
  const tolerance = sviKnown.known_answer_tolerance
  const location = sviKnown.location_tolerance
  let worst = 0
  let scans = 0
  const check = (got, known, what) => {
    worst = Math.max(worst, scaledError(got.leastG, known.least_g), knownStretches(got.negativeStretches, known.negative_stretches))
    assert.ok(Math.abs(got.leastGAt - known.least_g_at) <= location, `${what}: least g at ${got.leastGAt}`)
    assert.equal(got.verdict, known.verdict, what)
    scans++
  }
  let worstWing = 0
  for (const known of sviKnown.butterfly_scans) {
    for (const label of known.labels) {
      const got = touchstone.sviButterflyTest(namedSlice(label))
      check(got, known, label)
      for (const side of ['left', 'right']) {
        worstWing = Math.max(worstWing, scaledError(got[`${side}WingSlope`], known[`${side}_wing_slope`]))
        assert.equal(got[`${side}WingTooSteep`], known[`${side}_wing_too_steep`], `${label}: ${side} wing too steep`)
      }
    }
  }
  const between = sviKnown.butterfly_between_expiries
  const surface = knownSurface(between.surface)
  for (const point of between.points) {
    check(touchstone.sviSurfaceButterflyTest(surface, point.expiry_years), point, `${point.expiry_days}d`)
  }
  assert.ok(worst <= tolerance, `worst ${worst} against ${tolerance}`)
  assert.ok(worstWing <= tolerance, `a wing's slope ${worstWing} from its known answer, against ${tolerance}`)
  console.log(`# sviButterflyTest and sviSurfaceButterflyTest: ${scans} scans against the known answers, worst ${worst} against ${tolerance}`)
  console.log(`# sviButterflyTest's wing slopes: ${scans - between.points.length} slices against the known answers, worst ${worstWing} against ${tolerance}`)
})

test('the calendar test\'s known answers, on surfaces that pass and surfaces built to fail', () => {
  const location = sviKnown.location_tolerance
  let worst = 0
  let pairs = 0
  for (const known of sviKnown.calendar_scans) {
    const surface = knownSurface(known.surface)
    const got = touchstone.sviCalendarTest(surface)
    assert.equal(got.pairs.length, known.pairs.length, known.surface)
    known.pairs.forEach((expected, i) => {
      const pair = got.pairs[i]
      const what = `${known.surface}, pair ${i}`
      assert.equal(pair.earlierExpiryYears, surface.slices[i].expiryYears, what)
      assert.equal(pair.laterExpiryYears, surface.slices[i + 1].expiryYears, what)
      const error = scaledError(pair.leastGap, expected.least_gap)
      assert.ok(error <= expected.tolerance, `${what}: least gap ${pair.leastGap} against ${expected.least_gap}`)
      if (expected.tolerance === sviKnown.known_answer_tolerance) worst = Math.max(worst, error)
      assert.ok(Math.abs(pair.leastGapAt - expected.least_gap_at) <= location, `${what}: least gap at ${pair.leastGapAt}`)
      worst = Math.max(worst, knownStretches(pair.negativeStretches, expected.negative_stretches))
      assert.equal(pair.laterLeftWingFlatter, expected.later_left_wing_flatter, what)
      assert.equal(pair.laterRightWingFlatter, expected.later_right_wing_flatter, what)
      // Each slice's wing slopes are its butterfly test's, which the known answers hold.
      for (const [when, slice] of [['earlier', surface.slices[i]], ['later', surface.slices[i + 1]]]) {
        const alone = touchstone.sviButterflyTest(slice)
        assert.equal(pair[`${when}LeftWingSlope`], alone.leftWingSlope, `${what}: the ${when} left wing`)
        assert.equal(pair[`${when}RightWingSlope`], alone.rightWingSlope, `${what}: the ${when} right wing`)
      }
      pairs++
    })
    assert.equal(got.verdict, known.verdict, known.surface)
  }
  console.log(`# sviCalendarTest: ${sviKnown.calendar_scans.length} surfaces, ${pairs} pairs against the known answers,` +
    ` worst ${worst} against ${sviKnown.known_answer_tolerance}`)
})

test('the join\'s known answers, through sviSurface', () => {
  const { join } = sviKnown
  const surface = knownSurface(join.surface)
  let worst = 0
  let worstButterfly = 0
  for (const point of join.points) {
    const columns = touchstone.sviSurface(surface, [point.k], point.expiry_years)
    for (const field of ['total_variance', 'vol', 'slope', 'curvature']) {
      worst = Math.max(worst, scaledError(columns[camel(field)][0], point[field]))
    }
    for (const field of ['g', 'density']) worstButterfly = Math.max(worstButterfly, scaledError(columns[field][0], point[field]))
  }
  assert.ok(worst <= join.tolerance, `worst ${worst} against ${join.tolerance}`)
  assert.ok(worstButterfly <= join.tolerance, `g and the density: worst ${worstButterfly} against ${join.tolerance}`)
  console.log(`# the join: ${join.points.length} points, four numbers each, worst scaled error ${worst} against ${join.tolerance}`)
  console.log(`# the join's g and density: ${join.points.length} points, worst scaled error ${worstButterfly} against ${join.tolerance}`)
})

test('at a slice\'s expiry the surface is the slice, exactly; a surface of one slice is the slice', () => {
  const ks = touchstone.logStrikeOverForward(sviSlices.strikes, 100)
  let slices = 0
  for (const { label } of sviKnown.surfaces) {
    const surface = knownSurface(label)
    for (const slice of surface.slices) {
      assert.deepEqual(touchstone.sviSurface(surface, ks, slice.expiryYears), touchstone.sviSlice(slice, ks), label)
      assert.deepEqual(touchstone.sviSurfaceButterflyTest(surface, slice.expiryYears), touchstone.sviButterflyTest(slice), label)
      slices++
    }
  }

  const one = namedSlice('skew-365d')
  const alone = { slices: [one] }
  assert.deepEqual(touchstone.sviSurface(alone, ks, one.expiryYears), touchstone.sviSlice(one, ks))
  assert.deepEqual(touchstone.sviCalendarTest(alone).pairs, [])
  assert.equal(touchstone.sviCalendarTest(alone).verdict, 'noneFound')
  console.log(`# sviSurface at ${slices} slices' own expiries: each identical to sviSlice of the slice`)
})

test('settings in part, and in whole: the rest are the library\'s defaults', () => {
  const defaults = touchstone.defaults()
  const slice = namedSlice('vogt')
  const coarse = touchstone.sviButterflyTest(slice, { points: 11 })
  assert.deepEqual(coarse.scanned, { ...defaults.sviScan, points: 11 })
  assert.deepEqual(touchstone.sviButterflyTest(slice, defaults.sviScan), touchstone.sviButterflyTest(slice))
  const surface = knownSurface('reference')
  assert.deepEqual(touchstone.sviCalendarTest(surface, { lower: -1 }).scanned, { ...defaults.sviScan, lower: -1 })
  assert.deepEqual(touchstone.sviSurfaceButterflyTest(surface, 1, { upper: 1 }).scanned, { ...defaults.sviScan, upper: 1 })

  const e = marketExpiries[2]
  assert.deepEqual(touchstone.sviFit(e.ks, e.vols, e.expiryYears, defaults.sviFit), marketFits()[2])
  const oneStart = touchstone.sviFit(e.ks, e.vols, e.expiryYears, { startM: [0], startSigma: [0.2] })
  assert.equal(oneStart.report.starts, 1)
  const fewer = touchstone.sviFit(e.ks, e.vols, e.expiryYears, { search: { maxEvaluations: 500, xTolerance: 1e-6 } })
  assert.ok(fewer.report.evaluations < marketFits()[2].report.evaluations, `${fewer.report.evaluations} evaluations`)
  const held = touchstone.sviFit(e.ks, e.vols, e.expiryYears, { maxAbsRho: 0.5 })
  assert.ok(Math.abs(held.slice.rho) <= 0.5 && held.report.onLimit.rho, JSON.stringify(held))
})

test('a result the library will not return is a plain Error with the library\'s reason', () => {
  const plain = (words) => (error) => error.constructor === Error && error.message.includes(words)
  const { cut_short: cut, below_floor: floor } = sviKnown.fit_refusals
  const e = marketExpiries.find((expiry) => expiry.days === cut.market_expiry_days)
  assert.throws(() => touchstone.sviFit(e.ks, e.vols, e.expiryYears, { search: camelObject(cut.search) }), plain(cut.message))
  const ks = floor.quotes.map((quote) => quote.k)
  const vols = floor.quotes.map((quote) => quote.vol)
  for (const minA of floor.min_a) {
    assert.throws(() => touchstone.sviFit(ks, vols, floor.expiry_years, { minA }), plain(floor.message), `a floor of ${minA}`)
  }
  assert.ok(!(new Error() instanceof RangeError))
})

test('the volatility surface\'s refusals: an input as a RangeError, a shape as a TypeError, each whole', () => {
  const slice = namedSlice('skew-365d')
  const surface = knownSurface('reference')
  const e = marketExpiries[0]
  refuses(() => touchstone.sviSlice(slice, [0, NaN, 0.1]), RangeError, 'k must be finite')
  refuses(() => touchstone.sviSlice({ ...slice, sigma: 0 }, []), RangeError, 'sigma must be above zero')
  refuses(() => touchstone.sviSurface(surface, [0], 10), RangeError, 'is outside the surface, whose expiries run from')
  refuses(() => touchstone.sviSurfaceButterflyTest(surface, 0.01), RangeError, 'is outside the surface, whose expiries run from')
  refuses(() => touchstone.logStrikeOverForward([100, -1], 100), RangeError, 'strike must be finite and above zero')
  refuses(() => touchstone.sviFit(e.ks, e.vols.slice(1), e.expiryYears), RangeError, `one vol for each k: ${e.ks.length} ks and ${e.vols.length - 1} vols`)
  refuses(() => touchstone.sviFit(e.ks, e.vols, e.expiryYears, { maxAbsRho: 2 }), RangeError, '')
  refuses(() => touchstone.sviButterflyTest(slice, { points: 1 }), RangeError, 'at least two points')
  refuses(() => touchstone.forward({ ...sviQuoted, rate: Infinity }, 1), RangeError, '')

  refuses(() => touchstone.sviSlice({ a: 0.04, b: 0.1, rho: -0.5, m: 0, expiryYears: 1 }, [0]), TypeError, 'slice.sigma is required')
  refuses(() => touchstone.sviSurface({ slices: slice }, [0], 1), TypeError, 'surface.slices must be an array')
  refuses(() => touchstone.sviCalendarTest({ slices: [slice, { ...slice, rho: 'steep' }] }), TypeError, 'surface.slices[1].rho')
  refuses(() => touchstone.sviFit(e.ks, [0.2, 'x'], 1), TypeError, 'vols[1] must be a number')
  refuses(() => touchstone.sviButterflyTest(slice, { points: '11' }), TypeError, 'settings.points')
  refuses(() => touchstone.sviFit(e.ks, e.vols, e.expiryYears, { startM: 0.5 }), TypeError, 'settings.startM')
  refuses(() => touchstone.priceFromSurface({ ...base, exercise: 'american' }, sviQuoted, surface), TypeError, 'European')

  // A market's volatility is not read where the volatility is the surface's or does not matter.
  assert.equal(touchstone.forward({ ...sviQuoted, vol: 'none' }, 1), touchstone.forward(sviQuoted, 1))
  assert.equal(touchstone.priceFromSurface(base, { ...sviQuoted, vol: NaN }, surface), touchstone.priceFromSurface(base, sviQuoted, surface))
})

test('the numbers in the surface\'s refusals, to their whole text', () => {
  // The module formats a number with another C library than a native build;
  // the text expected is the file's, which the native suite holds too.
  const { outside, not_ascending: notAscending } = sviKnown.refusal_numbers
  const whole = { whole: true }
  for (const j of outside) refuses(() => touchstone.sviSurface(surfaceOf(j), [0], j.expiry_years), RangeError, j.message, whole)
  for (const j of notAscending) refuses(() => touchstone.sviCalendarTest(surfaceOf(j)), RangeError, j.message, whole)
  console.log(`# the surface's refusals: ${outside.length + notAscending.length} texts, each whole`)
})

// --- An array argument costs its own length -----------------------------------

test('a slice of a larger array is handed over as itself, and costs its own length', () => {
  // A demo hands one path's spots to the module as a subarray of a whole
  // sample. The clone that keeps a throwing getter out of the module copies a
  // view's whole buffer, so the view is first given a buffer of its own: what
  // reaches the clone is the slice's bytes and no more.
  const whole = touchstone.gbmPaths({ horizon: 1, steps: 255, spot: 100, drift: 0.05, vol: 0.2, scheme: 'exact' },
    touchstone.normals(1, 255 * 784))
  const third = whole.subarray(2 * 256, 3 * 256)
  const own = Float64Array.from(third)
  const sweep = { strike: 100, type: 'call', vol: 0.2, rate: 0.05, dividendYield: 0 }
  const times = new Float64Array(whole.length).fill(0.5)

  const cloned = []
  const clone = globalThis.structuredClone
  globalThis.structuredClone = (value) => {
    for (const argument of value) if (ArrayBuffer.isView(argument)) cloned.push(argument.buffer.byteLength)
    return clone(value)
  }
  let fromSlice
  try {
    fromSlice = touchstone.priceAndGreeksAt(sweep, third, times.subarray(0, 256))
  } finally {
    globalThis.structuredClone = clone
  }
  assert.deepEqual(cloned, [256 * 8, 256 * 8], 'each slice reached the clone in a buffer of its own length')
  assert.deepEqual(fromSlice, touchstone.priceAndGreeksAt(sweep, own, new Float64Array(256).fill(0.5)))
  assert.deepEqual(touchstone.payoff(base, third), touchstone.payoff(base, own))
  assert.equal(third.length, 256, 'the caller\'s view is untouched')

  // The same for the surface's arrays of k and of quotes.
  const ks = touchstone.logStrikeOverForward(new Float64Array(sviSlices.strikes), 100)
  const middle = ks.subarray(10, 30)
  const slice = namedSlice('skew-365d')
  assert.deepEqual(touchstone.sviSlice(slice, middle), touchstone.sviSlice(slice, Float64Array.from(middle)))
  const e = marketExpiries[1]
  const widerKs = new Float64Array([NaN, ...e.ks, NaN])
  const widerVols = new Float64Array([NaN, ...e.vols, NaN])
  assert.deepEqual(touchstone.sviFit(widerKs.subarray(1, 1 + e.ks.length), widerVols.subarray(1, 1 + e.vols.length), e.expiryYears),
    marketFits()[1])
})

test('a getter on an array argument still throws before the module is entered', () => {
  const sentinel = new SyntaxError('from the getter')
  const view = new Float64Array(1024).subarray(10, 20)
  Object.defineProperty(view, 'byteLength', { get () { throw sentinel } })
  assert.throws(() => touchstone.payoff(base, view), (error) => error === sentinel)
  const proxied = new Proxy([1, 2, 3], { get () { throw sentinel } })
  assert.throws(() => touchstone.payoff(base, proxied), (error) => error === sentinel || error instanceof DOMException)
  assert.deepEqual(Array.from(touchstone.payoff(base, [90, 110])), [0, 10])
})

// --- Refusals ---------------------------------------------------------------

test('an input the library rejects is a RangeError with the library\'s reason', () => {
  refuses(() => touchstone.priceAndGreeks({ ...base, strike: -1 }, baseMarket), RangeError, 'strike')
  refuses(() => touchstone.priceAndGreeks(base, { ...baseMarket, vol: NaN }), RangeError, 'vol')
  refuses(() => touchstone.priceAndGreeks(base, { ...baseMarket, rate: Infinity }), RangeError, '')
  refuses(() => touchstone.impliedVol(base, baseMarket, NaN), RangeError, '')
  refuses(() => touchstone.monteCarlo(base, baseMarket, { paths: 0 }), RangeError, '')
  refuses(() => touchstone.crankNicolson(base, { ...baseMarket, spot: 0 }), RangeError, '')
  refuses(() => touchstone.crankNicolsonSurface(base, baseMarket, {}, { everySteps: 0 }), RangeError, 'every_steps')
  refuses(() => touchstone.gbmPath({ seed: 1, steps: 0, horizon: 1, spot: 1, drift: 0, vol: 0.2, scheme: 'exact' }), RangeError, '')
  refuses(() => touchstone.uniforms(-1, 3), RangeError, 'seed')
  refuses(() => touchstone.uniforms(1.5, 3), RangeError, 'seed')
  refuses(() => touchstone.normals(1, 2 ** 32), RangeError, 'n')

  const sweep = { strike: 100, type: 'call', vol: 0.2, rate: 0.05, dividendYield: 0.02 }
  refuses(() => touchstone.priceAndGreeksAt(sweep, [90, 100, -1], [1, 1, 1]), RangeError, 'at point 2 ')
  refuses(() => touchstone.priceAndGreeksAt(sweep, [90, 100], [1]), RangeError, 'one time to expiry for each spot')
  refuses(() => touchstone.priceAndGreeksAt({ ...sweep, vol: -0.2 }, [90], [1]), RangeError, 'vol')
  const spec = { horizon: 1, steps: 4, spot: 100, drift: 0.05, vol: 0.2, scheme: 'exact' }
  refuses(() => touchstone.gbmPaths(spec, touchstone.normals(1, 7)), RangeError, 'whole number of runs')
  refuses(() => touchstone.gbmPaths({ ...spec, steps: 0 }, []), RangeError, 'at least one step')
  refuses(() => touchstone.gbmPaths({ ...spec, vol: 0 }, [0, 0, Infinity, 0]), RangeError, 'finite')
  refuses(() => touchstone.impliedVolNewtonBrent(base, baseMarket, 1000), RangeError, 'no finite volatility')
  refuses(() => touchstone.impliedVolNewtonBrent(base, baseMarket, NaN), RangeError, '')

  // No points, no normals: an empty result rather than a refusal.
  assert.deepEqual(touchstone.priceAndGreeksAt(sweep, [], []).price, new Float64Array(0))
  assert.equal(touchstone.gbmPaths(spec, []).length, 0)
})

test('an argument of the wrong shape is a TypeError naming the field', () => {
  refuses(() => touchstone.priceAndGreeks(null, baseMarket), TypeError, 'option must be an object')
  refuses(() => touchstone.priceAndGreeks({ ...base, type: 'straddle' }, baseMarket), TypeError, 'option.type')
  refuses(() => touchstone.priceAndGreeks(base, { ...baseMarket, vol: '0.2' }), TypeError, 'market.vol')
  refuses(() => touchstone.priceAndGreeks({ strike: 100, type: 'call' }, baseMarket), TypeError, 'option.expiryYears is required')
  refuses(() => touchstone.monteCarlo({ ...base, exercise: 'american' }, baseMarket), TypeError, 'European')
  refuses(() => touchstone.bumpGreeks(base, baseMarket, {}, { method: 'lattice' }), TypeError, 'pricer.method')

  refuses(() => touchstone.payoff(base, [1, '2']), TypeError, 'spots[1] must be a number')
  refuses(() => touchstone.payoff(base, [1, , 3]), TypeError, 'spots[1] must be a number')
  refuses(() => touchstone.payoff(base, [1, 2n]), TypeError, 'spots[1] must be a number')
  refuses(() => touchstone.payoff(base, new Float32Array(2)), TypeError, 'spots must be a Float64Array or an array of numbers')
  refuses(() => touchstone.payoff(base, 100), TypeError, 'spots must be')
  refuses(() => touchstone.payoff({ strike: 100 }, [1]), TypeError, 'option.type is required')
  refuses(() => touchstone.normCdf('1'), TypeError, 'x must be a number')
  const spec = { horizon: 1, steps: 4, spot: 100, drift: 0.05, vol: 0.2, scheme: 'exact' }
  refuses(() => touchstone.gbmPaths({ ...spec, seed: 1 }, touchstone.normals(1, 4)), TypeError, 'normals(seed')
  refuses(() => touchstone.gbmPaths({ ...spec, scheme: 'milstein' }, touchstone.normals(1, 4)), TypeError, 'spec.scheme')
  refuses(() => touchstone.priceAndGreeksAt({ strike: 100, type: 'call', vol: 0.2, rate: 0.05, dividendYield: 0, exercise: 'american' },
    [100], [1]), TypeError, 'European')
  refuses(() => touchstone.priceAndGreeksAt({ strike: 100, type: 'call', vol: 0.2, rate: 0.05 }, [100], [1]), TypeError,
    'sweep.dividendYield is required')
  refuses(() => touchstone.impliedVolNewtonBrent({ ...base, exercise: 'american' }, baseMarket, 10), TypeError, 'European')
})

test('a thrown getter on an argument reaches the caller as itself', () => {
  const sentinel = new SyntaxError('from the getter')
  const hostile = { get strike () { throw sentinel }, expiryYears: 1, type: 'call' }
  assert.throws(() => touchstone.priceAndGreeks(hostile, baseMarket), (error) => error === sentinel)
  const slice = namedSlice('skew-365d')
  const hostileSlice = { ...slice, get rho () { throw sentinel } }
  assert.throws(() => touchstone.sviSlice(hostileSlice, [0]), (error) => error === sentinel)
  assert.throws(() => touchstone.sviCalendarTest({ get slices () { throw sentinel } }), (error) => error === sentinel)
  assert.throws(() => touchstone.sviSurface({ slices: [slice, hostileSlice] }, [0], 1), (error) => error === sentinel)
  assert.throws(() => touchstone.sviFit([0], [0.2], 1, { get search () { throw sentinel } }), (error) => error === sentinel)
})

test('the module survives a hundred thousand refusals of each kind, and then still agrees with the fixtures', () => {
  const before = touchstone.priceAndGreeks(option(namedRow), market(namedRow))
  const cut = marketExpiries.find((expiry) => expiry.days === sviKnown.fit_refusals.cut_short.market_expiry_days)
  const kinds = [
    () => touchstone.priceAndGreeks({ ...base, strike: -1 }, baseMarket),
    () => touchstone.priceAndGreeks({ ...base, type: 'straddle' }, baseMarket),
    () => touchstone.priceAndGreeks({ get strike () { throw new Error('getter') }, expiryYears: 1, type: 'call' }, baseMarket),
    () => touchstone.payoff(base, [100, 'one hundred']),
    () => touchstone.priceAndGreeksAt({ strike: 100, type: 'call', vol: 0.2, rate: 0.05, dividendYield: 0 }, [100, -1], [1, 1]),
    () => touchstone.sviFit(cut.ks, cut.vols, cut.expiryYears, { search: camelObject(sviKnown.fit_refusals.cut_short.search) }),
  ]
  const rounds = 100_000
  for (const kind of kinds) {
    let refused = 0
    for (let i = 0; i < rounds; i++) {
      try { kind() } catch { refused++ }
    }
    assert.equal(refused, rounds)
  }
  assert.deepEqual(touchstone.priceAndGreeks(option(namedRow), market(namedRow)), before)
  assert.ok(rngFixtureWorstNormal() <= 1e-12)
  assert.deepEqual(touchstone.sviFit(cut.ks, cut.vols, cut.expiryYears), marketFits()[marketExpiries.indexOf(cut)])
  // The largest single allocation in the smoke test, after all of that.
  const surface = touchstone.crankNicolsonSurface(base, baseMarket)
  assert.equal(surface.values.length, surface.levels * surface.nodes)
  console.log(`# survived ${kinds.length} x ${rounds} refusals; the named golden row and the RNG fixture unchanged;` +
    ` then a ${surface.levels} x ${surface.nodes} surface`)
})
