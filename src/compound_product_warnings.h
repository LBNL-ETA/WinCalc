#pragma once

#include <string>
#include <vector>

#include <WCECompoundProduct.hpp>

namespace wincalc
{
    //! \brief How much a warning of the compound product functions affects the result.
    //!
    //! The two classes are those of the Optics program.
    enum class Warning_Severity
    {
        WARNING,
        SEVERE
    };

    //! \brief Text that describes a warning of the compound product functions.
    //!
    //! The text says what was found at the wavelength and which value is returned there.
    [[nodiscard]] std::string warning_message(CompoundProduct::Warning warning);

    [[nodiscard]] Warning_Severity warning_severity(CompoundProduct::Warning warning);

    //! Number of wavelengths at which one warning was given.
    struct Warning_Count
    {
        CompoundProduct::Warning warning;
        size_t wavelengths{0};
    };

    //! \brief The warnings of one calculation in short form.
    struct Warning_Summary
    {
        //! Number of entries of the class WARNING.
        size_t warnings{0};
        //! Number of entries of the class SEVERE.
        size_t severe{0};
        //! One entry for every warning that occurs, in the order of CompoundProduct::Warning.
        std::vector<Warning_Count> counts;
        //! One sentence that says how far the result can be relied on.
        std::string recommendation;
    };

    //! \brief Summary of the diagnostics of one calculation.
    //!
    //! The recommendation follows the Optics program: more than 10 severe entries, otherwise
    //! more than 10 entries of the class WARNING, otherwise a few, or none.
    [[nodiscard]] Warning_Summary
      warning_summary(std::vector<CompoundProduct::Diagnostic> const & diagnostics);
}   // namespace wincalc
