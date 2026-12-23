// 25 RASTER BARS, 26 FLAMES, 27 LIGHTNING, 28 SAND, 29 ORBITS, 30 SWARM (new)
// From SPIKE_Telewizor26.ino (the full working sketch is in ../SPIKE_Telewizor26/).
// Reference copy: it needs the shared helpers in 00_shared_helpers.cpp and TVout, so it won't build on its own.

//************************************************************************************************************************************************************************************************
//**
//**                    SPIKE 2026-12-21: NEW PATTERNS FROM THE LIBRARY (mock-ups/library.html)
//**
//**  House rules: state in the shared scratch block (set up when scratchFresh() is true), trigEvent() for the trig,
//**  fxHold() for FX (inverted + paused), nothing drawn off the screen, tables in PROGMEM.
//**
//************************************************************************************************************************************************************************************************

//                                                     RASTER BARS (25, card N)
//  Four bars swing up and down, overlapping as they pass, shaded with dot patterns (1-bit "glow"). Each bar row is
//  one memset straight into the screen. CV = swing speed. Trig = the spacing between the bars (bunched / even /
//  spread). Changes by itself every ~7 s with nothing at trig.
//.........................................................................................................................................
const uint8_t rasterShade[11] PROGMEM = {1, 2, 2, 3, 3, 3, 3, 3, 2, 2, 1};   // a bar's rows: 1 sparse dots, 2 half, 3 solid

void rasterBars()
{
  uint16_t &t = *(uint16_t*)scratch;            // the swing phase, in 1/256 of a sine-table step
  uint8_t  &k = scratch[2];                     // spacing: 0..2
  if (scratchFresh()) { t = 0; k = 1; }
  if (fxHold()) { TV.delay_frame(1); return; }

  if (trigEvent(400)) k = (k + 1) % 3;
  t += 26 + (cvSpan(brettCV()) * 9 >> 1);       // 26..152: slow sway to fast swing
  const uint8_t gap = 4 << k;                    // 4, 8 or 16 steps between bars

  TV.delay_frame(1);
  TV.clear_screen();
  for (uint8_t i = 0; i < 4; i++)
  {
    const uint8_t top = (uint8_t)(42 + ((int16_t)sinT((t >> 8) + i * gap) * 40) / 127);   // 2..82, bar to 92
    for (uint8_t j = 0; j < 11; j++)
    {
      const uint8_t y = top + j, d = pgm_read_byte(&rasterShade[j]);
      const uint8_t b = (d == 3) ? 0xFF : (d == 2) ? ((y & 1) ? 0x55 : 0xAA) : ((y & 1) ? 0x22 : 0x88);
      memset(TV.screen + (uint16_t)y * 15, b, 15);
    }
  }
  showPatternNumber();
}


//                                                     FLAMES (26, card W)
//  A 1-bit fire: the bottom row burns at random; every row above takes the row below it, nudged at random a pixel
//  left or right (8 pixels at a time), with random holes punched in, so the flames flicker, drift and die out as
//  they rise. All done in the screen itself, a byte at a time. CV = how high they reach. Trig = a flare (the fire
//  leaps up for a moment); one every ~4 s by itself with nothing at trig.
//.........................................................................................................................................
void flames()
{
  uint8_t &flare = scratch[0];
  if (scratchFresh()) flare = 0;
  if (fxHold()) { TV.delay_frame(1); return; }

  if (trigEvent(240)) flare = 12;
  if (flare) flare--;
  // a pixel survives a row unless n random bytes all hit it: n = 3 -> keeps 87.5 %, 6 -> 98.4 % (higher flames)
  uint8_t n = 3 + cvSpan(brettCV()) / 8;        // 3..6
  if (flare && n < 7) n++;

  uint8_t *scr = TV.screen;
  for (uint8_t y = 0; y < 95; y++)
  {
    uint8_t *r = scr + (uint16_t)y * 15;
    const uint8_t *below = r + 15;
    uint8_t dirs = 0;
    for (uint8_t b = 0; b < 15; b++)
    {
      if ((b & 3) == 0) dirs = rnd8();            // 2 random bits a byte: left, right or straight up
      const uint8_t d = dirs & 3; dirs >>= 2;
      uint8_t v = below[b];
      if (d == 1)      v = (v << 1) | ((b < 14) ? (below[b + 1] >> 7) : 0);   // take from the right
      else if (d == 2) v = (v >> 1) | ((b > 0) ? (below[b - 1] << 7) : 0);    // take from the left
      uint8_t holes = rnd8();
      for (uint8_t k = 1; k < n; k++) holes &= rnd8();
      r[b] = v & ~holes;
    }
  }
  uint8_t *bottom = scr + 95 * 15;                // the fuel: 75 % of the bottom row lit, 94 % in a flare
  for (uint8_t b = 0; b < 15; b++) bottom[b] = flare ? (rnd8() | rnd8() | rnd8() | rnd8()) : (rnd8() | rnd8());
  showPatternNumber();
}


