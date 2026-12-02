#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "wincalc/wincalc.h"

using namespace wincalc;
using CompoundProduct::Diagnostic;
using CompoundProduct::Warning;

namespace
{
    const std::vector<Warning> all_warnings{Warning::OpaqueLayer,
                                            Warning::OpaquePane,
                                            Warning::OpaqueSubstrate,
                                            Warning::OpaqueLaminate,
                                            Warning::OpaqueLaminateLayer,
                                            Warning::OpaqueThickLayer,
                                            Warning::NoData,
                                            Warning::UnphysicalClamped,
                                            Warning::UnphysicalCoatingClamped,
                                            Warning::UnphysicalEmbeddedCoatingClamped,
                                            Warning::UnphysicalInterlayerClamped,
                                            Warning::InsensitiveCoatingSubstrateSide,
                                            Warning::InsensitiveEmbeddedCoatingSubstrateSide,
                                            Warning::InsensitiveCoatingInterlayerSide,
                                            Warning::InsensitiveInterlayer,
                                            Warning::InsensitiveThicknessReduction};

    // The given number of entries of one warning, at wavelengths 0.001 micron apart.
    std::vector<Diagnostic> entries(const Warning warning, const size_t number)
    {
        std::vector<Diagnostic> result;
        for(size_t index = 0; index < number; ++index)
        {
            result.push_back({.wavelength = 0.3 + 0.001 * static_cast<double>(index),
                              .warning = warning});
        }
        return result;
    }
}   // namespace

TEST(CompoundProductWarnings, EveryWarningHasAMessage)
{
    for(const auto warning : all_warnings)
    {
        EXPECT_FALSE(warning_message(warning).empty());
    }
}

TEST(CompoundProductWarnings, MessageOfAWarning)
{
    EXPECT_EQ(warning_message(Warning::InsensitiveThicknessReduction),
              "The layer absorbs strongly at this wavelength. Its internal transmittance at the "
              "smaller thickness may be inaccurate.");
}

// The classes of Optics 5.1: a truncated coating is severe, a truncated interlayer is a
// warning. The side of a coating towards the glass is severe on a pane and a warning inside a
// laminate.
TEST(CompoundProductWarnings, SeverityOfAWarning)
{
    EXPECT_EQ(warning_severity(Warning::UnphysicalCoatingClamped), Warning_Severity::SEVERE);
    EXPECT_EQ(warning_severity(Warning::UnphysicalInterlayerClamped), Warning_Severity::WARNING);
    EXPECT_EQ(warning_severity(Warning::InsensitiveCoatingSubstrateSide),
              Warning_Severity::SEVERE);
    EXPECT_EQ(warning_severity(Warning::InsensitiveEmbeddedCoatingSubstrateSide),
              Warning_Severity::WARNING);
    EXPECT_EQ(warning_severity(Warning::OpaquePane), Warning_Severity::WARNING);
}

TEST(CompoundProductWarnings, SummaryWithoutWarnings)
{
    const auto summary{warning_summary({})};

    EXPECT_EQ(summary.warnings, 0u);
    EXPECT_EQ(summary.severe, 0u);
    EXPECT_TRUE(summary.counts.empty());
    EXPECT_EQ(summary.recommendation, "The calculation gave no warnings.");
}

// Input:  3 opaque wavelengths and 2 wavelengths with a truncated coating
// Output: 3 entries of the class WARNING, 2 of the class SEVERE, one count for each warning
TEST(CompoundProductWarnings, SummaryOfAFewWarnings)
{
    auto diagnostics{entries(Warning::OpaqueSubstrate, 3)};
    const auto truncated{entries(Warning::UnphysicalCoatingClamped, 2)};
    diagnostics.insert(diagnostics.end(), truncated.begin(), truncated.end());

    const auto summary{warning_summary(diagnostics)};

    EXPECT_EQ(summary.warnings, 3u);
    EXPECT_EQ(summary.severe, 2u);
    ASSERT_EQ(summary.counts.size(), 2u);
    EXPECT_EQ(summary.counts[0].warning, Warning::OpaqueSubstrate);
    EXPECT_EQ(summary.counts[0].wavelengths, 3u);
    EXPECT_EQ(summary.counts[1].warning, Warning::UnphysicalCoatingClamped);
    EXPECT_EQ(summary.counts[1].wavelengths, 2u);
    EXPECT_EQ(summary.recommendation, "The calculation gave a few warnings.");
}

// More than 10 entries of the class WARNING.
TEST(CompoundProductWarnings, SummaryOfALargeNumberOfWarnings)
{
    const auto summary{warning_summary(entries(Warning::InsensitiveThicknessReduction, 11))};

    EXPECT_EQ(summary.warnings, 11u);
    EXPECT_EQ(summary.recommendation,
              "The calculation gave a large number of warnings. The results at some wavelengths "
              "may be unreliable.");
}

// More than 10 entries of the class SEVERE.
TEST(CompoundProductWarnings, SummaryOfManySevereWarnings)
{
    const auto summary{warning_summary(entries(Warning::UnphysicalCoatingClamped, 11))};

    EXPECT_EQ(summary.severe, 11u);
    EXPECT_EQ(summary.recommendation,
              "The calculation gave many severe warnings. The results should be used with "
              "caution, or other layers should be chosen.");
}

// Exactly 10 entries of each class are still a few.
TEST(CompoundProductWarnings, TenEntriesOfEachClassAreAFew)
{
    auto diagnostics{entries(Warning::OpaqueSubstrate, 10)};
    const auto truncated{entries(Warning::UnphysicalCoatingClamped, 10)};
    diagnostics.insert(diagnostics.end(), truncated.begin(), truncated.end());

    EXPECT_EQ(warning_summary(diagnostics).recommendation,
              "The calculation gave a few warnings.");
}
