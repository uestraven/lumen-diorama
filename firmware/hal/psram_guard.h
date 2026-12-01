// SPDX-License-Identifier: MIT
// Project LUMEN - deselect the unpopulated PSRAM footprint.
#ifndef LUMEN_FW_PSRAM_GUARD_H
#define LUMEN_FW_PSRAM_GUARD_H

namespace lumen {
namespace hal {

// Drive QSPI_SS2 (GPIO47) high, deselecting the PSRAM footprint U11.
//
// WHY THIS EXISTS
//
// The board routes a second QSPI chip select to an unpopulated PSRAM footprint.
// Whether a chip is actually fitted on any given board cannot be determined
// from documentation, and LUMEN must not require one (engineering constraint 4).
//
// The hazard is not the PSRAM itself, it is the bus it shares. U11 sits on the
// same QSPI_SCLK and QSPI_SD0..3 lines as U9, the 16 MB flash the firmware
// executes from via XIP. Its chip select is an ordinary GPIO, which comes out of
// reset as an isolated input - so if a chip IS fitted, its CS is undriven, and
// a CS that drifts or is coupled low could let the PSRAM respond on data lines
// the flash is using. The failure mode would be corrupted instruction fetches:
// a crash with no obvious cause, intermittent, and very hard to diagnose from a
// serial log.
//
// Driving the pin high removes that path for the cost of one GPIO. If no chip is
// fitted, this drives an unconnected pad and does nothing.
//
// This is the one exception to "do not configure peripherals the firmware does
// not use": the point is not to use the peripheral but to guarantee it stays
// silent.
void psram_guard_deselect();

// True once psram_guard_deselect() has run, for the `info` report.
bool psram_guard_applied();

}  // namespace hal
}  // namespace lumen

#endif  // LUMEN_FW_PSRAM_GUARD_H
