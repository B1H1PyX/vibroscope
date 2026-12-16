import { readFileSync } from 'node:fs'
import { beforeAll, describe, expect, it } from 'vitest'
import { Engine, SIMULATOR_RATE, type Reading } from './engine'
import { SETTINGS, SOURCES } from './sources'

let module: Buffer<ArrayBuffer>
beforeAll(() => {
  module = readFileSync('public/vibroscope.wasm')
})

function listen(engine: Engine, seconds: number, wear: number): Reading[] {
  const readings: Reading[] = []
  for (let part = 0; part < seconds * 10; part += 1) {
    engine.push(engine.simulate(SIMULATOR_RATE / 10, wear), (reading) => readings.push(reading))
  }
  return readings
}

describe('Engine', () => {
  it('learns the healthy gearbox, notices wear and recovers', async () => {
    const engine = await Engine.load(module)
    engine.start(SETTINGS.simulator)
    const healthy = listen(engine, 30, 0)
    expect(healthy[0]).toMatchObject({ status: 'learning', deviation: 0 })
    expect(healthy.at(-1)?.status).toBe('normal')
    expect(healthy.some((reading) => reading.status === 'changed')).toBe(false)
    expect(listen(engine, 5, 0.3).at(-1)?.status).toBe('changed')
    expect(listen(engine, 5, 0).at(-1)?.status).toBe('normal')
  })

  it('shows the gearbox shaft as the loudest tone', async () => {
    const engine = await Engine.load(module)
    engine.start(SETTINGS.simulator)
    const { spectrum } = listen(engine, 2, 0)[0]
    const peak = spectrum.indexOf(Math.max(...spectrum))
    expect(Math.abs((peak * SIMULATOR_RATE) / 2048 - 25)).toBeLessThan(4)
  })

  it('reports every reading of a long block', async () => {
    const engine = await Engine.load(module)
    engine.start({ frame: 64, averages: 1, baseline: 5 })
    let count = 0
    engine.push(new Float32Array(64 * 100).map((_, index) => Math.sin(index)), () => (count += 1))
    expect(count).toBe(199)
  })

  it('accepts the settings of every source and rejects bad ones', async () => {
    const engine = await Engine.load(module)
    for (const source of SOURCES) expect(() => engine.start(SETTINGS[source])).not.toThrow()
    expect(() => engine.start({ frame: 1000, averages: 1, baseline: 5 })).toThrow('Invalid')
  })
})
