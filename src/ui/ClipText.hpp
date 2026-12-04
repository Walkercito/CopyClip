#pragma once

// Pure presentation helpers for clip content — no GTK, so they unit-test
// headless. Kept out of the widget code (which is hard to test) and in their own
// toolkit-free library.

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace copyclip::ui {

struct Preview {
    std::string text; // single-line, length-capped preview of the content
    bool truncated;   // true when the preview hides any of the original
};

// Build a single-line card preview: collapse every run of ASCII whitespace
// (including newlines and tabs) to one space, trim the ends, then cap to
// `max_code_points` UTF-8 code points with an ellipsis (cutting only on code-
// point boundaries). `truncated` is true when the preview omits something — the
// content ran past the limit, or it spanned multiple lines / used tabs — so the
// card knows to offer "Show all". A limit of 0 keeps the full flattened text.
// The returned text is always valid UTF-8 (see make_valid_utf8).
[[nodiscard]] Preview make_preview(std::string_view content, std::size_t max_code_points);

// A copy of `text` that is guaranteed valid UTF-8: every malformed byte or
// sequence (overlong, surrogate, out-of-range, truncated) is replaced with the
// Unicode replacement character U+FFFD. Pure (no GLib), so it stays headless-
// testable. Used to keep binary that slipped into a clip from reaching GTK's
// label/Pango, which rejects invalid UTF-8.
[[nodiscard]] std::string make_valid_utf8(std::string_view text);

// One code point of a text read as a single line, and the bytes [begin, end) of
// the source it stands for: a whole whitespace run for the space that replaces it.
struct FlatCodePoint {
    char32_t value;
    std::size_t begin;
    std::size_t end;
};

// Reads valid UTF-8 the way make_preview flattens it, so the n-th code point read
// is the n-th code point of the preview. A malformed byte reads as U+FFFD.
class FlatReader {
public:
    explicit FlatReader(std::string_view text) : text_{text} {}

    [[nodiscard]] std::optional<FlatCodePoint> next();

    // True once a line break or tab was flattened away.
    [[nodiscard]] bool flattened_structure() const { return structure_; }

private:
    std::string_view text_;
    std::size_t at_ = 0;
    bool structure_ = false;
};

} // namespace copyclip::ui