//                                                     LIGHTNING (27, card H)
//  A bolt cracks down from the top, thick, with thin forks splitting off, then burns out (black specks eat it).
//  No recursion (the stack is tiny): a fork is a short loop inside the main one, and forks don't fork again.
//  CV = how jagged and branchy. Trig = a strike; one every ~2 s by itself with nothing at trig.
//.........................................................................................................................................
uint8_t boltStep(uint8_t x, uint8_t jag)            // the next x: up to jag pixels left or right, kept within 1..118
{
  int16_t nx = (int16_t)x + (int16_t)(rnd8() % (2 * jag + 1)) - jag;
  return (uint8_t)((nx < 1) ? 1 : (nx > 118) ? 118 : nx);
}

void lightning()
{
  if (fxHold()) { TV.delay_frame(1); return; }

  for (uint8_t k = 0; k < 70; k++) TV.set_pixel(rnd8() % 120, rnd8() % 96, 0);   // the burn-out
  if (trigEvent(120))
  {
    const uint8_t c = cvSpan(brettCV());
    const uint8_t jag = 2 + c / 3;                   // 2..11 px
    const uint8_t br = 13 + c * 2;                   // fork chance: 13..69 in 256 (5 % .. 27 %)
    TV.clear_screen();
    uint8_t x = 20 + rnd8() % 80, y = 0;
    for (uint8_t k = 0; k < 40 && y < 95; k++)
    {
      const uint8_t nx = boltStep(x, jag);
      uint8_t ny = y + 3 + (rnd8() & 3);
      if (ny > 95) ny = 95;
      TV.draw_line(x, y, nx, ny, 1);
      TV.draw_line(x + 1, y, nx + 1, ny, 1);       // thick main bolt (x+1 <= 119)
      if (rnd8() < br)                              // a fork: 3..8 thin segments from here
      {
        uint8_t fx = nx, fy = ny;
        const uint8_t len = 3 + rnd8() % 6;
        for (uint8_t f = 0; f < len && fy < 95; f++)
        {
          const uint8_t fnx = boltStep(fx, jag);
          uint8_t fny = fy + 3 + (rnd8() & 3);
          if (fny > 95) fny = 95;
          TV.draw_line(fx, fy, fnx, fny, 1);
          fx = fnx; fy = fny;
        }
      }
      x = nx; y = ny;
    }
  }
  showPatternNumber();
  TV.delay_frame(1);
}


//                                                     SAND (28, card T)
//  Grains pour from a spout and pile up into dunes. Worked out in the screen itself, 8 pixels at a time, bottom row
//  first: a grain falls if the pixel below is empty, else slips down-left or down-right if that's empty (side picked
//  at random per byte). 3 passes a frame. When the pile reaches the top it drains away (the floor opens: the whole
//  picture slides down off the screen). CV = where the spout pours (left to right). Trig = drain now.
//.........................................................................................................................................
void sandPass()
{
  uint8_t *scr = TV.screen;
  for (int8_t y = 94; y >= 0; y--)
  {
    uint8_t *r = scr + (uint16_t)y * 15, *d = r + 15;
    uint8_t sides = 0;
    for (uint8_t b = 0; b < 15; b++, sides >>= 1)
    {
      if ((b & 7) == 0) sides = rnd8();                                   // a fresh random side for each byte
      uint8_t cur = r[b];
      if (!cur) continue;
      const uint8_t fall = cur & ~d[b];                                   // straight down
      d[b] |= fall; cur &= ~fall;
      for (uint8_t t = 0; t < 2 && cur; t++)                              // stuck: one diagonal, then the other
      {
        const uint8_t dl = (b > 0) ? d[b - 1] : 0xFF, dr = (b < 14) ? d[b + 1] : 0xFF;
        if ((sides ^ t) & 1)                                              // down-right: pixel x -> x+1 below
        {
          const uint8_t m = cur & ~((d[b] << 1) | (dr >> 7));
          d[b] |= m >> 1;
          if (b < 14) d[b + 1] |= m << 7;
          cur &= ~m;
        }
        else                                                              // down-left: pixel x -> x-1 below
        {
          const uint8_t m = cur & ~((d[b] >> 1) | (dl << 7));
          d[b] |= m << 1;
          if (b > 0) d[b - 1] |= m >> 7;
          cur &= ~m;
        }
      }
      r[b] = cur;
    }
  }
}

