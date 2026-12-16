// Two small canvas charts. Colours come from the CSS variables, so both themes work.
import { TOLERANCE, type Reading } from './engine'

const PAD = { left: 46, right: 12, top: 10, bottom: 26 }
// Level of the spectrum in decibels around the threshold.
const DB_RANGE = [-20, 60] as const

interface Plot {
  ctx: CanvasRenderingContext2D
  width: number
  height: number
  colour: (name: string) => string
}

function prepare(canvas: HTMLCanvasElement): Plot {
  const ratio = window.devicePixelRatio || 1
  const { clientWidth: width, clientHeight: height } = canvas
  if (canvas.width !== Math.round(width * ratio) || canvas.height !== Math.round(height * ratio)) {
    canvas.width = Math.round(width * ratio)
    canvas.height = Math.round(height * ratio)
  }
  const ctx = canvas.getContext('2d')!
  ctx.setTransform(ratio, 0, 0, ratio, 0, 0)
  ctx.clearRect(0, 0, width, height)
  ctx.font = '12px system-ui, sans-serif'
  const style = getComputedStyle(canvas)
  return { ctx, width, height, colour: (name) => style.getPropertyValue(name) }
}

export const level = (amplitude: number, threshold: number): number => 20 * Math.log10(Math.max(amplitude, 1e-12) / threshold)

/** Round tick step giving at most `count` ticks. */
export function tickStep(span: number, count: number): number {
  const power = 10 ** Math.floor(Math.log10(span / count))
  return [1, 2, 5, 10].map((factor) => factor * power).find((step) => span / step <= count) ?? 10 * power
}

function yAxis({ ctx, width, height, colour }: Plot, low: number, high: number, count: number): (value: number) => number {
  const y = (value: number) => height - PAD.bottom - ((value - low) / (high - low)) * (height - PAD.top - PAD.bottom)
  const step = tickStep(high - low, count)
  ctx.textAlign = 'right'
  ctx.textBaseline = 'middle'
  for (let tick = Math.ceil(low / step) * step; tick <= high + step / 1e6; tick += step) {
    ctx.strokeStyle = colour('--grid')
    ctx.lineWidth = 1
    ctx.beginPath()
    ctx.moveTo(PAD.left, y(tick))
    ctx.lineTo(width - PAD.right, y(tick))
    ctx.stroke()
    ctx.fillStyle = colour('--muted')
    ctx.fillText(String(Number(tick.toFixed(6))), PAD.left - 8, y(tick))
  }
  return y
}

/** Index of the item under the pointer. */
export function indexAt(canvas: HTMLCanvasElement, clientX: number, count: number): number | null {
  const box = canvas.getBoundingClientRect()
  const share = (clientX - box.left - PAD.left) / (box.width - PAD.left - PAD.right)
  return share < 0 || share > 1 || count === 0 ? null : Math.round(share * (count - 1))
}

function cursor({ ctx, height, colour }: Plot, x: number): void {
  ctx.strokeStyle = colour('--muted')
  ctx.lineWidth = 1
  ctx.beginPath()
  ctx.moveTo(x, PAD.top)
  ctx.lineTo(x, height - PAD.bottom)
  ctx.stroke()
}

export function drawSpectrum(canvas: HTMLCanvasElement, reading: Reading | undefined, rate: number, hover: number | null): void {
  const plot = prepare(canvas)
  const { ctx, width, height, colour } = plot
  const [low, high] = DB_RANGE
  const y = yAxis(plot, low, high, 5)
  const inner = width - PAD.left - PAD.right
  const step = tickStep(rate / 2, 6)
  ctx.textAlign = 'center'
  ctx.textBaseline = 'alphabetic'
  ctx.fillStyle = colour('--muted')
  for (let tick = 0; tick <= rate / 2; tick += step) {
    ctx.fillText(tick >= 1000 ? `${Number((tick / 1000).toFixed(1))}k` : String(Number(tick.toFixed(1))), PAD.left + (tick / (rate / 2)) * inner, height - 8)
  }
  if (!reading) return
  const { spectrum, threshold } = reading
  const x = (index: number) => PAD.left + (index / (spectrum.length - 1)) * inner
  const clamp = (value: number) => Math.min(high, Math.max(low, value))
  ctx.strokeStyle = colour('--accent')
  ctx.lineWidth = 1.5
  ctx.beginPath()
  spectrum.forEach((value, index) => ctx.lineTo(x(index), y(clamp(level(value, threshold)))))
  ctx.stroke()
  ctx.strokeStyle = colour('--warn')
  ctx.setLineDash([5, 4])
  ctx.beginPath()
  ctx.moveTo(PAD.left, y(0))
  ctx.lineTo(width - PAD.right, y(0))
  ctx.stroke()
  ctx.setLineDash([])
  if (hover !== null && hover < spectrum.length) cursor(plot, x(hover))
}

export function drawTrend(canvas: HTMLCanvasElement, readings: Reading[], capacity: number, hover: number | null): void {
  const plot = prepare(canvas)
  const { ctx, width, colour } = plot
  const high = Math.max(TOLERANCE * 2, ...readings.map((reading) => reading.deviation * 1.1))
  const y = yAxis(plot, 0, high, 5)
  const inner = width - PAD.left - PAD.right
  const x = (index: number) => PAD.left + (index / (capacity - 1)) * inner
  ctx.fillStyle = colour('--band')
  ctx.fillRect(PAD.left, y(TOLERANCE), inner, y(0) - y(TOLERANCE))
  ctx.lineWidth = 2
  ctx.strokeStyle = colour('--accent')
  ctx.beginPath()
  readings.forEach((reading, index) => {
    if (reading.status !== 'learning') ctx.lineTo(x(index), y(reading.deviation))
  })
  ctx.stroke()
  ctx.fillStyle = colour('--alarm')
  readings.forEach((reading, index) => {
    if (reading.status !== 'changed') return
    ctx.beginPath()
    ctx.arc(x(index), y(reading.deviation), 3.5, 0, 2 * Math.PI)
    ctx.fill()
  })
  if (hover !== null && hover < readings.length) cursor(plot, x(hover))
}
