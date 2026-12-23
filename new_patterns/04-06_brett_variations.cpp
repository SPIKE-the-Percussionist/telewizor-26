// 4 BRETT DRIFT (burst), 5 BRETT KALEIDO, 6 BRETT GEO (new, from Brett1)
// From SPIKE_Telewizor26.ino (the full working sketch is in ../SPIKE_Telewizor26/).
// Reference copy: it needs the shared helpers in 00_shared_helpers.cpp and TVout, so it won't build on its own.

//************************************************************************************************************************************************************************************************
//**
//**                         SPIKE 2026-12-20: THREE BRETT1 VARIATIONS (mock-ups/brett1_variations.html: B2, D, E)
//**
//**  All three: CV picks the shape (same 0..63 scale as Brett1, ~29-30 = 0 V, below 29 = black).
//**  They wait for the next video frame each time round (TV.delay_frame), so they move at ~60 frames a second.
//**  Only small locals (the stack is tiny) and every shape stays inside the 120x96 screen (TVout's circles
//**  don't check the edges).
//**
//************************************************************************************************************************************************************************************************

// the CV as Brett1 reads it: 0..63
uint8_t brettCV()
{
  lectureADC();
  return (uint8_t)(avgValue >> 4);
}

// Brett1's shapes as outlines only: no filled blocks, the white disc as a ring, no invert
void brettOutline(uint8_t v)
{
  const uint8_t X = 60, Y = 24; // Brett1's xMilieu / yMilieu: the shapes sit around (60, 49)
  if (v < 33)                         // 29..32: circles r12, r22, r32, r42
  {
    TV.draw_circle(X, Y + 25, 12 + 10 * (v - 29), 1, -1);
  }
  else if (v < 38)                    // 33..37: squares 12, 22, 44, 64, 84
  {
    static const uint8_t sizes[5] PROGMEM = {12, 22, 44, 64, 84};
    const uint8_t s = pgm_read_byte(&sizes[v - 33]);
    TV.draw_rect(X - (s >> 1), Y + 25 - (s >> 1), s, s, 1, -1);
  }
  else if (v < 40) TV.draw_rect(X - 42, Y + 19, 84, 12, 1, -1);   // cross bar
  else if (v < 41) TV.draw_rect(X - 6, Y - 17, 12, 84, 1, -1);    // cross post
  else if (v < 42) { TV.draw_rect(X + 1, Y + 2, 22, 22, 1, -1); TV.draw_rect(X - 22, Y + 25, 22, 22, 1, -1); } // checker A
  else if (v < 43) { TV.draw_rect(X - 22, Y + 2, 22, 22, 1, -1); TV.draw_rect(X + 1, Y + 25, 22, 22, 1, -1); } // checker B
  else if (v < 44) TV.draw_rect(X - 6, Y + 19, 12, 12, 1, -1);    // small block
  else if (v < 48)                    // 44..47: rows of dashes
  {
    const uint8_t y = Y - 12 + 24 * (v - 44);
    for (uint8_t x = 6; x < 120; x += 24) TV.draw_rect(x, y, 12, 2, 1, -1);
  }
  else if (v < 53)                    // 48..52: columns of dashes (48 and 49 are the same, like Brett1)
  {
    const uint8_t y = (v < 50) ? Y - 17 : Y - 17 + 24 * (v - 49);
    for (uint8_t x = 11; x < 120; x += 24) TV.draw_rect(x, y, 2, 12, 1, -1);
  }
  else if (v < 56)                    // 53..55: triangles, big to small
  {
    static const int8_t tri[3][3] PROGMEM = {{-19, 49, 66}, {-5, 34, 54}, {9, 20, 44}}; // apex y, half width, base y
    const int8_t a = pgm_read_byte(&tri[v - 53][0]), w = pgm_read_byte(&tri[v - 53][1]), b = pgm_read_byte(&tri[v - 53][2]);
    TV.draw_line(X, Y + a, X - w, Y + b, 1);
    TV.draw_line(X, Y + a, X + w, Y + b, 1);
    TV.draw_line(X - w, Y + b, X + w, Y + b, 1);
  }
  else if (v == 57) TV.draw_circle(X, Y + 25, 42, 1, -1);          // the big disc, as a ring
  // 56 and 58..63: nothing
}


