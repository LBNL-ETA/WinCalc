#pragma once

#include <memory>
#include <OpticsParser.hpp>
#include "product_data.h"

namespace wincalc
{
    //! Factor that converts the lengths of a product to meters.
    double get_length_unit_conversion_factor(OpticsParser::ProductData const & product);
    //! Factor that converts the wavelengths of a product to microns.
    double get_wavelength_unit_conversion_factor(OpticsParser::ProductData const & product);

    wincalc::Product_Data_Optical_Thermal
      convert_to_solid_layer(OpticsParser::ProductData const & product);
    std::vector<wincalc::Product_Data_Optical_Thermal> convert_to_solid_layers(
      std::vector<OpticsParser::ProductData> const & products);
}   // namespace wincalc
