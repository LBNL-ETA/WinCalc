#pragma once

#include <vector>

#include <OpticsParser.hpp>
#include <WCECompoundProduct.hpp>

namespace wincalc
{
    //! \brief Measured properties of a product as the input of the compound product functions.
    //!
    //! Takes the direct component of the wavelength measurements of a product that was read
    //! from an Optics file or from IGSDB data. The wavelengths of the result are in microns.
    //! Throws std::runtime_error if the product has no wavelength measurements or if a
    //! wavelength has no direct component.
    [[nodiscard]] CompoundProduct::ExternalProperties
      external_properties(OpticsParser::ProductData const & product);

    //! \brief Thickness of a product in meters.
    //!
    //! Throws std::runtime_error if the product has no thickness.
    [[nodiscard]] double thickness_meters(OpticsParser::ProductData const & product);

    //! \brief Deconstructs a measured uncoated pane into its surface and its glass.
    //!
    //! The measured properties and the thickness are both taken from the product. The result
    //! is the one of ExternalProperties::deconstructMonolithic, called on
    //! external_properties(product) with thickness_meters(product).
    [[nodiscard]] CompoundProduct::WithDiagnostics<CompoundProduct::Monolithic>
      deconstruct_monolithic(
        OpticsParser::ProductData const & product,
        CompoundProduct::ReflectanceChoice choice = CompoundProduct::ReflectanceChoice::Average,
        CompoundProduct::Tolerances const & tolerances = {});

    //! \brief The same products, all given at one set of wavelengths.
    //!
    //! The compound product functions require that all products of one calculation are given
    //! at the same wavelengths. The set of the result holds every wavelength of every product
    //! that lies inside the range covered by all products. Values at wavelengths that a product
    //! was not measured at are interpolated linearly.
    //! Throws std::runtime_error if a product is empty or if the products have no common range.
    [[nodiscard]] std::vector<CompoundProduct::ExternalProperties>
      at_common_wavelengths(std::vector<CompoundProduct::ExternalProperties> const & products);

    //! \brief Properties of a product as the wavelength data of a WinCalc layer.
    //!
    //! The result is the `wavelength_data` argument of Product_Data_N_Band_Optical. The values
    //! are stored as the direct component.
    //! Throws std::runtime_error if the four properties are not given at the same wavelengths.
    [[nodiscard]] std::vector<OpticsParser::WLData>
      wavelength_data(CompoundProduct::ExternalProperties const & properties);
}   // namespace wincalc
