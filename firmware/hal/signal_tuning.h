// SPDX-License-Identifier: MIT
// Project LUMEN - runtime-adjustable signal parameters, for the M0-F residual
// shimmer investigation (Defect B).
//
// WHAT IS IN HERE AND WHY IT IS SAFE
//
// Three knobs, all documented RP2350 features, all reversible at run time, none
// of them touching the panel's registers:
//
//   1. GPIO pad drive strength and slew rate on the display pins. Defaults are
//      4 mA and slow. These change the shape of the edges this firmware puts on
//      the bus, which is the firmware's own output and nothing else's.
//
//   2. DMA bus priority. The scanout DMA runs at default priority, which means
//      the processor can win arbitration against it. If the pixel FIFO is ever
//      starved the PIO holds its last value for an extra clock, which displaces
//      a run of pixels horizontally - and PIO has no underrun status bit, so it
//      cannot be counted, only reasoned about and tested.
//
//   3. A bus and flash load generator, to make contention worse on purpose.
//      This is the experiment that separates a timing marginality from a
//      contention problem: a marginality does not care what the processor is
//      doing, and contention does.
//
// WHAT IS DELIBERATELY NOT IN HERE
//
// Nothing writes to the ST7701S. The panel's voltage, charge-pump, gamma and
// inversion registers are left exactly as the manufacturer's sequence sets them.
// Guessing at undocumented panel registers is how panels are damaged, and the
// brief rules it out explicitly. The inversion configuration IS a documented
// candidate for the shimmer - see docs/milestones/M0F_SHIMMER_INVESTIGATION.md -
// but testing it needs the ST7701S data sheet, which this project does not have.
//
// THE DISCRIMINATING PREDICTION
//
// Drive strength cuts both ways, and that is what makes it useful:
//
//   * If the shimmer is marginal data setup/hold, FASTER edges and MORE drive
//     should improve it - the data settles sooner before the sampling edge.
//   * If the shimmer is crosstalk coupling into the panel's two undriven colour
//     inputs (LCD_R0 and LCD_B0 are not wired to any GPIO on this board), then
//     faster edges should make it WORSE, because coupling scales with dV/dt.
//
// So the direction of the change identifies the mechanism. Either way the
// measurement is the owner's eyes on the glass; nothing here can establish it.
#ifndef LUMEN_FW_SIGNAL_TUNING_H
#define LUMEN_FW_SIGNAL_TUNING_H

#include <cstdint>

namespace lumen {
namespace hal {

// Apply the defaults and record them. Call once at boot, after the display pins
// have been handed to PIO (pad settings survive the PIO function select).
void signal_tuning_init();

// Pad drive strength on the 16 data lines plus PCLK, DE, HSYNC and VSYNC.
// Accepts 2, 4, 8 or 12 (mA). Returns false for anything else.
bool signal_set_drive_ma(int ma);
int signal_drive_ma();

// Pad slew rate on the same pins. true = fast.
void signal_set_slew_fast(bool fast);
bool signal_slew_fast();

// Raise the scanout DMA above the processor in bus arbitration.
void signal_set_dma_priority_high(bool high);
bool signal_dma_priority_high();

// Generate bus and flash traffic to compete with the scanout DMA.
//
// Off by default. While on, signal_load_tick() does a bounded burst of work
// every main-loop iteration - long enough to matter, short enough that the
// serial console stays responsive.
void signal_set_load(bool on);
bool signal_load();
void signal_load_tick();

// How many load bursts have run, and the checksum they accumulated. The
// checksum exists so the compiler cannot delete the work.
std::uint32_t signal_load_bursts();
std::uint32_t signal_load_checksum();

}  // namespace hal
}  // namespace lumen

#endif  // LUMEN_FW_SIGNAL_TUNING_H
