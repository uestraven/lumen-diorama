// SPDX-License-Identifier: MIT
// microSD diagnostic policy, driven against a mock card.
//
// The cases that matter most are the ones the owner is most likely to hit and
// that we cannot reproduce on hardware during M0: no card fitted, a card whose
// filesystem will not mount, and a card that already holds a file with the
// chosen name.
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "lumen/checksum.h"
#include "lumen/storage.h"
#include "lumen_test.h"

using namespace lumen;
using namespace lumen::storage;

namespace {

class MockCard : public Backend {
  public:
    // Injectable behaviour.
    bool present = true;
    bool mount_ok = true;
    bool write_ok = true;
    bool read_ok = true;
    bool remove_ok = true;
    bool corrupt_on_read = false;
    bool short_read = false;

    // Observed behaviour.
    int mount_calls = 0;
    int unmount_calls = 0;
    int write_calls = 0;
    int remove_calls = 0;
    bool is_mounted = false;
    std::vector<std::string> removed_paths;
    std::map<std::string, std::vector<std::uint8_t>> files;

    bool card_present() override { return present; }

    Status mount() override {
        ++mount_calls;
        if (!mount_ok) {
            return Status::kMountFailed;
        }
        is_mounted = true;
        return Status::kOk;
    }

    void unmount() override {
        ++unmount_calls;
        is_mounted = false;
    }

    bool exists(const char* path) override { return files.count(path) != 0; }

    Status write_new(const char* path, const void* data, std::size_t len) override {
        ++write_calls;
        if (!write_ok) {
            return Status::kWriteFailed;
        }
        // The mock enforces the same no-overwrite contract the real driver must.
        if (files.count(path) != 0) {
            return Status::kAlreadyExists;
        }
        const std::uint8_t* p = static_cast<const std::uint8_t*>(data);
        files[path] = std::vector<std::uint8_t>(p, p + len);
        return Status::kOk;
    }

    Status read(const char* path, void* buf, std::size_t cap, std::size_t* out_len) override {
        if (!read_ok) {
            return Status::kReadFailed;
        }
        auto it = files.find(path);
        if (it == files.end()) {
            return Status::kReadFailed;
        }
        std::size_t n = it->second.size();
        if (n > cap) {
            n = cap;
        }
        if (short_read && n > 0) {
            --n;
        }
        std::memcpy(buf, it->second.data(), n);
        if (corrupt_on_read && n > 0) {
            static_cast<std::uint8_t*>(buf)[n / 2] ^= 0x01;
        }
        *out_len = n;
        return Status::kOk;
    }

    Status remove(const char* path) override {
        ++remove_calls;
        if (!remove_ok) {
            return Status::kRemoveFailed;
        }
        removed_paths.push_back(path);
        files.erase(path);
        return Status::kOk;
    }

    bool capacity_bytes(std::uint64_t* out) override {
        *out = 8ull * 1024 * 1024 * 1024;
        return true;
    }
};

std::vector<std::uint8_t> scratch_buffer() {
    return std::vector<std::uint8_t>(2 * kPayloadBytes, 0);
}

}  // namespace

LUMEN_TEST(storage, status_names_are_all_distinct_and_non_empty) {
    const Status all[] = {Status::kOk,          Status::kNoCard,
                          Status::kMountFailed, Status::kAlreadyExists,
                          Status::kWriteFailed, Status::kReadFailed,
                          Status::kShortRead,   Status::kChecksumMismatch,
                          Status::kRemoveFailed, Status::kUnsupported,
                          Status::kBadArguments};
    for (std::size_t i = 0; i < sizeof(all) / sizeof(all[0]); ++i) {
        CHECK(status_name(all[i]) != nullptr);
        CHECK_GT(static_cast<int>(std::strlen(status_name(all[i]))), 0);
        for (std::size_t j = i + 1; j < sizeof(all) / sizeof(all[0]); ++j) {
            CHECK_NE(std::string(status_name(all[i])), std::string(status_name(all[j])));
        }
    }
}

LUMEN_TEST(storage, filename_shape_is_unique_and_8_3_compatible) {
    char a[kMaxPathLen];
    char b[kMaxPathLen];
    CHECK_EQ(make_diagnostic_filename(a, kMaxPathLen, 0x12345678u), 18);
    CHECK_STREQ(a, "/LUMEN12345678.DAT");
    CHECK_EQ(make_diagnostic_filename(b, kMaxPathLen, 0x9ABCDEF0u), 18);
    CHECK_STREQ(b, "/LUMEN9ABCDEF0.DAT");
    CHECK_NE(std::string(a), std::string(b));
    // Zero is a legal unique value.
    CHECK_EQ(make_diagnostic_filename(a, kMaxPathLen, 0), 18);
    CHECK_STREQ(a, "/LUMEN00000000.DAT");
}