// SPIKE 2026-12-21 (mock-ups/drift_directions.html, C "burst"): each quarter of the screen moves 1 px a frame out
// toward its own corner, so the echoes open up from the middle in all four directions. Works straight on TVout's
// screen buffer (15 bytes a row, 1 bit a pixel, left pixel = top bit); the split is at x = 60 (the middle of
// byte 7) and y = 48. Nothing is drawn, so nothing can land off the screen. No new RAM.
void burstShift()
{
  uint8_t *s = TV.screen;
  memmove(s, s + 15, 47 * 15);                 // rows 1..47 -> 0..46 (top half up)
  memset(s + 47 * 15, 0, 15);
  memmove(s + 49 * 15, s + 48 * 15, 47 * 15);  // rows 48..94 -> 49..95 (bottom half down)
  memset(s + 48 * 15, 0, 15);
  for (uint8_t y = 0; y < 96; y++)
  {
    uint8_t *r = s + y * 15;
    const uint8_t mid = r[7];                  // x 56..63: 56..59 go left, 60..63 go right
    for (uint8_t k = 0; k < 7; k++) r[k] = (r[k] << 1) | (r[k + 1] >> 7);     // left half one pixel left
    for (uint8_t k = 14; k > 7; k--) r[k] = (r[k] >> 1) | (r[k - 1] << 7);    // right half one pixel right
    r[7] = ((mid << 1) & 0xE0) | ((mid >> 1) & 0x07);                         // the gap at x 59 / 60 stays black
  }
}

//                                                     BRETT DRIFT (echoes)
//  SPIKE 2026-12-21: now bursts out four ways (burstShift above) instead of only rising.
//  The picture rises 1 pixel a frame. The shape is stamped on each rising edge at TRIG IN; with no pulses
//  coming in, it stamps every 6 frames by itself. FX held = invert (like Brett1). Trig doesn't black out here.
//.........................................................................................................................................
void brettDrift()
{
  static uint8_t lastTrig = HIGH;
  static uint8_t sinceEdge = 255;     // frames since the last trig edge (255 = none for a while)
  static uint8_t frame = 0;

  const uint8_t v = brettCV();

  if (digitalRead(samplePin) == LOW)
  {
    TV.invert();
  }
  else
  {
    burstShift();                     // each quarter 1 pixel out toward its corner (was: TV.shift(1, 0), all up)

    const uint8_t trig = digitalRead(trigIn);
    boolean stamp = false;
    if (trig == HIGH && lastTrig == LOW) { stamp = true; sinceEdge = 0; }
    else if (sinceEdge < 255) sinceEdge++;
    lastTrig = trig;

    frame++;
    if (sinceEdge > 60 && (frame % 6) == 0) stamp = true; // no pulses for ~1 s: keep its own rhythm

    if (v < 29) TV.clear_screen();
    else if (stamp) brettOutline(v);
  }
  showPatternNumber();   // drawn after this frame's clear, or the number never shows
  TV.delay_frame(1);
}


//                                                     BRETT KALEIDO
//  A small shape stamped at a bouncing point, mirrored into all four corners. CV picks the shape (6 kinds)
//  and its size. A light fade (black specks) keeps it from filling up white. FX = invert, trig low = black.
//.........................................................................................................................................
void brettKaleido()
{
  static uint8_t kx = 20, ky = 14;
  static int8_t kdx = 2, kdy = 1;

  const uint8_t v = brettCV();

  if (digitalRead(samplePin) == LOW) TV.invert();
  else if (digitalRead(trigIn) == LOW) TV.clear_screen();
  else if (v < 29) TV.clear_screen();
  else
  {
    // the point bounces in the top-left quarter, kept 12 px from the edges so the biggest shape (r 11) fits
    kx += kdx; ky += kdy;
    if (kx <= 12 || kx >= 56) kdx = -kdx;
    if (ky <= 12 || ky >= 44) kdy = -kdy;

    const uint8_t kind = (v - 29) % 6;
    const uint8_t r = 3 + ((v - 29) >> 2);           // 3..11

    for (uint8_t m = 0; m < 4; m++)
    {
      const uint8_t x = (m & 1) ? 119 - kx : kx;
      const uint8_t y = (m & 2) ? 95 - ky : ky;
      switch (kind)
      {
        case 0: TV.draw_circle(x, y, r, 1, -1); break;                       // rings
        case 1: TV.draw_rect(x - r, y - r, r << 1, r << 1, 1, -1); break;    // squares
        case 2: TV.draw_line(x - r, y, x + r, y, 1); TV.draw_line(x, y - r, x, y + r, 1); break; // plus signs
        case 3: TV.draw_line(x, y - r, x + r, y, 1); TV.draw_line(x + r, y, x, y + r, 1);        // diamonds
                TV.draw_line(x, y + r, x - r, y, 1); TV.draw_line(x - r, y, x, y - r, 1); break;
        case 4: TV.draw_rect(x - 1, y - 1, 2, 2, 1, 1); break;               // dots
        default: TV.draw_circle(x, y, r, 1, 1); break;                       // discs
      }
    }

    for (uint8_t k = 0; k < 30; k++) TV.set_pixel(random(120), random(96), 0); // the fade
  }
  showPatternNumber();   // drawn after this frame's clear, or the number never shows
  TV.delay_frame(1);
}


