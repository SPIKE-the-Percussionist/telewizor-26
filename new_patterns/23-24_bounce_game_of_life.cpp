// 23 BOUNCE and 24 GAME OF LIFE (new)
// From SPIKE_Telewizor26.ino (the full working sketch is in ../SPIKE_Telewizor26/).
// Reference copy: it needs the shared helpers in 00_shared_helpers.cpp and TVout, so it won't build on its own.

//************************************************************************************************************************************************************************************************
//**
//**                         SPIKE 2026-12-20: GAME OF LIFE (23) + BOUNCE (24)   (mock-ups/library.html cards E and G)
//**
//**  Both: CV 26..54 (SPIKE's LFO range) = the whole range. Trig (falling edge, like circuitTrace) = an event;
//**  with nothing in trig they run by themselves. FX = picture inverted while held.
//**
//************************************************************************************************************************************************************************************************
//                                                           Game of Life
//.........................................................................................................................................
//  Conway's Life on a 60x48 grid of 2x2 blocks, worked out IN the screen buffer (no second copy: there's no RAM
//  for one). Only 4 rows of 8 bytes are kept: the old row above, the old row itself, the row below and old row 0
//  (row 47 wraps to it). Reads the top-left pixel of each block, writes both pixel rows.
//  CV = speed (frozen .. ~12 generations a second, less if the Nano can't keep up). Trig = a burst of cells.
//  Reseeds itself when it dies out or stops changing. Whatever was on screen before becomes the first seed.
//******************************************************************************************************************************************

// SPIKE 2026-12-21: the 4 rows now live in the shared scratch block (they are rewritten every step anyway)
#define lifeP (scratch)
#define lifeC (scratch + 8)
#define lifeN (scratch + 16)
#define lifeF (scratch + 24)

void lifeReadRow(uint8_t cy, uint8_t* r)                     // cells of row cy -> 60 bits (bit i = cell i)
{
  const uint8_t* s = TV.screen + (uint16_t)cy * 30;
  for (uint8_t b = 0; b < 8; b++) r[b] = 0;
  for (uint8_t k = 0; k < 15; k++)
  {
    const uint8_t v = s[k];                                  // 4 cells: pixels 0, 2, 4, 6 of the byte
    const uint8_t n = ((v >> 7) & 1) | ((v >> 4) & 2) | ((v >> 1) & 4) | ((v << 2) & 8);
    r[k >> 1] |= (k & 1) ? (n << 4) : n;
  }
}

inline uint8_t lifeBit(const uint8_t* r, uint8_t i) { return (r[i >> 3] >> (i & 7)) & 1; }

void lifeSeed()                                              // a burst of ~60 cells round a random spot
{
  const uint8_t cx = rnd8() % 60, cy = rnd8() % 48;
  for (uint8_t k = 0; k < 60; k++)
  {
    const uint8_t x = (cx + 54 + (rnd8() % 12)) % 60, y = (cy + 42 + (rnd8() % 12)) % 48;
    TV.set_pixel(x * 2, y * 2, 1); TV.set_pixel(x * 2 + 1, y * 2, 1);
    TV.set_pixel(x * 2, y * 2 + 1, 1); TV.set_pixel(x * 2 + 1, y * 2 + 1, 1);
  }
}

uint16_t lifeStep()                                          // one generation; returns how many cells changed
{
  uint16_t pop = 0, changed = 0;
  lifeReadRow(0, lifeF);
  lifeReadRow(47, lifeP);
  memcpy(lifeC, lifeF, 8);
  for (uint8_t cy = 0; cy < 48; cy++)
  {
    if (cy < 47) lifeReadRow(cy + 1, lifeN); else memcpy(lifeN, lifeF, 8);
    uint8_t* out = TV.screen + (uint16_t)cy * 30;
    uint8_t cl = lifeBit(lifeP, 59) + lifeBit(lifeC, 59) + lifeBit(lifeN, 59);   // column sums, sliding
    uint8_t cc = lifeBit(lifeP, 0) + lifeBit(lifeC, 0) + lifeBit(lifeN, 0);
    uint8_t nib = 0;
    for (uint8_t i = 0; i < 60; i++)
    {
      const uint8_t j = (i == 59) ? 0 : i + 1;
      const uint8_t cn = lifeBit(lifeP, j) + lifeBit(lifeC, j) + lifeBit(lifeN, j);
      const uint8_t self = lifeBit(lifeC, i);
      const uint8_t cnt = cl + cc + cn - self;
      const uint8_t alive = (cnt == 3 || (cnt == 2 && self)) ? 1 : 0;
      pop += alive;
      if (alive != self) changed++;
      if (alive) nib |= 0xC0 >> ((i & 3) << 1);
      if ((i & 3) == 3) { out[i >> 2] = nib; out[(i >> 2) + 15] = nib; nib = 0; }
      cl = cc; cc = cn;
    }
    memcpy(lifeP, lifeC, 8);
    memcpy(lifeC, lifeN, 8);
  }
  if (pop < 30) { lifeSeed(); lifeSeed(); }
  return changed;
}

