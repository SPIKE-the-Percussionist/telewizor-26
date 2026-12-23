// 8 HYPERSPACE and 9 LANDING (new, from Vipers Mark II)
// From SPIKE_Telewizor26.ino (the full working sketch is in ../SPIKE_Telewizor26/).
// Reference copy: it needs the shared helpers in 00_shared_helpers.cpp and TVout, so it won't build on its own.

//************************************************************************************************************************************************************************************************
//**
//**                    SPIKE 2026-12-20: TWO VIPER VARIATIONS (mock-ups/viper_variations.html: C Hyperspace, E5L Landing)
//**
//**  Same house rules as the Brett variations: frame-locked (TV.delay_frame), small locals, nothing drawn off the
//**  screen (the sprites are drawn pixel by pixel with set_pixel, which checks the edges).
//**
//************************************************************************************************************************************************************************************************

// a small sprite drawn like TVout's bitmap (its 0s are black too), but pixel by pixel so it can't run off the
// screen. rows: one uint16_t a row in PROGMEM, the left pixel = bit 15.
void drawSprite(uint8_t x, uint8_t y, const uint16_t *rows, uint8_t w, uint8_t h)
{
  for (uint8_t j = 0; j < h; j++)
  {
    const uint16_t r = pgm_read_word(&rows[j]);
    for (uint8_t i = 0; i < w; i++) TV.set_pixel(x + i, y + j, (r & (0x8000 >> i)) ? 1 : 0);
  }
}

const uint16_t SAUCER12x6[6] PROGMEM = {   // ....####.... / ..########.. / ##..#..#..## / ############ / ..########.. / ...#....#...
  0x0F00, 0x3FC0, 0xC930, 0xFFF0, 0x3FC0, 0x1080   // every row mirrors; windows = option D (mock-ups/saucer_options.html)
};
const uint16_t LANDER9x9[9] PROGMEM = {    // ...###... / ..#####.. / .##.#.##. / .#######. / ..#####.. / ..#...#.. / .#.....#. / ##.....## / .........
  0x1C00, 0x3E00, 0x6B00, 0x7F00, 0x3E00, 0x2200, 0x4100, 0xC180, 0x0000
};


//                                                     HYPERSPACE
//  Stars rush out from the centre like a jump to light speed. CV = speed (0 V and below: a slow drift; up: full
//  warp, with longer streaks). Nothing is stored: each star's distance is worked out from one running counter.
//  A saucer hangs in the middle. FX = invert, trig low = black.
//.........................................................................................................................................
const int8_t starDir[28][2] PROGMEM = {    // 28 directions, golden-angle spread; x and y*0.8, scaled by 64
  {64, 0}, {-47, 35}, {5, -51}, {39, 41}, {-63, -9}, {54, -28}, {-16, 50}, {-30, -45}, {60, 17}, {-59, 20},
  {27, -47}, {20, 49}, {-56, -25}, {62, -12}, {-36, 42}, {-9, -51}, {50, 32}, {-64, 3}, {45, -37}, {-2, 51},
  {-42, -39}, {64, 6}, {-52, 30}, {13, -50}, {33, 44}, {-61, -14}, {57, -23}, {-23, 48}
};

void hyperspace()
{
  static uint16_t phase = 0;             // distance travelled, in 1/16 px, wraps at 70 px
  const uint8_t v = brettCV();

  if (digitalRead(samplePin) == LOW) TV.invert();
  else if (digitalRead(trigIn) == LOW) TV.clear_screen();
  else
  {
    phase += 6 + ((v * 21) >> 4);        // 0.4 .. 5.6 px a frame
    if (phase >= 1120) phase -= 1120;

    // wait for the gap between frames, THEN wipe and redraw, so the TV never shows a half-drawn screen
    // (drawing mid-frame made the saucer flicker)
    TV.delay_frame(1);
    TV.clear_screen();
    for (uint8_t i = 0; i < 28; i++)
    {
      const int16_t dx = (int8_t)pgm_read_byte(&starDir[i][0]);
      const int16_t dy = (int8_t)pgm_read_byte(&starDir[i][1]);
      const int16_t d = ((phase >> 4) + i * 37) % 70 + 2;     // this star's distance from the centre
      const int16_t len = (d * (16 + v)) / 160;               // streak length grows with distance and speed
      const int16_t x0 = 60 + ((dx * d) >> 6), y0 = 48 + ((dy * d) >> 6);
      const int16_t x1 = x0 + ((dx * len) >> 6), y1 = y0 + ((dy * len) >> 6);
      if (x0 >= 0 && x0 < 120 && y0 >= 0 && y0 < 96 && x1 >= 0 && x1 < 120 && y1 >= 0 && y1 < 96)
        TV.draw_line(x0, y0, x1, y1, 1);
    }
    drawSprite(54, 45, SAUCER12x6, 12, 6);
    showPatternNumber();
    return;                              // this frame's wait was done before drawing
  }
  showPatternNumber();
  TV.delay_frame(1);
}


//                                                     LANDING
//  The lander hangs halfway down the screen while the stars rise past it (new ones come in at the bottom), so it
//  looks like it's coming down. CV moves it left and right; a little retro flame flickers under it.
//  FX = invert, trig low = black.
//.........................................................................................................................................
// TEST 2026-12-20: top right shows  now  lowest  highest  CV value (0..63); lowest/highest restart every ~4 s
void cvMeter(uint8_t v)
{
  static uint8_t lo = 63, hi = 0, t = 0;
  if (++t == 0) { lo = v; hi = v; }          // restart every 256 frames
  if (v < lo) lo = v;
  if (v > hi) hi = v;
  TV.draw_rect(88, 0, 31, 6, 0, 0);
  drawDigit3x5(89,  v / 10);  drawDigit3x5(93,  v % 10);
  drawDigit3x5(100, lo / 10); drawDigit3x5(104, lo % 10);
  drawDigit3x5(111, hi / 10); drawDigit3x5(115, hi % 10);
}

void landing()
{
  static uint8_t frame = 0;
  const uint8_t v = brettCV();

  if (digitalRead(samplePin) == LOW) TV.invert();
  else if (digitalRead(trigIn) == LOW) TV.clear_screen();
  else
  {
    frame++;
    TV.shift(2, 0);                                              // everything up 2 px
    TV.set_pixel(random(120), 94 + (frame & 1), 1);              // a new star comes in at the bottom (was 2 a frame)
    if (random(100) < 6) { const uint8_t sx = random(120); TV.draw_line(sx, 89, sx, 95, 1); } // a streak: 6% of frames (was 15%)

    // SPIKE's sine LFO reads 26..54 (measured 2026-12-20): that range spans the whole width
    const uint8_t c = (v < 26) ? 0 : (v > 54) ? 28 : v - 26;    // 0 .. 28
    const uint8_t x = 4 + (uint8_t)(((uint16_t)c * 104) / 28);   // 4 .. 108
    const uint8_t y = 42;
    TV.draw_rect(x - 3, y - 2, 14, 13, 0, 0);                    // wipe round it (the old copy has moved up)
    drawSprite(x, y, LANDER9x9, 9, 9);
    const uint8_t f = frame % 3;                                 // retro flame flicker
    if (f)
    {
      TV.set_pixel(x + 3, y + 9, 1); TV.set_pixel(x + 5, y + 9, 1); TV.set_pixel(x + 4, y + 10, 1);
      if (f == 1) TV.set_pixel(x + 4, y + 11, 1);
    }
  }
  // cvMeter(v);  // TEST: CV readout (top right: now / lowest / highest)
  showPatternNumber();
  TV.delay_frame(1);
}
