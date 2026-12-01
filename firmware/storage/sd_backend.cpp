// SPDX-License-Identifier: MIT
#include "firmware/storage/sd_backend.h"

#include "firmware/storage/sd_card.h"

namespace lumen {
namespace fwstorage {
namespace {

class SdBackend final : public storage::Backend {
  public:
    bool card_present() override {
        if (sd::card_ready()) {
            return true;
        }
        // No card-detect pin exists, so presence is established by attempting
        // initialisation. This is a read-only sequence (CMD0/CMD8/ACMD41/CMD58/
        // CMD9/CMD10) and cannot modify the card.
        return sd::init_card(nullptr) == sd::InitResult::kOk;
    }

    storage::Status mount() override {
        // Mounting means bringing up a filesystem, which this firmware does not
        // do. Reported as unsupported rather than as a failure, so the console
        // can distinguish "the card is faulty" from "we did not build this".
        return storage::Status::kUnsupported;
    }

    void unmount() override {}

    bool exists(const char*) override { return false; }

    storage::Status write_new(const char*, const void*, std::size_t) override {
        return storage::Status::kUnsupported;
    }

    storage::Status read(const char*, void*, std::size_t, std::size_t*) override {
        return storage::Status::kUnsupported;
    }

    storage::Status remove(const char*) override { return storage::Status::kUnsupported; }

    bool capacity_bytes(std::uint64_t* out) override {
        if (out == nullptr || !sd::card_ready()) {
            return false;
        }
        *out = sd::card_info().capacity_bytes;
        return true;
    }
};

SdBackend g_backend;

}  // namespace

storage::Backend& backend() { return g_backend; }

bool read_write_supported() { return false; }

const char* read_write_unsupported_reason() {
    return "no filesystem driver in M0: block-level read-only SD support only "
           "(see firmware/storage/sd_card.h and docs/milestones/M0.md, M0-F)";
}

}  // namespace fwstorage
}  // namespace lumen