void gameOfLife()
{
  scratchFresh();   // claims the scratch block (nothing to set up)
  static uint16_t acc = 0, idle = 0;
  static uint8_t still = 0;
  static boolean lastTrig = HIGH, inverted = false;

  const uint8_t c = cvSpan(brettCV());

  if (digitalRead(samplePin) == LOW)                         // FX: show it inverted, paused
  {
    if (!inverted) { TV.invert(); inverted = true; }
  }
  else
  {
    if (inverted) { TV.invert(); inverted = false; }

    const boolean t = digitalRead(trigIn);
    if (t == LOW && lastTrig == HIGH) { lifeSeed(); idle = 0; }
    else if (idle < 600) idle++;
    else { idle = 120; lifeSeed(); }                         // nothing patched: a burst every ~8 s
    lastTrig = t;

    acc += c;
    if (acc >= 140)
    {
      acc = 0;
      if (lifeStep() < 6) { if (++still > 40) { lifeSeed(); lifeSeed(); still = 0; } }
      else still = 0;
    }
  }
  showPatternNumber();
  TV.delay_frame(1);
}

//                                                           Bounce
//.........................................................................................................................................
//  A shape whose 4 corners bounce off the screen edges, each at its own speed, with 5 echoes behind it.
//  No history is stored: a coordinate bouncing between two walls is a triangle wave of a straight-line
//  "unfolded" position u, so each echo is just u a little earlier (16 bytes of RAM in all).
//  CV = speed. Trig = the shape: four-sided, three-sided, or two crossing lines.
//******************************************************************************************************************************************

const uint16_t bounceVel[8] PROGMEM = { 180, 140, 300, 220, 250, 330, 390, 160 };   // x0 y0 x1 y1 ... in 1/256 px
const uint16_t bounceU0[8] PROGMEM = { 3000, 9000, 41000, 20000, 15000, 30000, 52000, 40000 };   // start positions
#define bounceU ((uint16_t*)scratch)   // SPIKE 2026-12-21: in the shared scratch block, reset on entry

uint8_t bouncePos(uint16_t u, uint8_t k)                     // triangle wave: 0..119 for x (k even), 0..95 for y
{
  const uint16_t L = (k & 1) ? 24320 : 30464;               // 95*256, 119*256
  return (uint8_t)(((u < L) ? u : (uint16_t)(2 * L - u)) >> 8);
}

void bounceDraw(const uint8_t* p, uint8_t shape)
{
  if (shape == 0)      { for (uint8_t i = 0; i < 4; i++) { const uint8_t j = (i + 1) & 3; TV.draw_line(p[i*2], p[i*2+1], p[j*2], p[j*2+1], 1); } }
  else if (shape == 1) { for (uint8_t i = 0; i < 3; i++) { const uint8_t j = (i == 2) ? 0 : i + 1; TV.draw_line(p[i*2], p[i*2+1], p[j*2], p[j*2+1], 1); } }
  else                 { TV.draw_line(p[0], p[1], p[4], p[5], 1); TV.draw_line(p[2], p[3], p[6], p[7], 1); }
}

void bounce()
{
  static uint8_t shape = 0;
  static uint16_t idle = 0;
  if (scratchFresh()) memcpy_P(scratch, bounceU0, 16);
  static boolean lastTrig = HIGH;

  const uint16_t F = 38 + cvSpan(brettCV()) * 12;            // speed: 0.15 .. 1.46 x each corner's own

  const boolean t = digitalRead(trigIn);
  if (t == LOW && lastTrig == HIGH) { shape = (shape + 1) % 3; idle = 0; }
  else if (idle < 520) idle++;
  else { idle = 120; shape = (shape + 1) % 3; }             // nothing patched: changes every ~7 s
  lastTrig = t;

  uint16_t step[8];
  for (uint8_t k = 0; k < 8; k++)
  {
    const uint16_t L2 = (k & 1) ? 48640 : 60928;
    step[k] = (uint16_t)(((uint32_t)pgm_read_word(&bounceVel[k]) * F) >> 8);
    bounceU[k] += step[k];
    if (bounceU[k] >= L2) bounceU[k] -= L2;
  }

  TV.delay_frame(1);                                         // wait for the gap, then clear + draw (no flicker)
  TV.clear_screen();
  uint8_t p[8];
  for (uint8_t e = 0; e < 6; e++)                            // e = 0 is the shape, 1..5 its echoes (6 frames apart)
  {
    for (uint8_t k = 0; k < 8; k++)
    {
      const uint16_t L2 = (k & 1) ? 48640 : 60928;
      const uint16_t d = step[k] * 6 * e;
      const uint16_t u = (bounceU[k] >= d) ? bounceU[k] - d : bounceU[k] + L2 - d;
      p[k] = bouncePos(u, k);
    }
    bounceDraw(p, shape);
  }
  if (digitalRead(samplePin) == LOW) TV.invert();
  showPatternNumber();
}
