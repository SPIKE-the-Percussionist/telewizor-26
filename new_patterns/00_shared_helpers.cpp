// Shared helpers used by the new patterns
// From SPIKE_Telewizor26.ino (the full working sketch is in ../SPIKE_Telewizor26/).
// Reference copy: it needs the shared helpers in 00_shared_helpers.cpp and TVout, so it won't build on its own.

// SPIKE 2026-12-20: the pattern number in the top-left corner for about 1.2 s after MENU, then erased.
// Drawn pixel by pixel from a tiny 3x5 font (TVout's print used too much of the Nano's little stack and
// killed the video). Each digit = 15 bits, rows top to bottom, 3 bits a row (bit 2 = left pixel).
const uint16_t digits3x5[10] PROGMEM = {
  0x7B6F, 0x2C97, 0x73E7, 0x72CF, 0x5BC9, 0x79CF, 0x79EF, 0x7249, 0x7BEF, 0x7BCF
};

void drawDigit3x5(uint8_t x, uint8_t d)
{
  const uint16_t bits = pgm_read_word(&digits3x5[d]);
  for (uint8_t i = 0; i < 15; i++)
  {
    if (bits & (0x4000 >> i)) TV.set_pixel(x + (i % 3), 1 + (i / 3), 1);
  }
}

void showPatternNumber()
{
  static boolean shown = false;
  if (numFrames)
  {
    TV.draw_rect(0, 0, 9, 6, 0, 0); // a black box behind it
    if (variable_couleur >= 10) drawDigit3x5(1, variable_couleur / 10);
    drawDigit3x5(5, variable_couleur % 10);
    shown = true;
  }
  else if (shown)
  {
    TV.draw_rect(0, 0, 9, 6, 0, 0); // time's up: erase it
    shown = false;
  }
}


void lectureADC()
{
  // SPIKE 2026-12-21: slimmed down. Every pattern only uses avgValue (0..1023): the average of 102 quick readings
  // at CV IN, taken exactly as before (readFast at the fastest ADC speed). The old timing, min/max and slow-timebase
  // code belonged to the old oscilloscope and is gone.
  readFast(-4);
  uint16_t sum = 0;                                   // 102 x 255 = 26010: fits
  for (uint8_t i = 0; i < graphWidth; i++) sum += data[i];
  avgValue = (int)(((uint32_t)sum << 2) / graphWidth);
}

// SPIKE 2026-12-21: waits as long as TV.delay(ms) did (TVout counts time in frames, ~16.6 ms each), but with whole
// numbers: TV.delay goes through TV.millis(), which pulls ~900 bytes of floating-point maths into the build.
void frameDelay(uint16_t ms)
{
  const unsigned long end = display.frames + ((uint32_t)ms * 3 + 49) / 50;   // ms / 16.67, rounded up
  while (display.frames < end);
}

// the CV as Brett1 reads it: 0..63
uint8_t brettCV()
{
  lectureADC();
  return (uint8_t)(avgValue >> 4);
}

uint16_t rnd16State = 0xBEEF;
uint8_t rnd8()                                               // quick random (random() is slow)
{
  rnd16State ^= rnd16State << 7; rnd16State ^= rnd16State >> 9; rnd16State ^= rnd16State << 8;
  return (uint8_t)rnd16State;
}

uint8_t cvSpan(uint8_t v)                                    // 0..28 from the CV, as in landing
{
  return (v < 26) ? 0 : (v > 54) ? 28 : v - 26;
}

// SPIKE 2026-12-21: SHARED SCRATCH MEMORY. Only one pattern runs at a time, so the patterns that need memory share
// this one block instead of each keeping its own (RAM is the Nano's tightest limit). Every pattern that uses it
// calls scratchFresh() each frame: it is true on the pattern's first frame after a switch, to set its part up again.
uint8_t scratch[68];   // 68: Swarm's 16 specks (64) + its leader (4)
uint8_t scratchOwner = 255;
boolean scratchFresh()
{
  if (scratchOwner == variable_couleur) return false;
  scratchOwner = variable_couleur;
  return true;
}

// shared by the new patterns (only one runs at a time):
// trigEvent: true on a rising edge at TRIG IN; with no trig for 1 s, true every `every` calls by itself
uint8_t evLast = HIGH;
uint16_t evIdle = 0;
boolean trigEvent(uint16_t every)
{
  const uint8_t t = digitalRead(trigIn);
  const boolean edge = (t == HIGH && evLast == LOW);
  evLast = t;
  if (edge) { evIdle = 0; return true; }
  if (++evIdle >= 60 + every) { evIdle = 60; return true; }
  return false;
}
// fxHold: FX held = the picture inverted and paused (returns true while held: the pattern then does nothing)
uint8_t fxInverted = 0;
boolean fxHold()
{
  if (digitalRead(samplePin) == LOW) { if (!fxInverted) { TV.invert(); fxInverted = 1; } return true; }
  if (fxInverted) { TV.invert(); fxInverted = 0; }
  return false;
}
// a 64-step sine, -127..127 (one full turn)
const int8_t sin64[64] PROGMEM = {
  0, 12, 25, 37, 49, 60, 71, 81, 90, 98, 106, 112, 117, 122, 125, 126, 127, 126, 125, 122, 117, 112, 106, 98, 90, 81, 71, 60, 49, 37, 25, 12,
  0, -12, -25, -37, -49, -60, -71, -81, -90, -98, -106, -112, -117, -122, -125, -126, -127, -126, -125, -122, -117, -112, -106, -98, -90, -81, -71, -60, -49, -37, -25, -12
};
inline int8_t sinT(uint8_t i) { return (int8_t)pgm_read_byte(&sin64[i & 63]); }
