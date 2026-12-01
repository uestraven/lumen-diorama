// SPDX-License-Identifier: MIT
// Project LUMEN - the non-destructive microSD diagnostic.
//
// The policy decisions live here, behind an injected Backend, so they can be
// tested on the host against a mock card - including the "no card fitted" case
// the owner is most likely to hit. The policy is deliberately conservative:
//
//   * the card is never formatted,
//   * an existing file is never overwritten; if the chosen name is already
//     taken the test reports kAlreadyExists and stops,
//   * only the file this test created is removed,
//   * a missing card is a normal, non-fatal outcome.
#ifndef LUMEN_STORAGE_H
#define LUMEN_STORAGE_H

#include <cstddef>
#include <cstdint>

namespace lumen {
namespace storage {

enum class Status {
    kOk,
    kNoCard,
    kMountFailed,
    kAlreadyExists,
    kWriteFailed,
    kReadFailed,
    kShortRead,
    kChecksumMismatch,
    kRemoveFailed,
    kUnsupported,   // no storage driver built into this firmware
    kBadArguments,
};

const char* status_name(Status s);

// Size of the diagnostic payload. Small enough to keep the test quick and the
// scratch buffer affordable against a 450 KiB framebuffer, large enough to span
// several filesystem sectors.
constexpr std::size_t kPayloadBytes = 2048;

// Longest filename the diagnostic generates, including NUL.
constexpr int kMaxPathLen = 32;

class Backend {
  public:
    virtual ~Backend() = default;

    // Card detection. There is no card-detect pin on this board (see
    // docs/hardware/HARDWARE_REFERENCE.md), so an implementation reports
    // presence by attempting initialisation.
    virtual bool card_present() = 0;

    virtual Status mount() = 0;
    virtual void unmount() = 0;

    virtual bool exists(const char* path) = 0;

    // Must fail rather than truncate if `path` already exists.
    virtual Status write_new(const char* path, const void* data, std::size_t len) = 0;

    virtual Status read(const char* path, void* buf, std::size_t cap,
                        std::size_t* out_len) = 0;

    virtual Status remove(const char* path) = 0;

    // Card capacity in bytes; false if unavailable.
    virtual bool capacity_bytes(std::uint64_t* out) = 0;
};

struct TestReport {
    Status status = Status::kUnsupported;
    bool card_present = false;
    bool mounted = false;
    bool wrote = false;
    bool read_back = false;
    bool checksum_ok = false;
    bool removed = false;
    std::size_t bytes = 0;
    std::uint32_t crc_written = 0;
    std::uint32_t crc_read = 0;
    char path[kMaxPathLen] = {};
};

// Fill `buf` with the deterministic diagnostic payload. Returns the number of
// bytes written, which is min(cap, kPayloadBytes).
std::size_t make_payload(void* buf, std::size_t cap, std::uint32_t seed);

// Build a uniquely-named diagnostic filename: "/LUMENxxxxxxxx.DAT", where the
// hex suffix comes from `unique`. The 8.3-compatible shape avoids depending on
// long-filename support in the filesystem driver. Returns the length written,
// or 0 if the buffer is too small.
int make_diagnostic_filename(char* buf, int cap, std::uint32_t unique);

// Run the full non-destructive test. `scratch` is used for both the written and
// the read-back copy and must be at least 2 * kPayloadBytes.
TestReport run_test(Backend& backend, std::uint32_t unique, void* scratch,
                    std::size_t scratch_len);

}  // namespace storage
}  // namespace lumen

#endif  // LUMEN_STORAGE_H