void sand()
{
  uint8_t &drain = scratch[0];
  if (scratchFresh()) { drain = 0; TV.clear_screen(); }
  if (fxHold()) { TV.delay_frame(1); return; }

  uint8_t *scr = TV.screen;
  if (trigEvent(60000)) drain = 100;                // (no drain by itself: only on trig or when full)
  if (drain)
  {
    drain--;
    memmove(scr + 15, scr, 95 * 15);                // everything down 1 row
    memset(scr, 0, 15);
  }
  else
  {
    const uint8_t sx = 4 + (uint16_t)cvSpan(brettCV()) * 111 / 28;   // 4..115
    for (uint8_t k = 0; k < 2; k++)                 // 2 new grains a frame at the spout
    {
      const uint8_t x = sx + rnd8() % 3 - 1;
      if (!TV.get_pixel(x, 0)) TV.set_pixel(x, 0, 1);
    }
    for (uint8_t p = 0; p < 3; p++) sandPass();
    const uint8_t *a = scr + 16 * 15;                // full: 3 grains stacked at rows 16..18 anywhere
    for (uint8_t b = 0; b < 15; b++) if (a[b] & a[b + 15] & a[b + 30]) { drain = 100; break; }
  }
  showPatternNumber();
  TV.delay_frame(1);
}


//                                                     ORBITS (29, card O)
//  A small sun with 2..5 moons on tilted orbits, the inner ones faster; each leaves a dotted trail that fades
//  (black specks). Every moon's orbit is sized so its 3x3 dot stays inside the screen.
//  CV = speed of time. Trig = one more moon (2..5, then back to 2); one more every ~10 s by itself.
//  Scratch: [0..9] each moon's phase (1/256 of a sine step), [10..19] its last x,y (255 = none), [20] how many moons.
//.........................................................................................................................................
const uint8_t orbitSpeed[5] PROGMEM = {48, 23, 14, 10, 7};      // 16 x the mock-up's 3 / (R/14)^1.5
const uint8_t orbitRX[5] PROGMEM = {16, 27, 37, 48, 58};        // x radius (R x 7/6): 60 +- 58 -> 2..118
const uint8_t orbitRY[5] PROGMEM = {8, 15, 24, 34, 46};         // y radius (R x 0.55..0.95, capped): 48 +- 46 -> 2..94

void orbits()
{
  uint16_t *ph = (uint16_t*)scratch;
  uint8_t *old = scratch + 10;
  uint8_t &n = scratch[20];
  boolean reset = scratchFresh();
  if (reset) n = 3;
  if (fxHold()) { TV.delay_frame(1); return; }

  if (trigEvent(600)) { n = (n >= 5) ? 2 : n + 1; reset = true; }
  if (reset)
  {
    TV.clear_screen();
    for (uint8_t i = 0; i < 5; i++) { ph[i] = (uint16_t)(i * 21) << 8; old[i * 2] = 255; }
  }
  const uint8_t base = 13 + cvSpan(brettCV()) * 15 / 4;          // 13..118

  for (uint8_t k = 0; k < 30; k++) TV.set_pixel(rnd8() % 120, rnd8() % 96, 0);   // the fade
  TV.draw_rect(55, 43, 10, 10, 0, 0);                            // the sun: a clean patch, then a disc
  TV.draw_circle(60, 48, 4, 1, 1);
  for (uint8_t i = 0; i < n; i++)
  {
    ph[i] += (uint16_t)base * pgm_read_byte(&orbitSpeed[i]) / 16;
    const uint8_t a = ph[i] >> 8;
    const uint8_t x = 60 + ((int16_t)sinT(a + 16) * pgm_read_byte(&orbitRX[i])) / 127;
    const uint8_t y = 48 + ((int16_t)sinT(a) * pgm_read_byte(&orbitRY[i])) / 127;
    if (old[i * 2] != 255)                                       // the old spot becomes one trail dot
    {
      TV.draw_rect(old[i * 2] - 1, old[i * 2 + 1] - 1, 2, 2, 0, 0);
      TV.set_pixel(old[i * 2], old[i * 2 + 1], 1);
    }
    TV.draw_rect(x - 1, y - 1, 2, 2, 1, 1);                      // the moon: 3x3
    old[i * 2] = x; old[i * 2 + 1] = y;
  }
  showPatternNumber();
  TV.delay_frame(1);
}


