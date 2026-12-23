// 20 CIRCUIT TRACE (reworked vecteurY)
// From SPIKE_Telewizor26.ino (the full working sketch is in ../SPIKE_Telewizor26/).
// Reference copy: it needs the shared helpers in 00_shared_helpers.cpp and TVout, so it won't build on its own.


//                                                           Circuit Trace (SPIKE 2026-12-20, replaces vecteurY)
//.........................................................................................................................................
//  mock-ups/vecteurY_variations.html card C. vecteurY's idea made to work: trigs take turns between a sideways
//  move (x = CV) and an up-down move (y = CV), so the pen draws right-angle traces like a circuit board, with a
//  3x3 pad at each corner. 27 black specks a frame fade old traces (SPIKE: 3x the mock-up's first fade).
//  CV 26..54 (SPIKE's LFO, as in landing) spans the whole screen. No trig for 2 s -> steps by itself ~4 a second.
//  FX = clear (as vecteurY did).
//******************************************************************************************************************************************

void circuitTrace()
{
  static uint8_t px = 60, py = 48, idle = 0, tick = 0;
  static boolean horiz = true, lastTrig = HIGH;
  static uint16_t r = 0xACE1;                                   // a quick random for the specks (random() is slow)

  const uint8_t v = brettCV();

  if (digitalRead(samplePin) == LOW)
  {
    TV.clear_screen();
  }
  else
  {
    for (uint8_t k = 0; k < 27; k++)                            // the fade
    {
      r ^= r << 7; r ^= r >> 9; r ^= r << 8;
      TV.set_pixel((r & 0xFF) % 120, (r >> 8) % 96, 0);
    }

    const boolean t = digitalRead(trigIn);
    boolean go = (t == LOW && lastTrig == HIGH);                // a trig edge, like vecteurY
    lastTrig = t;
    if (go) idle = 0;
    else
    {
      if (idle < 120) idle++;
      else if (((++tick) & 15) == 0) go = true;                 // nothing patched: step by itself
    }

    if (go)
    {
      const uint8_t c = (v < 26) ? 0 : (v > 54) ? 28 : v - 26;  // 0 .. 28
      uint8_t x = px, y = py;
      if (horiz) x = 2 + (uint8_t)(((uint16_t)c * 115) / 28);  // 2 .. 117
      else       y = 2 + (uint8_t)(((uint16_t)c * 91) / 28);   // 2 .. 93
      TV.draw_line(px, py, x, y, 1);
      for (uint8_t j = 0; j < 3; j++)                           // the pad
        for (uint8_t i = 0; i < 3; i++) TV.set_pixel(x - 1 + i, y - 1 + j, 1);
      px = x; py = y; horiz = !horiz;
    }
  }
  showPatternNumber();
  TV.delay_frame(1);
}
