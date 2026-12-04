#include "ui/Fuzzy.hpp"
#include "ui/ClipText.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace {

using copyclip::ui::find_match;
using copyclip::ui::fold_text;
using copyclip::ui::hit_ranges;
using copyclip::ui::make_preview;
using copyclip::ui::make_valid_utf8;
using copyclip::ui::MatchQuality;

char32_t ascii_fold(char32_t code_point) {
    return code_point >= U'A' && code_point <= U'Z'
               ? static_cast<char32_t>(code_point + U'a' - U'A')
               : code_point;
}

// Folds "İ" (two UTF-8 bytes) to "i" (one), the way GLib does.
char32_t dotted_capital_fold(char32_t code_point) {
    return code_point == U'İ' ? U'i' : ascii_fold(code_point);
}

char32_t keep_case(char32_t code_point) {
    return code_point;
}

MatchQuality quality(std::string_view query, std::string_view text) {
    return find_match(fold_text(query, ascii_fold), fold_text(text, ascii_fold)).quality;
}

// The highlight drawn under `text`: '^' for each painted byte, '.' elsewhere.
std::string marks(std::string_view query, std::string_view text,
                  copyclip::ui::CaseFold fold = ascii_fold) {
    const auto found = find_match(fold_text(query, fold), fold_text(text, fold));
    std::string drawn(text.size(), '.');
    for (const auto [begin, end] : hit_ranges(text, found.hits, 0)) {
        drawn.replace(begin, end - begin, end - begin, '^');
    }
    return drawn;
}

TEST(FuzzyTest, EmptyQueryMatchesAnything) {
    EXPECT_EQ(quality("", "anything"), MatchQuality::Substring);
    EXPECT_EQ(quality("", ""), MatchQuality::Substring);
}

TEST(FuzzyTest, ContiguousRunIsASubstringMatch) {
    EXPECT_EQ(quality("png", "screenshot.png"), MatchQuality::Substring);
    EXPECT_EQ(quality("hello", "hello"), MatchQuality::Substring);
    EXPECT_EQ(quality("ell", "hello"), MatchQuality::Substring);
}

TEST(FuzzyTest, ScatteredCharactersAreASubsequenceMatch) {
    EXPECT_EQ(quality("spng", "screenshot.png"), MatchQuality::Subsequence);
    EXPECT_EQ(quality("hlo", "hello"), MatchQuality::Subsequence);
    EXPECT_EQ(quality("dl", "download"), MatchQuality::Subsequence);
}

TEST(FuzzyTest, IsCaseInsensitive) {
    EXPECT_EQ(quality("PNG", "screenshot.png"), MatchQuality::Substring);
    EXPECT_EQ(quality("png", "SCREENSHOT.PNG"), MatchQuality::Substring);
    EXPECT_EQ(quality("SPNG", "screenshot.png"), MatchQuality::Subsequence);
}

TEST(FuzzyTest, RespectsOrderAndExhaustsQuery) {
    EXPECT_EQ(quality("gnp", "png"), MatchQuality::None);      // out of order
    EXPECT_EQ(quality("xyz", "hello"), MatchQuality::None);    // characters absent
    EXPECT_EQ(quality("helloo", "hello"), MatchQuality::None); // query longer than the match
}

TEST(FuzzyTest, SubstringOutranksSubsequence) {
    EXPECT_LT(MatchQuality::Substring, MatchQuality::Subsequence);
    EXPECT_LT(MatchQuality::Subsequence, MatchQuality::None);
}

// A long clip spells almost any query out of scattered letters; the clip that
// holds the query verbatim must still rank above it.
TEST(FuzzyTest, VerbatimClipOutranksLongClipWithScatteredLetters) {
    const auto scattered =
        quality("123soleil", "v1.2.3 changelog: fix the solver, release it later");
    const auto verbatim = quality("123soleil", "pass: 123Soleil!");
    EXPECT_EQ(scattered, MatchQuality::Subsequence);
    EXPECT_EQ(verbatim, MatchQuality::Substring);
    EXPECT_LT(verbatim, scattered);
}

// "é" is C3 A9; "Ã©" is C3 83 C2 A9, which holds those bytes in order.
TEST(FuzzyTest, ComparesCodePointsNotBytes) {
    EXPECT_EQ(quality("é", "Ã©"), MatchQuality::None);
    EXPECT_EQ(quality("日本", "日の本"), MatchQuality::Subsequence);
    EXPECT_EQ(marks("日本", "日の本"), "^^^...^^^");
}

TEST(FuzzyTest, MatchesAcrossFlattenedWhitespace) {
    EXPECT_EQ(quality("hello world", "hello\n\tworld"), MatchQuality::Substring);
    EXPECT_EQ(quality("a  b", "a b"), MatchQuality::Substring);
    EXPECT_EQ(marks("o w", "hello\n\tworld"), "....^^^^....");
}

TEST(FuzzyTest, FoldTextReadsLikeThePreview) {
    const std::string content{"  a\t\tb\n c  \x89"};
    const std::u32string folded = fold_text(content, keep_case);
    EXPECT_EQ(folded, U"a b c \uFFFD");
    EXPECT_EQ(make_preview(content, 0).text, "a b c \uFFFD");
}

TEST(FuzzyTest, HighlightFollowsAFoldThatChangesByteLength) {
    EXPECT_EQ(quality("ist", "İstanbul"), MatchQuality::None);
    EXPECT_EQ(marks("ist", "İstanbul", dotted_capital_fold), "^^^^.....");
}

TEST(FuzzyTest, MarksEveryVerbatimOccurrence) {
    EXPECT_EQ(marks("ab", "abxab"), "^^.^^");
    EXPECT_EQ(marks("PNG", "a.png"), "..^^^");
    EXPECT_EQ(marks("aa", "aaa"), "^^."); // occurrences do not overlap
}

TEST(FuzzyTest, MarksScatteredCharactersWithoutAVerbatimRun) {
    EXPECT_EQ(marks("hlo", "hello"), "^.^.^");
    EXPECT_EQ(marks("spng", "screenshot.png"), "^..........^^^");
}

TEST(FuzzyTest, MarksNothingWithoutAMatch) {
    EXPECT_EQ(marks("", "hello"), ".....");
    EXPECT_EQ(marks("xyz", "hello"), ".....");
    EXPECT_EQ(marks("gnp", "png"), "...");
}

TEST(FuzzyTest, HitRangesMapOntoSanitizedText) {
    const std::string shown = make_valid_utf8("\x89ok");
    const std::vector<std::size_t> hits{1, 2};
    const auto ranges = hit_ranges(shown, hits, 0);
    ASSERT_EQ(ranges.size(), 1U);
    EXPECT_EQ(ranges.front().begin, 3U);
    EXPECT_EQ(ranges.front().end, 5U);
}

TEST(FuzzyTest, HitRangesNeverPaintTheEllipsisOfACutPreview) {
    const std::string shown = make_preview("hello world", 5).text;
    const std::vector<std::size_t> past_the_cut{5, 6};
    EXPECT_TRUE(hit_ranges(shown, past_the_cut, 5).empty());

    const std::vector<std::size_t> straddling{4, 5};
    const auto ranges = hit_ranges(shown, straddling, 5);
    ASSERT_EQ(ranges.size(), 1U);
    EXPECT_EQ(ranges.front().begin, 4U);
    EXPECT_EQ(ranges.front().end, 5U);
}

} // namespace
