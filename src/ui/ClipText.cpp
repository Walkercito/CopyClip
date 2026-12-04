#include "ui/ClipText.hpp"

#include <algorithm>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace copyclip::ui {

namespace {

// The single ellipsis character (U+2026) appended to a truncated preview.
constexpr std::string_view kEllipsis{"…"};

// U+FFFD (REPLACEMENT CHARACTER), which stands in for every malformed byte.
constexpr char32_t kReplacementCodePoint = 0xFFFDU;
constexpr std::string_view kReplacement{"\xEF\xBF\xBD"};

constexpr std::string_view kAsciiWhitespace{" \t\n\r\f\v"};

// Structural whitespace makes the flattened preview hide something (line breaks,
// tab layout), so the card should offer to expand even when it fits the limit.
constexpr std::string_view kStructuralWhitespace{"\n\r\t"};

constexpr char32_t kMaxCodePoint = 0x10FFFFU;
constexpr char32_t kFirstSurrogate = 0xD800U;
constexpr char32_t kLastSurrogate = 0xDFFFU;

// Classification of a UTF-8 lead byte: `length` is the encoded sequence length (1
// for ASCII) or 0 for an invalid lead (a stray continuation byte or 0xF8+).
// `min_code_point` is the smallest value the sequence may legally encode (used to
// reject overlong forms); `initial_bits` are the lead byte's payload bits.
struct LeadByte {
    std::size_t length;
    char32_t min_code_point;
    char32_t initial_bits;
};

[[nodiscard]] LeadByte classify_lead(unsigned char lead) {
    if (lead < 0x80U) {
        return {1, 0U, lead};
    }
    if ((lead & 0xE0U) == 0xC0U) {
        return {2, 0x80U, static_cast<char32_t>(lead & 0x1FU)};
    }
    if ((lead & 0xF0U) == 0xE0U) {
        return {3, 0x800U, static_cast<char32_t>(lead & 0x0FU)};
    }
    if ((lead & 0xF8U) == 0xF0U) {
        return {4, 0x10000U, static_cast<char32_t>(lead & 0x07U)};
    }
    return {0, 0U, 0U};
}

struct Decoded {
    char32_t value;
    std::size_t length;
};

// The code point encoded at the start of non-empty `text`, or nullopt when those
// bytes are malformed: truncated, overlong, a UTF-16 surrogate, or past U+10FFFF.
[[nodiscard]] std::optional<Decoded> decode(std::string_view text) {
    const LeadByte info = classify_lead(static_cast<unsigned char>(text.front()));
    if (info.length == 0 || info.length > text.size()) {
        return std::nullopt;
    }
    char32_t code_point = info.initial_bits;
    for (const char byte : text.substr(1, info.length - 1)) {
        const auto continuation = static_cast<unsigned char>(byte);
        if ((continuation & 0xC0U) != 0x80U) {
            return std::nullopt;
        }
        code_point = static_cast<char32_t>((code_point << 6U) | (continuation & 0x3FU));
    }
    if (code_point < info.min_code_point || code_point > kMaxCodePoint ||
        (code_point >= kFirstSurrogate && code_point <= kLastSurrogate)) {
        return std::nullopt;
    }
    return Decoded{.value = code_point, .length = info.length};
}

} // namespace

std::string make_valid_utf8(std::string_view text) {
    std::string out;
    out.reserve(text.size());
    for (std::size_t pos = 0; pos < text.size();) {
        if (const auto decoded = decode(text.substr(pos))) {
            out.append(text.substr(pos, decoded->length));
            pos += decoded->length;
        } else {
            // Resync one byte at a time, as the standard advises.
            out.append(kReplacement);
            ++pos;
        }
    }
    return out;
}

std::optional<FlatCodePoint> FlatReader::next() {
    const std::size_t run = at_;
    at_ = std::min(text_.find_first_not_of(kAsciiWhitespace, run), text_.size());
    const std::string_view gap = text_.substr(run, at_ - run);
    structure_ = structure_ || gap.find_first_of(kStructuralWhitespace) != std::string_view::npos;
    if (at_ == text_.size()) {
        return std::nullopt;
    }
    const bool leading = run == 0;
    if (!gap.empty() && !leading) {
        return FlatCodePoint{.value = U' ', .begin = run, .end = at_};
    }
    const auto decoded = decode(text_.substr(at_));
    const FlatCodePoint code_point =
        decoded ? FlatCodePoint{.value = decoded->value, .begin = at_, .end = at_ + decoded->length}
                : FlatCodePoint{.value = kReplacementCodePoint, .begin = at_, .end = at_ + 1};
    at_ = code_point.end;
    return code_point;
}

Preview make_preview(std::string_view content, std::size_t max_code_points) {
    // Work on a UTF-8-valid copy so the preview can't carry binary into a GtkLabel.
    const std::string safe = make_valid_utf8(content);
    std::string text;
    FlatReader reader{safe};
    for (std::size_t shown = 0; const auto code_point = reader.next(); ++shown) {
        if (shown == max_code_points && max_code_points != 0) {
            text.append(kEllipsis);
            return {.text = std::move(text), .truncated = true};
        }
        if (code_point->value == U' ') {
            text.push_back(' ');
        } else {
            text.append(safe, code_point->begin, code_point->end - code_point->begin);
        }
    }
    return {.text = std::move(text), .truncated = reader.flattened_structure()};
}

} // namespace copyclip::ui
