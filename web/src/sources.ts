// Where samples come from. Every source delivers blocks of numbers at a known rate.
import { SIMULATOR_RATE, type Engine, type Settings } from './engine'
import { SerialParser } from './serial'

export const SOURCES = ['simulator', 'microphone', 'motion', 'serial', 'recording'] as const
export type SourceKind = (typeof SOURCES)[number]

export interface Context {
  engine: Engine
  wear: () => number
  file: () => File | undefined
}

export interface Listener {
  onSamples: (samples: Float32Array) => void
  onRate: (rate: number) => void
  onEnd: (error?: unknown) => void
}

export type Stop = () => void
type Start = (listener: Listener, context: Context) => Promise<Stop>

/** An expected problem the page can explain in the visitor's language. */
export class SourceError extends Error {
  readonly reason: 'unsupported' | 'denied' | 'noFile' | 'noData'

  constructor(reason: SourceError['reason']) {
    super(reason)
    this.reason = reason
  }
}

export const SETTINGS: Record<SourceKind, Settings> = {
  simulator: { frame: 2048, averages: 4, baseline: 16 },
  microphone: { frame: 4096, averages: 8, baseline: 24 },
  // Phones report motion about 60 times a second, so frames must be short.
  motion: { frame: 128, averages: 2, baseline: 10 },
  serial: { frame: 512, averages: 2, baseline: 12 },
  recording: { frame: 4096, averages: 4, baseline: 16 },
}

export function isSupported(kind: SourceKind): boolean {
  if (kind === 'microphone') return Boolean(navigator.mediaDevices?.getUserMedia)
  if (kind === 'motion') return 'DeviceMotionEvent' in window && matchMedia('(pointer: coarse)').matches
  if (kind === 'serial') return 'serial' in navigator
  return true
}

const simulator: Start = async ({ onSamples, onRate }, { engine, wear }) => {
  onRate(SIMULATOR_RATE)
  const timer = setInterval(() => onSamples(engine.simulate(SIMULATOR_RATE / 10, wear())), 100)
  return () => clearInterval(timer)
}

const microphone: Start = async ({ onSamples, onRate, onEnd }) => {
  const stream = await navigator.mediaDevices.getUserMedia({
    // Call processing would hide exactly what we measure: level changes and noise.
    audio: { echoCancellation: false, noiseSuppression: false, autoGainControl: false },
  }).catch((error: unknown) => {
    throw error instanceof DOMException && error.name === 'NotAllowedError' ? new SourceError('denied') : error
  })
  const audio = new AudioContext()
  const stop = () => {
    for (const track of stream.getTracks()) track.stop()
    void audio.close()
  }
  try {
    await audio.audioWorklet.addModule(`${import.meta.env.BASE_URL}capture.js`)
    await audio.resume()
  } catch (error) {
    stop()
    throw error
  }
  onRate(audio.sampleRate)
  const capture = new AudioWorkletNode(audio, 'capture', { numberOfOutputs: 0 })
  capture.port.onmessage = (event: MessageEvent<Float32Array>) => onSamples(event.data)
  audio.createMediaStreamSource(stream).connect(capture)
  stream.getAudioTracks()[0].addEventListener('ended', () => onEnd())
  return stop
}

const MOTION_TIMEOUT = 2000

const motion: Start = async ({ onSamples, onRate, onEnd }) => {
  // iOS asks for permission, other systems do not have this method.
  const type = DeviceMotionEvent as unknown as { requestPermission?: () => Promise<string> }
  if (type.requestPermission && (await type.requestPermission()) !== 'granted') throw new SourceError('denied')
  onRate(60) // refined below from the real timestamps
  let count = 0
  let first = 0
  const handle = ({ accelerationIncludingGravity: a, timeStamp }: DeviceMotionEvent) => {
    if (a?.x == null || a.y == null || a.z == null) return
    if (count === 0) first = timeStamp
    else if (count % 60 === 0) onRate((count * 1000) / (timeStamp - first))
    count += 1
    // The length of the vector does not depend on how the phone lies.
    onSamples(Float32Array.of(Math.hypot(a.x, a.y, a.z)))
  }
  window.addEventListener('devicemotion', handle)
  const timer = setTimeout(() => {
    if (count === 0) onEnd(new SourceError('noData'))
  }, MOTION_TIMEOUT)
  return () => {
    clearTimeout(timer)
    window.removeEventListener('devicemotion', handle)
  }
}

// TypeScript has no Web Serial types yet.
interface SerialPort {
  readable: ReadableStream<Uint8Array> | null
  open(options: { baudRate: number }): Promise<void>
  close(): Promise<void>
}

const serial: Start = async ({ onSamples, onRate, onEnd }) => {
  const api = (navigator as unknown as { serial: { requestPort(): Promise<SerialPort> } }).serial
  const port = await api.requestPort().catch(() => {
    throw new SourceError('denied')
  })
  await port.open({ baudRate: 115_200 })
  if (!port.readable) throw new SourceError('noData')
  const reader = port.readable.getReader()
  const decoder = new TextDecoder()
  const parser = new SerialParser()
  onRate(500)
  const read = async () => {
    try {
      for (;;) {
        const { value, done } = await reader.read()
        if (done) break
        const { values, rate } = parser.push(decoder.decode(value, { stream: true }))
        if (rate) onRate(rate)
        if (values.length) onSamples(Float32Array.from(values))
      }
      onEnd()
    } catch (error) {
      onEnd(error)
    } finally {
      reader.releaseLock()
      await port.close().catch(() => undefined)
    }
  }
  void read()
  return () => void reader.cancel().catch(() => undefined)
}

const recording: Start = async ({ onSamples, onRate, onEnd }, { file }) => {
  const selected = file()
  if (!selected) throw new SourceError('noFile')
  const audio = new AudioContext()
  let sound: AudioBuffer
  try {
    sound = await audio.decodeAudioData(await selected.arrayBuffer())
  } catch {
    throw new SourceError('noData')
  } finally {
    void audio.close()
  }
  onRate(sound.sampleRate)
  const samples = sound.getChannelData(0)
  const block = Math.round(sound.sampleRate / 2) // ten times faster than real time
  let position = 0
  const timer = setInterval(() => {
    if (position >= samples.length) {
      clearInterval(timer)
      onEnd()
      return
    }
    onSamples(samples.slice(position, position + block))
    position += block
  }, 50)
  return () => clearInterval(timer)
}

const STARTERS: Record<SourceKind, Start> = { simulator, microphone, motion, serial, recording }

export function startSource(kind: SourceKind, listener: Listener, context: Context): Promise<Stop> {
  if (!isSupported(kind)) return Promise.reject(new SourceError('unsupported'))
  return STARTERS[kind](listener, context)
}
