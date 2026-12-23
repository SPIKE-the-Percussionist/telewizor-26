// 10 RULE AUTOMATON (new)
// From SPIKE_Telewizor26.ino (the full working sketch is in ../SPIKE_Telewizor26/).
// Reference copy: it needs the shared helpers in 00_shared_helpers.cpp and TVout, so it won't build on its own.

//************************************************************************************************************************************************************************************************
//**                    SPIKE 2026-12-21: RULE AUTOMATON (slot 10; mock-ups/library.html, card S)
//**
//**  A one-row cellular automaton: each new bottom row is worked out from the row above it with a simple rule (the
//**  3 cells above: left, middle, right -> on or off), and the picture scrolls up one row every 2 frames. The rows
//**  live only in the screen itself: no new RAM. The edges wrap round.
//**  CV = the rule (12 of them, over the 26..54 range: triangles, chaos, crystals...). Trig rising edge = reseed,
//**  taking turns: one dot in the middle, then a random row. With nothing at trig it reseeds by itself every ~5 s.
//**  FX held = inverted and paused.
//************************************************************************************************************************************************************************************************
const uint8_t ruleList[12] PROGMEM = {90, 30, 150, 110, 45, 73, 105, 18, 126, 57, 22, 60};

inline uint8_t rowBit(const uint8_t *r, uint8_t x) { return (r[x >> 3] >> (7 - (x & 7))) & 1; }

void ruleAutomaton()
{
  static boolean inverted = false;
  static uint8_t lastTrig = HIGH;
  static uint16_t idle = 0;
  static uint8_t flags = 0;                       // bit 0: next reseed is random; bit 1: frame toggle
  const uint8_t c = cvSpan(brettCV());            // 0..28

  if (digitalRead(samplePin) == LOW)              // FX: inverted, paused
  {
    if (!inverted) { TV.invert(); inverted = true; }
  }
  else
  {
    if (inverted) { TV.invert(); inverted = false; }
    uint8_t *scr = TV.screen;
    uint8_t *bottom = scr + 95 * 15;

    const uint8_t t = digitalRead(trigIn);
    boolean reseed = (t == HIGH && lastTrig == LOW);
    lastTrig = t;
    if (reseed) idle = 0;
    else if (++idle >= 360) { idle = 60; reseed = true; }   // no trig for 1 s: every 300 frames by itself

    if (reseed)                                   // the seed goes on the bottom row; the next step grows from it
    {
      flags ^= 1;
      for (uint8_t b = 0; b < 15; b++) bottom[b] = (flags & 1) ? (uint8_t)random(256) : 0;
      if (!(flags & 1)) bottom[7] = 0x08;         // one dot at x = 60
    }

    flags ^= 2;
    if (flags & 2)                                // one new row every 2 frames
    {
      const uint8_t rule = pgm_read_byte(&ruleList[(uint16_t)c * 12 / 29]);
      memmove(scr, scr + 15, 95 * 15);            // everything up one row: the old bottom row is now row 94
      const uint8_t *above = scr + 94 * 15;
      for (uint8_t b = 0; b < 15; b++)
      {
        uint8_t out = 0;
        for (uint8_t i = 0; i < 8; i++)
        {
          const uint8_t x = (b << 3) + i;
          const uint8_t n = (rowBit(above, x ? x - 1 : 119) << 2) | (rowBit(above, x) << 1) | rowBit(above, (x < 119) ? x + 1 : 0);
          out = (out << 1) | ((rule >> n) & 1);
        }
        bottom[b] = out;
      }
    }
  }
  showPatternNumber();
  TV.delay_frame(1);
}
