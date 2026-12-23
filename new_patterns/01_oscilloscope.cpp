// 1 OSCILLOSCOPE (reworked)
// From SPIKE_Telewizor26.ino (the full working sketch is in ../SPIKE_Telewizor26/).
// Reference copy: it needs the shared helpers in 00_shared_helpers.cpp and TVout, so it won't build on its own.

//**
//**                    SPIKE 2026-12-21: OSCILLOSCOPE H (mock-ups/oscilloscope_variations.html, card H)
//**
//**  One joined line across all 120 px on a dot grid. Auto-fit: the last sweep's lowest and highest values fill the
//**  screen, so a small LFO looks as big as a full-range one. FX tapped = next timebase (14 steps, then back to the
//**  fastest); FX held = freeze the picture. Trig low = black.
//**  Fast timebases (0..7): 102 samples in one burst into data[] (the buffer lectureADC already uses: no new RAM),
//**  started on a rising edge through the middle, then the whole trace is redrawn after the next frame.
//**  Slow timebases (8..13), for LFOs: a beam scans left to right a point at a time, erasing just ahead of itself,
//**  so the loop (and the MENU button) never waits for a whole sweep. Slowest sweep: about 2.7 s.
//**  Timing counts video frames (display.frames, 60 a second): Arduino's millis() is off (timer0 is reprogrammed in
//**  setup), and TV.millis() pulls in ~900 bytes of floating-point maths.
//**
//************************************************************************************************************************************************************************************************
#define SCOPE_FAST 8                                                   // timebases 0..7 = readFast speeds -4..3
#define SCOPE_TBS 14                                                   // 8 fast + 6 slow
const uint8_t scopeScan[SCOPE_TBS - SCOPE_FAST] PROGMEM = {4, 8, 16, 32, 64, 255};  // slow: readings averaged per point
#define scopeLo minValue                                               // auto-fit range (ADC numbers): reuses lectureADC's
#define scopeHi maxValue                                               // min/max (they're reset there anyway), saves 4 bytes of RAM

uint8_t scopeY(int v)                                                  // ADC -> screen row 2..93, auto-fit
{
  int lo = scopeLo, hi = scopeHi;
  if (hi - lo < 64) { const int m = (lo + hi) >> 1; lo = m - 32; hi = m + 32; }  // a flat input stays a flat line
  long y = 93 - ((long)(v - lo) * 91) / (hi - lo);
  if (y < 2) y = 2;
  if (y > 93) y = 93;
  return (uint8_t)y;
}

uint8_t scopeX(uint8_t i) { return (uint8_t)(((uint16_t)i * 119) / (graphWidth - 1)); }   // sample 0..101 -> x 0..119

void scopeGridColumn(uint8_t x) { if (x % 12 == 0) for (uint8_t y = 0; y < 96; y += 12) TV.set_pixel(x, y, 1); }

void oscilloscopeH()
{
  static uint8_t tb = 0;                         // starts on the fastest, like the old one
  static boolean fxDown = false;
  static unsigned long fxT = 0;                 // the frame FX went down on
  static uint8_t scanI = 0, prevY = 48;
  static int sweepLo = 1023, sweepHi = 0;

  // FX: held more than 0.4 s = freeze; a shorter tap = next timebase (on release)
  if (digitalRead(samplePin) == LOW)
  {
    if (!fxDown) { fxDown = true; fxT = display.frames; }
    if (display.frames - fxT > 24) { TV.delay_frame(1); return; }   // held 0.4 s: freeze
  }
  else if (fxDown)
  {
    fxDown = false;
    if (display.frames - fxT <= 24)
    {
      tb = (tb + 1) % SCOPE_TBS;
      scanI = 0; sweepLo = 1023; sweepHi = 0;
      scopeLo = 0; scopeHi = 1023;
      TV.clear_screen();
    }
  }

  if (digitalRead(trigIn) == LOW) { TV.delay_frame(1); TV.clear_screen(); return; }

  if (tb < SCOPE_FAST)                           // ---- fast: burst, then redraw the whole screen
  {
    const int speed = (int)tb - 4;
    waitFor(speed, (scopeLo + scopeHi) >> 1);
    readFast(speed);
    int lo = 1023, hi = 0;
    for (uint8_t i = 0; i < graphWidth; i++) { const int d = data[i] << 2; if (d < lo) lo = d; if (d > hi) hi = d; }
    scopeLo = lo; scopeHi = hi;
    TV.delay_frame(1);
    TV.clear_screen();
    for (uint8_t x = 0; x < 120; x += 12) scopeGridColumn(x);
    uint8_t py = scopeY(data[0] << 2);
    for (uint8_t i = 1; i < graphWidth; i++)
    {
      const uint8_t y = scopeY(data[i] << 2);
      TV.draw_line(scopeX(i - 1), py, scopeX(i), y, 1);
      py = y;
    }
  }
  else                                           // ---- slow: the scanning beam, about one frame's worth a call
  {
    const uint8_t n = pgm_read_byte(&scopeScan[tb - SCOPE_FAST]);
    const unsigned long t0 = display.frames;
    do
    {
      long sum = 0;
      initADC(1);
      ADCSRA |= (1 << ADSC);
      for (uint8_t k = 0; k < n; k++)
      {
        while (!(ADCSRA & 0x10));
        int v = ADCL;
        v += (ADCH << 8);
        ADCSRA |= (1 << ADSC);
        sum += v;
      }
      resetADC();

      const int v = sum / n;
      if (v < sweepLo) sweepLo = v;
      if (v > sweepHi) sweepHi = v;
      const uint8_t y = scopeY(v);
      const uint8_t x = scopeX(scanI);
      const uint8_t x0 = scanI ? scopeX(scanI - 1) + 1 : 0;
      const uint8_t xe = (x < 115) ? x + 4 : 119;                    // erase a little gap ahead of the beam
      for (uint8_t c = x0; c <= xe; c++) { TV.draw_column(c, 0, 95, 0); scopeGridColumn(c); }
      if (scanI) TV.draw_line(x0 - 1, prevY, x, y, 1); else TV.set_pixel(0, y, 1);
      prevY = y;

      if (++scanI >= graphWidth)                                      // end of the sweep: new auto-fit
      {
        scanI = 0;
        scopeLo = sweepLo; scopeHi = sweepHi;
        sweepLo = 1023; sweepHi = 0;
      }
    }
    while (display.frames == t0);                 // until the next frame starts
  }
  showPatternNumber();
}
