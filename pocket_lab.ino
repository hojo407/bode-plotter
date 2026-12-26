#include <FspTimer.h>

const int N = 1000;
const float UPDATE_HZ = 20000.0f;

struct Fit {
  double m[3][4];
  void clear() { memset(m, 0, sizeof(m)); }
  void add(float f, uint32_t t, float v) {
    float w = 6.2831853f * f * (t * 1e-6f);
    float x[3] = { sinf(w), cosf(w), 1.0f };
    for (int r = 0; r < 3; r++) {
      for (int c = 0; c < 3; c++) m[r][c] += x[r] * x[c];
      m[r][3] += x[r] * v;
    }
  }
  void solve(double &a, double &b) {
    for (int p = 0; p < 3; p++)
      for (int r = 0; r < 3; r++) {
        if (r == p) continue;
        double k = m[r][p] / m[p][p];
        for (int c = 0; c < 4; c++) m[r][c] -= k * m[p][c];
      }
    a = m[0][3] / m[0][0];
    b = m[1][3] / m[1][1];
  }
};
Fit in, out;
uint32_t t1[N], t2[N];
uint16_t v1[N], v2[N];

FspTimer timer;
uint16_t table[256];
volatile uint32_t phase = 0, inc = 0;

void tick(timer_callback_args_t *) {
  if (inc == 0) return;
  phase += inc;
  analogWrite(A0, table[phase >> 24]);
}

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(100);
  analogWriteResolution(12);
  analogReadResolution(14);
  for (int i = 0; i < 256; i++)
    table[i] = (uint16_t)((1.65f + sinf(6.2831853f * i / 256)) / 5.0f * 4095);
  analogWrite(A0, 0);
  uint8_t type;
  int8_t channel = FspTimer::get_available_timer(type);
  timer.begin(TIMER_MODE_PERIODIC, type, channel, UPDATE_HZ, 50.0f, tick);
  timer.setup_overflow_irq();
  timer.open();
  timer.start();
}

void bode(float f) {
  inc = (uint32_t)(f / UPDATE_HZ * 4294967296.0f);
  delay((uint32_t)(3000.0f / f) + 200);

  uint32_t step = (uint32_t)(10000.0f / f);
  uint32_t t0 = micros(), next = 0;
  for (int i = 0; i < N; i++) {
    while (micros() - t0 < next) {}
    next = micros() - t0 + step + random(50);
    t1[i] = micros() - t0;  v1[i] = analogRead(A1);
    t2[i] = micros() - t0;  v2[i] = analogRead(A2);
  }
  inc = 0;
  in.clear();  out.clear();
  for (int i = 0; i < N; i++) {
    in.add(f, t1[i], v1[i]);
    out.add(f, t2[i], v2[i]);
  }
  double a, b, c, d;
  in.solve(a, b);
  out.solve(c, d);
  double mag = a * a + b * b;
  Serial.print((c * a + d * b) / mag, 6); Serial.print(',');
  Serial.println((d * a - c * b) / mag, 6);
  Serial.println("END");
}

long average(int pin) {
  long sum = 0;
  for (int i = 0; i < 64; i++) sum += analogRead(pin);
  return sum / 64;
}

void diode() {
  for (int code = 0; code <= 2800; code += 20) {
    analogWrite(A0, code);
    delay(5);
    Serial.print(average(A1)); Serial.print(','); Serial.println(average(A2));
  }
  analogWrite(A0, 0);
  Serial.println("END");
}

void loop() {
  if (!Serial.available()) return;
  char cmd = Serial.read();
  if (cmd == 'B') {
    float f = Serial.parseFloat();
    if (f > 0) bode(f);
  } else if (cmd == 'D') {
    diode();
  }
}
