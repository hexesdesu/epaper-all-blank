#pragma once

#include <stdint.h>
#include "epd_board.h"

namespace epd {

struct Info {
  const char* board;
  const char* panel;
  const char* color_mode;
  uint16_t width;
  uint16_t height;
};

const Info& info();

/* Board-level hold/latch setup that must run before Serial/setup delays.
 * On the Seeed Sticky this latches battery power (GPIO45/46); other boards
 * are a no-op. */
void earlyInit();

/* Initialise the selected board and its panel. */
bool begin();

/* Fill the whole visible panel with black / white and wait for the refresh
 * to finish.  Both calls are blocking: a Spectra 6 refresh can take ~30 s. */
void fillBlack();
void fillWhite();

/* Put the panel and the board into the lowest power state that the hardware
 * allows.  On most boards this does not return. */
void powerOff();

/* Fallback used when powerOff() returned: deep sleep or an idle loop. */
[[noreturn]] void halt();

}  // namespace epd
