#pragma once

// Fuzzy matching for the search box — no GTK, so it unit-tests headless. A clip
// matches when every character of the query appears in its text in order (not
// necessarily adjacent), ignoring case: "spng" still finds "screenshot.png".
// That forgiveness lets a long clip match almost any query by scattered letters,
// so a match is also ranked: the query found as one contiguous run outranks the
// same characters strewn across the text.

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace copyclip::ui {

// How a text answers a search query, best first — so comparing two values with <
// ranks them.
enum class MatchQuality : std::uint8_t {
    Substring,   // the query appears as one contiguous run
    Subsequence, // the query's characters appear in order, with gaps between them
    None,        // the text does not match
};

// Maps one code point to the form it is compared in.
using CaseFold = char32_t (*)(char32_t);

// `text` read as one line, the way its card preview shows it (see FlatReader),
// each code point folded: the form a query and a clip take to be compared.
[[nodiscard]] std::u32string fold_text(std::string_view text, CaseFold fold);

struct Match {
    MatchQuality quality;
    std::vector<std::size_t> hits; // ascending code point indices to highlight
};

// How folded `text` answers folded `query`. The hits are every verbatim
// occurrence, else the in-order characters of the subsequence. An empty query is
// a substring of any text, with nothing to highlight.
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters): query/text read clearly.
[[nodiscard]] Match find_match(std::u32string_view query, std::u32string_view text);

struct ByteRange {
    std::size_t begin;
    std::size_t end;
};

// Where the code points at `hits` sit in `shown`, a text that fold_text reads the
// same way as the one matched. Adjacent hits merge into one range. Hits at or
// past `limit` code points are dropped (0: no limit), so the ellipsis that ends a
// cut preview is never painted.
[[nodiscard]] std::vector<ByteRange>
hit_ranges(std::string_view shown, std::span<const std::size_t> hits, std::size_t limit);

} // namespace copyclip::ui