LUMEN_TEST(storage, filename_rejects_small_buffers) {
    char buf[8] = {};
    CHECK_EQ(make_diagnostic_filename(buf, 8, 1), 0);
    CHECK_EQ(make_diagnostic_filename(buf, 0, 1), 0);
    CHECK_EQ(make_diagnostic_filename(nullptr, 64, 1), 0);
    // Nothing was written.
    CHECK_EQ(static_cast<int>(buf[0]), 0);
}

LUMEN_TEST(storage, payload_is_deterministic_and_high_entropy) {
    std::vector<std::uint8_t> a(kPayloadBytes);
    std::vector<std::uint8_t> b(kPayloadBytes);
    CHECK_EQ(make_payload(a.data(), a.size(), 7), kPayloadBytes);
    CHECK_EQ(make_payload(b.data(), b.size(), 7), kPayloadBytes);
    CHECK(a == b);
    // A different seed gives different bytes.
    CHECK_EQ(make_payload(b.data(), b.size(), 8), kPayloadBytes);
    CHECK_FALSE(a == b);
    // Not a constant fill: a stuck bus would otherwise pass the checksum.
    int distinct = 0;
    bool seen[256] = {};
    for (std::uint8_t v : a) {
        if (!seen[v]) {
            seen[v] = true;
            ++distinct;
        }
    }
    CHECK_GT(distinct, 200);
}

LUMEN_TEST(storage, payload_respects_a_small_capacity) {
    std::vector<std::uint8_t> small(16, 0xEE);
    CHECK_EQ(make_payload(small.data(), 16, 1), 16u);
    CHECK_EQ(make_payload(nullptr, 16, 1), 0u);
    std::uint8_t one = 0;
    CHECK_EQ(make_payload(&one, 0, 1), 0u);
}

// --- Happy path -----------------------------------------------------------

LUMEN_TEST(storage, successful_round_trip) {
    MockCard card;
    auto scratch = scratch_buffer();
    const TestReport r = run_test(card, 0xA1B2C3D4u, scratch.data(), scratch.size());

    CHECK(r.status == Status::kOk);
    CHECK(r.card_present);
    CHECK(r.mounted);
    CHECK(r.wrote);
    CHECK(r.read_back);
    CHECK(r.checksum_ok);
    CHECK(r.removed);
    CHECK_EQ(r.bytes, kPayloadBytes);
    CHECK_EQ(r.crc_written, r.crc_read);
    CHECK_STREQ(r.path, "/LUMENA1B2C3D4.DAT");

    // The card is left exactly as it was found, and unmounted.
    CHECK(card.files.empty());
    CHECK_EQ(card.unmount_calls, 1);
    CHECK_FALSE(card.is_mounted);
    CHECK_EQ(card.removed_paths.size(), 1u);
    CHECK_EQ(card.removed_paths[0], std::string("/LUMENA1B2C3D4.DAT"));
}

LUMEN_TEST(storage, checksum_matches_an_independent_calculation) {
    MockCard card;
    auto scratch = scratch_buffer();
    // Capture what was written before it is removed.
    std::vector<std::uint8_t> expected(kPayloadBytes);
    make_payload(expected.data(), expected.size(), 0x5A5A5A5Au);
    const TestReport r = run_test(card, 0x5A5A5A5Au, scratch.data(), scratch.size());
    CHECK(r.status == Status::kOk);
    CHECK_EQ(r.crc_written, crc32(expected.data(), expected.size()));
}

// --- Missing card ---------------------------------------------------------

LUMEN_TEST(storage, no_card_is_reported_without_touching_the_card) {
    MockCard card;
    card.present = false;
    auto scratch = scratch_buffer();
    const TestReport r = run_test(card, 1, scratch.data(), scratch.size());

    CHECK(r.status == Status::kNoCard);
    CHECK_FALSE(r.card_present);
    CHECK_FALSE(r.mounted);
    CHECK_FALSE(r.wrote);
    // Nothing was attempted: no mount, no write, no remove.
    CHECK_EQ(card.mount_calls, 0);
    CHECK_EQ(card.write_calls, 0);
    CHECK_EQ(card.remove_calls, 0);
    // The path is still reported so the log can say what it would have used.
    CHECK_STREQ(r.path, "/LUMEN00000001.DAT");
}

LUMEN_TEST(storage, mount_failure_is_reported_and_nothing_is_written) {
    MockCard card;
    card.mount_ok = false;
    auto scratch = scratch_buffer();
    const TestReport r = run_test(card, 2, scratch.data(), scratch.size());
    CHECK(r.status == Status::kMountFailed);
    CHECK(r.card_present);
    CHECK_FALSE(r.mounted);
    CHECK_EQ(card.write_calls, 0);
    CHECK_EQ(card.remove_calls, 0);
    CHECK(card.files.empty());
}

// --- Never overwrite ------------------------------------------------------

