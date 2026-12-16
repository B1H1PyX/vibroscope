// Text protocol of the USB sensor: one number per line, and an optional "# rate 500" line.

export interface SerialData {
  values: number[]
  rate: number | null
}

export class SerialParser {
  private rest = ''

  push(chunk: string): SerialData {
    const lines = (this.rest + chunk).split('\n')
    // A board that never sends a line break must not fill the memory.
    this.rest = (lines.pop() ?? '').slice(-256)
    const values: number[] = []
    let rate: number | null = null
    for (const line of lines) {
      const text = line.trim()
      const header = /^#\s*rate\s+(\d+(?:\.\d+)?)$/i.exec(text)
      if (header) rate = Number(header[1]) || null
      else if (/^[-+]?\d+(\.\d+)?(e[-+]?\d+)?$/i.test(text)) values.push(Number(text))
    }
    return { values, rate }
  }
}
