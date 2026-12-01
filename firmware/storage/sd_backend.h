// SPDX-License-Identifier: MIT
// Project LUMEN - storage::Backend over the SPI SD driver.
//
// Read paths are real; write paths report kUnsupported. See sd_card.h for why
// the filesystem write path is deferred to sub-milestone M0-F.
#ifndef LUMEN_FW_SD_BACKEND_H
#define LUMEN_FW_SD_BACKEND_H

#include "lumen/storage.h"

namespace lumen {
namespace fwstorage {

// The single process-wide backend instance.
storage::Backend& backend();

// True when the backend can actually run the full read/write test. False in M0,
// so the console reports the test as deferred rather than as failed.
bool read_write_supported();

// Why not, in one line, for the serial report.
const char* read_write_unsupported_reason();

}  // namespace fwstorage
}  // namespace lumen

#endif  // LUMEN_FW_SD_BACKEND_H
