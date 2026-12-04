#include "ui/Fuzzy.hpp"

#include "ui/ClipText.hpp"

#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace copyclip::ui {

std::u32string fold_text(std::string_view text, CaseFold fold) {
    std::u32string folded;
    folded.reserve(text.size());
    FlatReader reader{text};
    while (const auto code_point = reader.next()) {
        folded.push_back(fold(code_point->value));
    }
    return folded;
}

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters): query/text read clearly.
Match find_match(std::u32string_view query, std::u32string_view text) {
    if (query.empty()) {
        return {.quality = MatchQuality::Substring, .hits = {}};
    }
    std::vector<std::size_t> hits;
    for (std::size_t at = text.find(query); at != std::u32string_view::npos;
         at = text.find(query, at + query.size())) {
        for (std::size_t offset = 0; offset < query.size(); ++offset) {
            hits.push_back(at + offset);
        }
    }
    if (!hits.empty()) {
        return {.quality = MatchQuality::Substring, .hits = std::move(hits)};
    }
    std::u32string_view wanted = query;
    for (std::size_t at = 0; const char32_t code_point : text) {
        if (code_point == wanted.front()) {
            hits.push_back(at);
            wanted.remove_prefix(1);
            if (wanted.empty()) {
                return {.quality = MatchQuality::Subsequence, .hits = std::move(hits)};
            }
        }
        ++at;
    }
    return {.quality = MatchQuality::None, .hits = {}};
}

std::vector<ByteRange> hit_ranges(std::string_view shown, std::span<const std::size_t> hits,
                                  std::size_t limit) {
    std::vector<ByteRange> ranges;
    FlatReader reader{shown};
    auto hit = hits.begin();
    for (std::size_t index = 0; hit != hits.end() && (limit == 0 || index < limit); ++index) {
        const auto code_point = reader.next();
        if (!code_point) {
            break;
        }
        if (index != *hit) {
            continue;
        }
        ++hit;
        if (!ranges.empty() && ranges.back().end == code_point->begin) {
            ranges.back().end = code_point->end;
        } else {
            ranges.push_back({.begin = code_point->begin, .end = code_point->end});
        }
    }
    return ranges;
}

} // namespace copyclip::ui
