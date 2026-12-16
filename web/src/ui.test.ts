import { describe, expect, it } from 'vitest'
import { level, tickStep } from './charts'
import { STRINGS, detectLang } from './i18n'
import { SerialParser } from './serial'

describe('SerialParser', () => {
  it('joins numbers split between chunks and skips noise', () => {
    const parser = new SerialParser()
    expect(parser.push('garbage\r\n# rate 500\r\n0.5\r\n-1.2')).toEqual({ values: [0.5], rate: 500 })
    expect(parser.push('5\n3e-2\n1,2\nnan\n')).toEqual({ values: [-1.25, 0.03], rate: null })
  })

  it('does not keep an endless line', () => {
    const parser = new SerialParser()
    parser.push('9'.repeat(100_000))
    expect(parser.push('\n').values[0]).toBeLessThan(1e257)
  })
})

describe('charts', () => {
  it('measures the level from the threshold', () => {
    expect(level(0.1, 0.01)).toBeCloseTo(20)
    expect(level(0, 0.01)).toBeLessThan(-100)
  })

  it('picks round ticks', () => {
    expect(tickStep(4000, 6)).toBe(1000)
    expect(tickStep(24_000, 6)).toBe(5000)
    expect(tickStep(30, 6)).toBe(5)
  })
})

describe('language', () => {
  it('follows the link, then the saved choice, then the browser', () => {
    expect(detectLang('?lang=en', 'uk', 'uk')).toBe('en')
    expect(detectLang('', 'uk', 'en')).toBe('uk')
    expect(detectLang('', null, 'uk-UA')).toBe('uk')
    expect(detectLang('', null, 'de')).toBe('en')
  })

  it('has the same texts in both languages', () => {
    const paths = (value: object, prefix = ''): string[] => Object.entries(value).flatMap(([key, item]) =>
      item && typeof item === 'object' ? paths(item as object, `${prefix}${key}.`) : `${prefix}${key}`)
    expect(paths(STRINGS.en)).toEqual(paths(STRINGS.uk))
  })
})
