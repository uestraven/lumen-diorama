// SPDX-License-Identifier: MIT
// Project LUMEN - USB serial diagnostic console.
//
// Design constraints, all from the M0 brief:
//   * Non-blocking. The firmware must keep running the display diagnostics with
//     no terminal attached, so nothing here may wait for a reader.
//   * Bounded input. The line buffer is fixed-size and overlong input is
//     rejected, not truncated (engine/command.cpp).
//   * Must not distort the benchmark. Periodic output is suppressed while the
//     benchmark is running, and all output goes through a non-blocking write.
#ifndef LUMEN_FW_CONSOLE_H
#define LUMEN_FW_CONSOLE_H

#include <cstdint>

namespace lumen {
namespace diag {

void console_init();

// Drain any pending input and act on complete lines. Returns the number of
// commands executed, which is 0 in the overwhelmingly common case.
int console_poll();

// Periodic unsolicited output: a one-line heartbeat, and the clock report the
// brief asks for. Suppressed while the benchmark is running.
void console_periodic(std::uint32_t now_ms);

// Print the banner and the boot-time summary.
void console_banner();

// Print the full consolidated report (the `report` command).
void console_report();

// True if a host has opened the CDC port. Used only to decide whether to print
// the banner again on reconnect; nothing is gated on it.
bool console_connected();

}  // namespace diag
}  // namespace lumen

#endif  // LUMEN_FW_CONSOLE_H
