// Sends vibration of an MPU-6050 accelerometer to VibroScope over USB.
//
// Wiring: VCC to 3.3 V, GND to GND, SDA and SCL to the board's I2C pins.
// Protocol: 115200 baud, a "# rate" line, then one acceleration value (in g) per line.
#include <Wire.h>

const uint8_t SENSOR = 0x68;
const uint8_t REG_CONFIG = 0x1A;
const uint8_t REG_ACCEL_CONFIG = 0x1C;
const uint8_t REG_ACCEL = 0x3B;
const uint8_t REG_POWER = 0x6B;

const unsigned long RATE = 500;  // samples per second
const unsigned long PERIOD_US = 1000000UL / RATE;
const float COUNTS_PER_G = 8192.0f;  // at +-4 g

unsigned long nextSample = 0;
unsigned long sent = 0;

bool writeRegister(uint8_t address, uint8_t value) {
  Wire.beginTransmission(SENSOR);
  Wire.write(address);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

int16_t readAxis() {
  const uint8_t high = Wire.read();
  const uint8_t low = Wire.read();
  return static_cast<int16_t>((static_cast<uint16_t>(high) << 8) | low);
}

bool startSensor() {
  return writeRegister(REG_POWER, 0x01)            // wake up, clock from the gyroscope
         && writeRegister(REG_CONFIG, 0x01)        // 184 Hz low-pass filter, below RATE / 2
         && writeRegister(REG_ACCEL_CONFIG, 0x08);  // +-4 g
}

void setup() {
  Serial.begin(115200);
  Wire.begin();
  Wire.setClock(400000);
  while (!startSensor()) {
    Serial.println("# sensor not found");
    delay(1000);
  }
  nextSample = micros();
}

void loop() {
  // Signed difference keeps working when micros() wraps around after 70 minutes.
  if (static_cast<long>(micros() - nextSample) < 0) return;
  nextSample += PERIOD_US;

  Wire.beginTransmission(SENSOR);
  Wire.write(REG_ACCEL);
  if (Wire.endTransmission(false) != 0) return;
  if (Wire.requestFrom(SENSOR, static_cast<uint8_t>(6)) != 6) return;
  const float x = readAxis() / COUNTS_PER_G;
  const float y = readAxis() / COUNTS_PER_G;
  const float z = readAxis() / COUNTS_PER_G;

  // Repeated every few seconds: the page may connect at any moment.
  if (sent++ % (RATE * 5) == 0) {
    Serial.print("# rate ");
    Serial.println(RATE);
  }
  // The length of the vector does not depend on how the board is mounted.
  Serial.println(sqrt(x * x + y * y + z * z), 4);
}
