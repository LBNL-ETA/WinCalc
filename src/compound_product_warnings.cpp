#include "compound_product_warnings.h"

#include <algorithm>
#include <map>
#include <stdexcept>

namespace wincalc
{
    namespace
    {
        using CompoundProduct::Warning;

        struct Warning_Description
        {
            Warning_Severity severity;
            std::string message;
        };

        //! Every warning with its class and its text. The classes of the warnings that the
        //! Optics program has are those of Optics 5.1.
        std::map<Warning, Warning_Description> const & descriptions()
        {
            static const std::map<Warning, Warning_Description> result{
              {Warning::OpaqueLayer,
               {Warning_Severity::WARNING,
                "A layer is opaque at this wavelength. What lies behind it cannot be determined, "
                "and the result is zero."}},
              {Warning::OpaquePane,
               {Warning_Severity::WARNING,
                "The pane is opaque at this wavelength. The internal transmittance of the glass "
                "is zero, and the reflectance of the surface is the measured reflectance."}},
              {Warning::OpaqueSubstrate,
               {Warning_Severity::WARNING,
                "The glass under the coating is opaque at this wavelength. The transmittance of "
                "the coating and its reflectance on the glass side cannot be determined. The "
                "transmittance is set to 0 and the reflectance on the glass side to 1."}},
              {Warning::OpaqueLaminate,
               {Warning_Severity::WARNING,
                "The laminate is opaque at this wavelength. The internal transmittance of the "
                "interlayer cannot be determined and is zero."}},
              {Warning::OpaqueLaminateLayer,
               {Warning_Severity::WARNING,
                "A pane or the interlayer of the laminate is opaque at this wavelength. The "
                "coating inside the laminate cannot be determined, and its properties are "
                "zero."}},
              {Warning::OpaqueThickLayer,
               {Warning_Severity::WARNING,
                "One of the two layers is opaque at this wavelength. The interface between the "
                "layers cannot be determined, and its properties are zero."}},
              {Warning::NoData,
               {Warning_Severity::WARNING,
                "There are no data at this wavelength: every value that the calculation needs "
                "is below the limit of detection. The result is zero."}},
              {Warning::UnphysicalClamped,
               {Warning_Severity::SEVERE,
                "A calculated value is outside the range from 0 to 1 at this wavelength. It was "
                "limited to this range."}},
              {Warning::UnphysicalCoatingClamped,
               {Warning_Severity::SEVERE,
                "The calculated properties of the coating are outside the range from 0 to 1 at "
                "this wavelength. They were limited to this range."}},
              {Warning::UnphysicalEmbeddedCoatingClamped,
               {Warning_Severity::SEVERE,
                "The calculated properties of the coating inside the laminate are outside the "
                "range from 0 to 1 at this wavelength. They were limited to this range."}},
              {Warning::UnphysicalInterlayerClamped,
               {Warning_Severity::WARNING,
                "The calculated internal transmittance of the interlayer is outside the range "
                "from 0 to 1 at this wavelength. It was limited to this range."}},
              {Warning::InsensitiveCoatingSubstrateSide,
               {Warning_Severity::SEVERE,
                "The glass under the coating transmits too little at this wavelength. The "
                "reflectance of the coating on the glass side may be inaccurate."}},
              {Warning::InsensitiveEmbeddedCoatingSubstrateSide,
               {Warning_Severity::WARNING,
                "The pane that carries the coating transmits too little at this wavelength. The "
                "reflectance of the coating on the glass side cannot be determined and is "
                "zero."}},
              {Warning::InsensitiveCoatingInterlayerSide,
               {Warning_Severity::SEVERE,
                "The interlayer and the pane behind it transmit too little at this wavelength. "
                "The transmittance of the coating and its reflectance on the interlayer side "
                "cannot be determined, and both are zero."}},
              {Warning::InsensitiveInterlayer,
               {Warning_Severity::WARNING,
                "The panes of the laminate transmit too little at this wavelength. The internal "
                "transmittance of the interlayer may be inaccurate."}},
              {Warning::InsensitiveThicknessReduction,
               {Warning_Severity::WARNING,
                "The layer absorbs strongly at this wavelength. Its internal transmittance at "
                "the smaller thickness may be inaccurate."}}};
            return result;
        }

        Warning_Description const & description(const Warning warning)
        {
            const auto found{descriptions().find(warning)};
            if(found == descriptions().end())
            {
                throw std::runtime_error("Compound product: a warning has no description.");
            }
            return found->second;
        }

        //! Entries of one class may exceed this number before the recommendation changes.
        constexpr size_t FewEntries{10};

        std::string recommendation(const size_t warnings, const size_t severe)
        {
            if(severe > FewEntries)
            {
                return "The calculation gave many severe warnings. The results should be used "
                       "with caution, or other layers should be chosen.";
            }
            if(warnings > FewEntries)
            {
                return "The calculation gave a large number of warnings. The results at some "
                       "wavelengths may be unreliable.";
            }
            if(warnings == 0 && severe == 0)
            {
                return "The calculation gave no warnings.";
            }
            return "The calculation gave a few warnings.";
        }

        size_t entries_of(std::vector<Warning_Count> const & counts, const Warning_Severity severity)
        {
            size_t result{0};
            for(auto const & [warning, wavelengths] : counts)
            {
                if(warning_severity(warning) == severity)
                {
                    result += wavelengths;
                }
            }
            return result;
        }
    }   // namespace

    std::string warning_message(const CompoundProduct::Warning warning)
    {
        return description(warning).message;
    }

    Warning_Severity warning_severity(const CompoundProduct::Warning warning)
    {
        return description(warning).severity;
    }

    Warning_Summary
      warning_summary(std::vector<CompoundProduct::Diagnostic> const & diagnostics)
    {
        std::map<Warning, size_t> wavelengths_of;
        for(auto const & diagnostic : diagnostics)
        {
            ++wavelengths_of[diagnostic.warning];
        }
        std::vector<Warning_Count> counts;
        for(auto const & [warning, wavelengths] : wavelengths_of)
        {
            counts.push_back({.warning = warning, .wavelengths = wavelengths});
        }
        const auto warnings{entries_of(counts, Warning_Severity::WARNING)};
        const auto severe{entries_of(counts, Warning_Severity::SEVERE)};
        return {.warnings = warnings,
                .severe = severe,
                .counts = counts,
                .recommendation = recommendation(warnings, severe)};
    }
}   // namespace wincalc