//                                                     BRETT GEO
//  Brett1's idea (CV picks a shape, the shapes pile up) with a new set: diamonds, target rings, starburst,
//  big X, chevrons, double frame, hexagon, dot grid; the top of the range inverts.
//  SPIKE 2026-12-21: bands (thick lines) and string art (the curve, lower left) removed; the 10 shapes now
//  share CV 29..54, and the invert still starts at 55.
//  FX = invert, trig low = black.
//.........................................................................................................................................
void geoDiamond(uint8_t r)
{
  const uint8_t cx = 60, cy = 48;
  TV.draw_line(cx, cy - r, cx + r, cy, 1); TV.draw_line(cx + r, cy, cx, cy + r, 1);
  TV.draw_line(cx, cy + r, cx - r, cy, 1); TV.draw_line(cx - r, cy, cx, cy - r, 1);
}

void brettGeo()
{
  const uint8_t cx = 60, cy = 48;
  const uint8_t v = brettCV();

  if (digitalRead(samplePin) == LOW) TV.invert();
  else if (digitalRead(trigIn) == LOW) TV.clear_screen();
  else if (v < 29) TV.clear_screen();
  else
  {
    const uint8_t i = (v < 55) ? (uint8_t)(((uint16_t)(v - 29) * 10) / 26) : 10;   // 29..54 -> 0..9, 55 up -> invert
    switch (i)
    {
      case 0: geoDiamond(12); break;
      case 1: geoDiamond(26); break;
      case 2: geoDiamond(44); break;
      case 3: for (uint8_t r = 8; r <= 38; r += 10) TV.draw_circle(cx, cy, r, 1, -1); break;      // target rings
      case 4:                                                                                       // starburst
      {
        static const int8_t ray[8][2] PROGMEM = {{46, 0}, {33, 33}, {0, 46}, {-33, 33}, {-46, 0}, {-33, -33}, {0, -46}, {33, -33}};
        for (uint8_t k = 0; k < 8; k++) TV.draw_line(cx, cy, cx + (int8_t)pgm_read_byte(&ray[k][0]), cy + (int8_t)pgm_read_byte(&ray[k][1]), 1);
        break;
      }
      case 5: TV.draw_line(0, 0, 119, 95, 1); TV.draw_line(119, 0, 0, 95, 1); break;              // big X
      case 6:                                                                                       // chevrons
        for (uint8_t y = 30; y <= 66; y += 18) { TV.draw_line(cx - 24, y + 12, cx, y, 1); TV.draw_line(cx, y, cx + 24, y + 12, 1); }
        break;
      case 7: TV.draw_rect(4, 4, 111, 87, 1, -1); TV.draw_rect(10, 10, 99, 75, 1, -1); break;      // double frame
      case 8:                                                                                       // hexagon
      {
        static const int8_t hex[7][2] PROGMEM = {{30, 0}, {15, 26}, {-15, 26}, {-30, 0}, {-15, -26}, {15, -26}, {30, 0}};
        for (uint8_t k = 0; k < 6; k++)
          TV.draw_line(cx + (int8_t)pgm_read_byte(&hex[k][0]), cy + (int8_t)pgm_read_byte(&hex[k][1]),
                       cx + (int8_t)pgm_read_byte(&hex[k + 1][0]), cy + (int8_t)pgm_read_byte(&hex[k + 1][1]), 1);
        break;
      }
      case 9: for (uint8_t x = 8; x < 120; x += 16) for (uint8_t y = 8; y < 96; y += 16) TV.draw_rect(x - 1, y - 1, 2, 2, 1, 1); break; // dot grid
      default: TV.invert(); break;                                                                  // top: invert
    }
  }
  showPatternNumber();   // drawn after this frame's clear, or the number never shows
  TV.delay_frame(1);
}


