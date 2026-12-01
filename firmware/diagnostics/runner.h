// SPDX-License-Identifier: MIT
// Project LUMEN - drives the display diagnostic sequence.
#ifndef LUMEN_FW_RUNNER_H
#define LUMEN_FW_RUNNER_H

#include <cstdint>

#include "lumen/diag_sequence.h"

namespace lumen {
namespace diag {

void runner_init();

// Advance the sequence and redraw if required. `dt_ms` is the real elapsed time
// since the last call.
void runner_tick(std::uint32_t dt_ms);

Sequencer& runner_sequencer();

// Force a specific test. Returns false for an unknown id.
bool runner_select(int test_id);
void runner_cycle();
void runner_pause();

// Name of the current test, for the serial log.
const char* runner_current_name();

// True while D06 is on screen, which is when the benchmark workload is the
// thing being drawn.
bool runner_on_workload_test();

}  // namespace diag
}  // namespace lumen

#endif  // LUMEN_FW_RUNNER_H