//                                                     SWARM (30, card J)
//  Sixteen specks chase an invisible leader that loops round the screen, swirling like starlings, each drawn as a
//  2x2 dot with a short streak from where it just was. Updated every other frame (like the mock-up's 30 a second).
//  CV = how fast the leader flies. Trig = scatter: the swarm bursts apart, then regroups (by itself every ~6 s).
//  Scratch: 16 x {x, y in half pixels; vx, vy in 1/16 px a step} = 64 bytes, then the leader's two phases.
//.........................................................................................................................................
void swarm()
{
  int8_t *b = (int8_t*)scratch;                                  // speck i: b[4i] x, b[4i+1] y (as uint8), b[4i+2] vx, b[4i+3] vy
  uint16_t &tx = *(uint16_t*)(scratch + 64), &ty = *(uint16_t*)(scratch + 66);
  static uint8_t odd = 0;
  if (scratchFresh())
  {
    for (uint8_t i = 0; i < 16; i++)
    {
      scratch[i * 4] = 4 + rnd8() % 228; scratch[i * 4 + 1] = 4 + rnd8() % 180; b[i * 4 + 2] = 0; b[i * 4 + 3] = 0;
    }
    tx = 0; ty = 0;
  }
  if (fxHold()) { TV.delay_frame(1); return; }
  odd ^= 1;
  if (odd) { TV.delay_frame(1); return; }                        // one step every other frame

  const boolean scatter = trigEvent(180);
  const uint8_t base = 26 + cvSpan(brettCV()) * 11 / 2;          // 26..180
  tx += (uint16_t)base * 13 / 10; ty += (uint16_t)base * 21 / 10;
  const int16_t lx = 120 + ((int16_t)sinT(tx >> 8) * 96) / 127;  // the leader, in half pixels: 24..216
  const int16_t ly = 96 + ((int16_t)sinT(ty >> 8) * 72) / 127;   //                               24..168

  TV.delay_frame(1);
  TV.clear_screen();
  for (uint8_t i = 0; i < 16; i++)
  {
    uint8_t &x = scratch[i * 4], &y = scratch[i * 4 + 1];
    int16_t vx = b[i * 4 + 2], vy = b[i * 4 + 3];
    const uint8_t k = 6 + (i * 7) % 11;                          // how hard it chases: 6..16 (/1024), its own
    vx += ((lx - x) * k) / 128 + (int8_t)(rnd8() % 7) - 3;
    vy += ((ly - y) * k) / 128 + (int8_t)(rnd8() % 7) - 3;
    if (scatter) { vx += (int8_t)(rnd8() % 193) - 96; vy += (int8_t)(rnd8() % 193) - 96; }
    vx = vx * 61 / 64; vy = vy * 61 / 64;                        // drag
    if (vx > 127) vx = 127; if (vx < -127) vx = -127;
    if (vy > 127) vy = 127; if (vy < -127) vy = -127;
    b[i * 4 + 2] = vx; b[i * 4 + 3] = vy;

    const uint8_t ox = x >> 1, oy = y >> 1;
    int16_t nx = x + ((vx + (int16_t)(rnd8() & 7)) >> 3);        // 1/16 px -> half px, randomly rounded
    int16_t ny = y + ((vy + (int16_t)(rnd8() & 7)) >> 3);
    if (nx < 2) nx = 2; if (nx > 236) nx = 236;                  // 1..118 px
    if (ny < 2) ny = 2; if (ny > 188) ny = 188;                  // 1..94 px
    x = nx; y = ny;
    TV.draw_line(ox, oy, x >> 1, y >> 1, 1);                     // the streak
    TV.draw_rect(x >> 1, y >> 1, 1, 1, 1, 1);                    // the speck: 2x2
  }
  showPatternNumber();
}
