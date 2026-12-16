import './styles.css'
import { drawSpectrum, drawTrend, indexAt, level } from './charts'
import { Engine, SIMULATOR_RATE, type Reading } from './engine'
import { STRINGS, detectLang, type Lang } from './i18n'
import { SETTINGS, SOURCES, SourceError, isSupported, startSource, type SourceKind, type Stop } from './sources'

const HISTORY = 240

const element = <T extends HTMLElement>(id: string) => document.getElementById(id) as T
const text = (id: string, value: string) => {
  element(id).textContent = value
}

let lang: Lang = detectLang(location.search, localStorage.getItem('lang'), navigator.language)
let kind: SourceKind = 'simulator'
let engine: Engine | null = null
let stop: Stop | null = null
let starting = false
let ended = false
let rate = SIMULATOR_RATE
let problem: unknown = null
let history: Reading[] = []
const hover: { trend: number | null; spectrum: number | null } = { trend: null, spectrum: null }

const t = () => STRINGS[lang]
const format = (value: number, digits: number) =>
  value.toLocaleString(lang === 'uk' ? 'uk-UA' : 'en-US', { maximumFractionDigits: digits, minimumFractionDigits: digits })
const frequency = (hz: number) => (hz >= 1000 ? `${format(hz / 1000, 2)} ${t().khz}` : `${format(hz, 1)} ${t().hz}`)

function renderSources(): void {
  element('sources').replaceChildren(...SOURCES.map((source) => {
    const button = document.createElement('button')
    const supported = isSupported(source)
    button.type = 'button'
    button.textContent = t().sources[source].name
    button.disabled = !supported
    button.setAttribute('aria-pressed', String(source === kind))
    if (!supported) {
      const note = document.createElement('small')
      note.textContent = t().unsupported
      button.append(note)
    }
    button.addEventListener('click', () => select(source))
    return button
  }))
  text('hint', t().sources[kind].hint)
  element('wear-box').hidden = kind !== 'simulator'
  element('file-box').hidden = kind !== 'recording'
}

function renderTexts(): void {
  document.documentElement.lang = lang
  document.title = t().title
  for (const node of document.querySelectorAll<HTMLElement>('[data-t]')) {
    node.textContent = t()[node.dataset.t as 'tagline']
  }
  text('lang', t().switchLang)
  element('trend').setAttribute('aria-label', t().trend)
  element('spectrum').setAttribute('aria-label', t().spectrum)
  renderSources()
  render()
}

function message(error: unknown): string {
  if (error instanceof SourceError) return t().errors[error.reason]
  return t().failure(error instanceof Error ? error.message : String(error))
}

function render(): void {
  const last = history.at(-1)
  const running = stop !== null
  const busy = running || starting
  const judged = last && last.status !== 'learning'
  // Progress above zero means the noise is measured and the healthy state is being learned.
  const state = judged ? last.status : !busy ? 'idle' : last?.progress ? 'learning' : 'waiting'
  element('status').dataset.state = state
  text('verdict', t()[state])
  text('detail', !ended ? t()[`${state}Detail`] : judged ? t().ended : t().tooShort)
  const progress = element<HTMLProgressElement>('progress')
  progress.hidden = state !== 'learning'
  progress.value = last?.progress ?? 0
  const button = element<HTMLButtonElement>('start')
  button.textContent = running ? t().stop : t().start
  button.disabled = starting || !engine
  element<HTMLButtonElement>('relearn').disabled = !running || !last
  element('error').hidden = problem === null
  text('error', problem === null ? '' : message(problem))

  text('u', last?.progress ? format(last.u, 2) : '-')
  text('nu', last?.progress ? format(last.ratio, 1) : '-')
  text('deviation', judged ? `${format(last.deviation, 1)} σ` : '-')
  const peak = last ? last.spectrum.reduce((best, value, index, all) => (value > all[best] ? index : best), 1) : 0
  const step = last ? rate / 2 / (last.spectrum.length - 1) : 0
  text('peak', last && last.spectrum[peak] > last.threshold ? frequency(peak * step) : '-')
  drawCharts()
}

function drawCharts(): void {
  const last = history.at(-1)
  drawTrend(element<HTMLCanvasElement>('trend'), history, HISTORY, hover.trend)
  drawSpectrum(element<HTMLCanvasElement>('spectrum'), last, rate, hover.spectrum)
  const point = hover.trend === null ? undefined : history[hover.trend]
  text('trend-read', point ? t().point(format(point.deviation, 1), t()[point.status].toLowerCase()) : t().trendHint)
  if (last && hover.spectrum !== null) {
    const hz = (hover.spectrum * rate) / 2 / (last.spectrum.length - 1)
    text('spectrum-read', `${frequency(hz)}: ${format(level(last.spectrum[hover.spectrum], last.threshold), 1)} ${t().db}`)
  } else {
    text('spectrum-read', t().spectrumHint)
  }
}

function halt(error: unknown = null): void {
  stop?.()
  stop = null
  problem = error
  render()
}

function select(next: SourceKind): void {
  if (next === kind || starting) return
  history = []
  ended = false
  kind = next
  halt()
  renderSources()
}

async function begin(): Promise<void> {
  if (!engine || starting) return
  starting = true
  ended = false
  problem = null
  history = []
  engine.start(SETTINGS[kind])
  render()
  // A source that has been stopped may still deliver a late block.
  let alive = true
  const current = engine
  try {
    const release = await startSource(kind, {
      onSamples: (samples) => {
        if (!alive) return
        current.push(samples, (reading) => {
          history = [...history.slice(1 - HISTORY), reading]
          render()
        })
      },
      onRate: (value) => {
        rate = value
      },
      onEnd: (error) => {
        if (!alive) return
        ended = true
        halt(error ?? null)
      },
    }, {
      engine,
      wear: () => element<HTMLInputElement>('wear').valueAsNumber / 100,
      file: () => element<HTMLInputElement>('file').files?.[0],
    })
    stop = () => {
      alive = false
      release()
    }
  } catch (error) {
    alive = false
    problem = error
  } finally {
    starting = false
    render()
  }
}

function watchPointer(id: 'trend' | 'spectrum', count: () => number): void {
  const canvas = element<HTMLCanvasElement>(id)
  canvas.addEventListener('pointermove', (event) => {
    hover[id] = indexAt(canvas, event.clientX, count())
    drawCharts()
  })
  canvas.addEventListener('pointerleave', () => {
    hover[id] = null
    drawCharts()
  })
}

element('lang').addEventListener('click', () => {
  lang = lang === 'uk' ? 'en' : 'uk'
  localStorage.setItem('lang', lang)
  renderTexts()
})
element('start').addEventListener('click', () => (stop ? halt() : void begin()))
element('relearn').addEventListener('click', () => {
  engine?.relearn()
  history = []
  render()
})
element<HTMLInputElement>('wear').addEventListener('input', ({ target }) => {
  text('wear-value', `${(target as HTMLInputElement).value}%`)
})
watchPointer('trend', () => HISTORY)
watchPointer('spectrum', () => history.at(-1)?.spectrum.length ?? 0)
window.addEventListener('resize', drawCharts)
matchMedia('(prefers-color-scheme: dark)').addEventListener('change', drawCharts)

renderTexts()
try {
  const response = await fetch(`${import.meta.env.BASE_URL}vibroscope.wasm`)
  if (!response.ok) throw new Error(`vibroscope.wasm: HTTP ${response.status}`)
  engine = await Engine.load(await response.arrayBuffer())
} catch (error) {
  problem = error
}
render()