LUMEN_TEST(storage, existing_file_is_never_overwritten) {
    MockCard card;
    const std::string path = "/LUMEN0000000F.DAT";
    const std::vector<std::uint8_t> precious = {'k', 'e', 'e', 'p', ' ', 'm', 'e'};
    card.files[path] = precious;

    auto scratch = scratch_buffer();
    const TestReport r = run_test(card, 0xFu, scratch.data(), scratch.size());

    CHECK(r.status == Status::kAlreadyExists);
    CHECK_FALSE(r.wrote);
    CHECK_EQ(card.write_calls, 0);
    CHECK_EQ(card.remove_calls, 0);
    // The pre-existing file is untouched, byte for byte.
    CHECK(card.files[path] == precious);
    CHECK_EQ(card.unmount_calls, 1);
}

LUMEN_TEST(storage, unrelated_files_are_left_alone) {
    MockCard card;
    card.files["/HOLIDAY.JPG"] = {1, 2, 3};
    card.files["/NOTES.TXT"] = {4, 5};
    auto scratch = scratch_buffer();
    const TestReport r = run_test(card, 0x1234u, scratch.data(), scratch.size());
    CHECK(r.status == Status::kOk);
    CHECK_EQ(card.files.size(), 2u);
    CHECK(card.files.count("/HOLIDAY.JPG") == 1);
    CHECK(card.files.count("/NOTES.TXT") == 1);
    // Exactly one removal, and it was our own file.
    CHECK_EQ(card.removed_paths.size(), 1u);
    CHECK_EQ(card.removed_paths[0], std::string("/LUMEN00001234.DAT"));
}

// --- Failure modes --------------------------------------------------------

LUMEN_TEST(storage, write_failure_is_reported) {
    MockCard card;
    card.write_ok = false;
    auto scratch = scratch_buffer();
    const TestReport r = run_test(card, 3, scratch.data(), scratch.size());
    CHECK(r.status == Status::kWriteFailed);
    CHECK_FALSE(r.wrote);
    CHECK(card.files.empty());
    CHECK_EQ(card.unmount_calls, 1);
}

LUMEN_TEST(storage, read_failure_still_cleans_up) {
    MockCard card;
    card.read_ok = false;
    auto scratch = scratch_buffer();
    const TestReport r = run_test(card, 4, scratch.data(), scratch.size());
    CHECK(r.status == Status::kReadFailed);
    CHECK(r.wrote);
    CHECK_FALSE(r.read_back);
    // The file we created must not be left behind.
    CHECK(r.removed);
    CHECK(card.files.empty());
}

LUMEN_TEST(storage, short_read_is_detected) {
    MockCard card;
    card.short_read = true;
    auto scratch = scratch_buffer();
    const TestReport r = run_test(card, 5, scratch.data(), scratch.size());
    CHECK(r.status == Status::kShortRead);
    CHECK(r.read_back);
    CHECK_FALSE(r.checksum_ok);
    CHECK(r.removed);
    CHECK(card.files.empty());
}

LUMEN_TEST(storage, single_bit_corruption_is_detected) {
    MockCard card;
    card.corrupt_on_read = true;
    auto scratch = scratch_buffer();
    const TestReport r = run_test(card, 6, scratch.data(), scratch.size());
    CHECK(r.status == Status::kChecksumMismatch);
    CHECK(r.read_back);
    CHECK_FALSE(r.checksum_ok);
    CHECK_NE(r.crc_written, r.crc_read);
    // Clean-up happens even when verification fails.
    CHECK(r.removed);
    CHECK(card.files.empty());
}

LUMEN_TEST(storage, remove_failure_is_reported_but_data_verified) {
    MockCard card;
    card.remove_ok = false;
    auto scratch = scratch_buffer();
    const TestReport r = run_test(card, 7, scratch.data(), scratch.size());
    CHECK(r.status == Status::kRemoveFailed);
    CHECK(r.checksum_ok);
    CHECK_FALSE(r.removed);
    // The file is still there; the report tells the owner its name so they can
    // delete it themselves.
    CHECK_EQ(card.files.size(), 1u);
    CHECK_STREQ(r.path, "/LUMEN00000007.DAT");
}

// --- Argument validation --------------------------------------------------

LUMEN_TEST(storage, rejects_a_null_or_small_scratch_buffer) {
    MockCard card;
    std::vector<std::uint8_t> tiny(kPayloadBytes, 0);
    const TestReport a = run_test(card, 1, nullptr, 0);
    CHECK(a.status == Status::kBadArguments);
    const TestReport b = run_test(card, 1, tiny.data(), tiny.size());
    CHECK(b.status == Status::kBadArguments);
    // No card operations were attempted.
    CHECK_EQ(card.mount_calls, 0);
    CHECK_EQ(card.write_calls, 0);
}

LUMEN_TEST(storage, repeated_runs_are_idempotent) {
    // Running the test twice with the same unique value must succeed both
    // times, because the first run removed its own file.
    MockCard card;
    auto scratch = scratch_buffer();
    for (int i = 0; i < 5; ++i) {
        const TestReport r = run_test(card, 0xCAFEu, scratch.data(), scratch.size());
        CHECK(r.status == Status::kOk);
        CHECK(card.files.empty());
    }
    CHECK_EQ(card.unmount_calls, 5);
}
