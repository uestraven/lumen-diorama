// SPDX-License-Identifier: MIT
#include "lumen/storage.h"

#include "lumen/checksum.h"

namespace lumen {
namespace storage {
namespace {

constexpr char kHex[] = "0123456789ABCDEF";

// Guard: run_test must leave the card untouched if it cannot proceed, so every
// early return happens before write_new() is attempted.

}  // namespace

const char* status_name(Status s) {
    switch (s) {
        case Status::kOk: return "OK";
        case Status::kNoCard: return "NO_CARD";
        case Status::kMountFailed: return "MOUNT_FAILED";
        case Status::kAlreadyExists: return "ALREADY_EXISTS";
        case Status::kWriteFailed: return "WRITE_FAILED";
        case Status::kReadFailed: return "READ_FAILED";
        case Status::kShortRead: return "SHORT_READ";
        case Status::kChecksumMismatch: return "CHECKSUM_MISMATCH";
        case Status::kRemoveFailed: return "REMOVE_FAILED";
        case Status::kUnsupported: return "UNSUPPORTED";
        case Status::kBadArguments: return "BAD_ARGUMENTS";
    }
    return "UNKNOWN";
}

std::size_t make_payload(void* buf, std::size_t cap, std::uint32_t seed) {
    if (buf == nullptr || cap == 0) {
        return 0;
    }
    const std::size_t n = cap < kPayloadBytes ? cap : kPayloadBytes;
    std::uint8_t* p = static_cast<std::uint8_t*>(buf);
    std::uint32_t x = seed ? seed : 0x5EEDu;
    for (std::size_t i = 0; i < n; ++i) {
        // xorshift32, so the payload is high-entropy enough that a stuck data
        // line or a partially written sector shows up in the checksum.
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        p[i] = static_cast<std::uint8_t>(x & 0xFFu);
    }
    return n;
}

int make_diagnostic_filename(char* buf, int cap, std::uint32_t unique) {
    // "/LUMEN" + 8 hex digits + ".DAT" + NUL == 20 bytes.
    const int needed = 1 + 5 + 8 + 4 + 1;
    if (buf == nullptr || cap < needed) {
        return 0;
    }
    int n = 0;
    buf[n++] = '/';
    buf[n++] = 'L';
    buf[n++] = 'U';
    buf[n++] = 'M';
    buf[n++] = 'E';
    buf[n++] = 'N';
    for (int shift = 28; shift >= 0; shift -= 4) {
        buf[n++] = kHex[(unique >> shift) & 0xFu];
    }
    buf[n++] = '.';
    buf[n++] = 'D';
    buf[n++] = 'A';
    buf[n++] = 'T';
    buf[n] = '\0';
    return n;
}

TestReport run_test(Backend& backend, std::uint32_t unique, void* scratch,
                    std::size_t scratch_len) {
    TestReport r;

    if (scratch == nullptr || scratch_len < 2 * kPayloadBytes) {
        r.status = Status::kBadArguments;
        return r;
    }
    if (make_diagnostic_filename(r.path, kMaxPathLen, unique) == 0) {
        r.status = Status::kBadArguments;
        return r;
    }

    // A missing card is an expected outcome, not a failure: P13 requires the
    // device to work without one.
    if (!backend.card_present()) {
        r.status = Status::kNoCard;
        return r;
    }
    r.card_present = true;

    const Status mounted = backend.mount();
    if (mounted != Status::kOk) {
        r.status = Status::kMountFailed;
        return r;
    }
    r.mounted = true;

    // Never overwrite. If the name is taken, stop and report; the caller can
    // retry with a different unique value.
    if (backend.exists(r.path)) {
        r.status = Status::kAlreadyExists;
        backend.unmount();
        return r;
    }

    std::uint8_t* out = static_cast<std::uint8_t*>(scratch);
    std::uint8_t* back = out + kPayloadBytes;
    const std::size_t n = make_payload(out, kPayloadBytes, unique);
    r.bytes = n;
    r.crc_written = crc32(out, n);

    const Status wrote = backend.write_new(r.path, out, n);
    if (wrote != Status::kOk) {
        r.status = Status::kWriteFailed;
        backend.unmount();
        return r;
    }
    r.wrote = true;

    std::size_t got = 0;
    const Status read = backend.read(r.path, back, kPayloadBytes, &got);
    if (read != Status::kOk) {
        r.status = Status::kReadFailed;
        // Still clean up the file we created.
        if (backend.remove(r.path) == Status::kOk) {
            r.removed = true;
        }
        backend.unmount();
        return r;
    }
    r.read_back = true;

    if (got != n) {
        r.status = Status::kShortRead;
        if (backend.remove(r.path) == Status::kOk) {
            r.removed = true;
        }
        backend.unmount();
        return r;
    }

    r.crc_read = crc32(back, got);
    r.checksum_ok = (r.crc_read == r.crc_written);

    // Remove only the file this test created, whatever the verification result.
    const Status removed = backend.remove(r.path);
    r.removed = (removed == Status::kOk);

    if (!r.checksum_ok) {
        r.status = Status::kChecksumMismatch;
    } else if (!r.removed) {
        r.status = Status::kRemoveFailed;
    } else {
        r.status = Status::kOk;
    }

    backend.unmount();
    return r;
}

}  // namespace storage
}  // namespace lumen
