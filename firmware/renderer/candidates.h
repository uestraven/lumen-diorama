// SPDX-License-Identifier: MIT
// Project LUMEN - the M1-A artistic candidates.
//
// Three backgrounds for the same composition, all three linked into one
// firmware so the owner compares them by typing one command with no reflash
// between - which removes any doubt about the comparison being fair.
//
//   A   240 x 240 indexed 8bpp, 251-entry palette, drawn at exact 2x
//   B   480 x 480 raw RGB565, 1:1
//   C   480 x 480 raw RGB565, 1:1
//
// Each is composed ONCE, band by band through the staging buffer, and then held
// indefinitely. Nothing redraws a stationary background, so the panel shows a
// frozen image and `fbhash` can prove it.
//
// NO LABELS. Nothing is drawn over the artwork - no mode name, no border, no
// diagnostic text. The owner is judging the picture, and anything added to it
// is a thumb on the scale. Everything the owner needs to know arrives over
// serial instead.
//
// THE ARTWORK IS NOT APPROVED. These are preliminary backgrounds accepted for
// physical comparison only; the art agent has recorded that they are
// BOX-resampled from generated source illustrations rather than natively
// authored, so the strict native-authorship requirement is NOT met. See
// assets/m1a_review/README.md.
#ifndef LUMEN_FW_CANDIDATES_H
#define LUMEN_FW_CANDIDATES_H

#include <cstdint>

#include "lumen/asset_image.h"

namespace lumen {
namespace fb {

enum class Candidate : int {
    kNone = 0,
    kA,
    kB,
    kC,
};

constexpr int kCandidateCount = 3;

const char* candidate_name(Candidate c);

// One line describing the approach, for the serial report. Never drawn.
const char* candidate_description(Candidate c);

// Is the candidate's artwork linked into this build?
//
// Always true in a build with assets; the check exists so a build without them
// says so plainly instead of rendering whatever happens to be at that address.
bool candidate_available(Candidate c);

// The image, for reporting its dimensions, format and flash footprint.
const AssetImage& candidate_image(Candidate c);

// Flash bytes the candidate's blob occupies, including its 8-byte header.
std::uint32_t candidate_flash_bytes(Candidate c);

// Compose the candidate's background across the whole panel, once, band by band
// through the staging buffer, and return the microseconds spent writing to the
// framebuffer. Returns 0 if the candidate is unavailable.
//
// The staged path is used rather than writing straight into the framebuffer for
// the same reason the rest of the renderer uses it: the scanout is reading
// continuously, and a direct full-screen write would be visible sweeping down
// the panel as it happened. The switch should look like a cut, not a wipe.
std::uint32_t candidate_render(Candidate c);

}  // namespace fb
}  // namespace lumen

#endif  // LUMEN_FW_CANDIDATES_H
