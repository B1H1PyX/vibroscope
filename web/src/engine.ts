// The C++ monitor compiled to WebAssembly (see wasm/api.cpp).

export interface Settings {
  /** Samples per spectrum, a power of two. */
  frame: number
  /** Spectra averaged into one reading. */
  averages: number
  /** Readings that describe the healthy state. */
  baseline: number
}

export type Status = 'learning' | 'normal' | 'changed'

export interface Reading {
  u: number
  ratio: number
  threshold: number
  deviation: number
  progress: number
  status: Status
  /** Amplitude of harmonics 0..frame/2. */
  spectrum: Float32Array
}

interface Exports {
  memory: WebAssembly.Memory
  _initialize(): void
  samples(): number
  capacity(): number
  reading(): number
  spectrum(): number
  start(frame: number, averages: number, baseline: number): number
  relearn(): void
  simulate(count: number, wear: number): void
  push(count: number): number
}

const STATUSES: Status[] = ['learning', 'normal', 'changed']
export const SIMULATOR_RATE = 8000
/** Standard deviations that still count as normal, as in MonitorConfig. */
export const TOLERANCE = 4

export class Engine {
  private readonly wasm: Exports
  private frame = 0

  private constructor(wasm: Exports) {
    this.wasm = wasm
  }

  static async load(module: BufferSource): Promise<Engine> {
    // The C++ library links stdio for its abort message; the page gives it nowhere to write.
    const denied = () => 8
    const wasi = { fd_close: denied, fd_seek: denied, fd_write: denied }
    const { instance } = await WebAssembly.instantiate(module, { wasi_snapshot_preview1: wasi })
    const wasm = instance.exports as unknown as Exports
    wasm._initialize()
    return new Engine(wasm)
  }

  start({ frame, averages, baseline }: Settings): void {
    if (!this.wasm.start(frame, averages, baseline)) throw new Error('Invalid monitor settings')
    this.frame = frame
  }

  relearn(): void {
    this.wasm.relearn()
  }

  simulate(count: number, wear: number): Float32Array {
    this.wasm.simulate(count, wear)
    return this.input(count).slice()
  }

  /** Feeds samples and calls `onReading` for every finished reading. */
  push(samples: Float32Array, onReading: (reading: Reading) => void): void {
    // Half a frame completes at most one spectrum, so no reading is skipped.
    const step = Math.min(this.wasm.capacity(), this.frame / 2)
    for (let from = 0; from < samples.length; from += step) {
      const part = samples.subarray(from, from + step)
      this.input(part.length).set(part)
      if (this.wasm.push(part.length)) onReading(this.read())
    }
  }

  private input(count: number): Float32Array {
    // Memory may grow and detach old views, so make a new one each time.
    return new Float32Array(this.wasm.memory.buffer, this.wasm.samples(), count)
  }

  private read(): Reading {
    const { buffer } = this.wasm.memory
    const [u, ratio, threshold, deviation, progress, status] = new Float64Array(buffer, this.wasm.reading(), 6)
    return {
      u, ratio, threshold, deviation, progress,
      status: STATUSES[status],
      spectrum: new Float32Array(buffer, this.wasm.spectrum(), this.frame / 2 + 1).slice(),
    }
  }
}
