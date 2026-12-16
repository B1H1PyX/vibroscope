// Audio worklet: collects microphone samples into blocks for the page.
class Capture extends AudioWorkletProcessor {
  block = new Float32Array(1024)
  size = 0

  process(inputs) {
    const channel = inputs[0][0]
    if (!channel) return true
    for (const sample of channel) {
      this.block[this.size++] = sample
      if (this.size === this.block.length) {
        this.port.postMessage(this.block.slice())
        this.size = 0
      }
    }
    return true
  }
}
registerProcessor('capture', Capture)
