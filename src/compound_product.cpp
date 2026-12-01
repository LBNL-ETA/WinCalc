#include "compound_product.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <ranges>
#include <stdexcept>
#include <variant>

#include "convert_optics_parser.h"

namespace wincalc
{
    namespace
    {
        using CompoundProduct::ExternalProperties;
        using FenestrationCommon::CSeries;

        constexpr double WavelengthTolerance{1e-9};

        std::vector<OpticsParser::WLData> measured_rows(OpticsParser::ProductData const & product)
        {
            if(!product.measurements.has_value()
               || !std::holds_alternative<std::vector<OpticsParser::WLData>>(
                 product.measurements.value()))
            {
                throw std::runtime_error(
                  "Compound product: the product has no wavelength measurements.");
            }
            auto rows{std::get<std::vector<OpticsParser::WLData>>(product.measurements.value())};
            std::ranges::sort(rows, {}, &OpticsParser::WLData::wavelength);
            return rows;
        }

        OpticsParser::MeasurementComponent direct_component(OpticsParser::WLData const & row)
        {
            if(!row.directComponent.has_value())
            {
                throw std::runtime_error(
                  "Compound product: a wavelength of the product has no direct component.");
            }
            return row.directComponent.value();
        }

        void require_measured(ExternalProperties const & product)
        {
            if(product.Tf.size() == 0)
            {
                throw std::runtime_error("Compound product: a product has no wavelengths.");
            }
        }

        //! The part of the given wavelengths that every product covers.
        std::vector<double> inside_common_range(std::vector<double> const & wavelengths,
                                                std::vector<ExternalProperties> const & products)
        {
            const auto first_wavelength{[](ExternalProperties const & product) {
                return product.Tf[0].x();
            }};
            const auto last_wavelength{[](ExternalProperties const & product) {
                return product.Tf[product.Tf.size() - 1].x();
            }};
            const auto lower{std::ranges::max(products | std::views::transform(first_wavelength))};
            const auto upper{std::ranges::min(products | std::views::transform(last_wavelength))};
            const auto inside{[&](const double wavelength) {
                return wavelength > lower - WavelengthTolerance
                       && wavelength < upper + WavelengthTolerance;
            }};
            auto covered{wavelengths | std::views::filter(inside)};
            return {covered.begin(), covered.end()};
        }

        ExternalProperties at_wavelengths(ExternalProperties const & product,
                                          std::vector<double> const & wavelengths)
        {
            return {.Tf = product.Tf.interpolate(wavelengths),
                    .Tb = product.Tb.interpolate(wavelengths),
                    .Rf = product.Rf.interpolate(wavelengths),
                    .Rb = product.Rb.interpolate(wavelengths)};
        }

        bool same_wavelengths(CSeries const & first, CSeries const & second)
        {
            return first.size() == second.size()
                   && std::ranges::equal(first, second, [](auto const & left, auto const & right) {
                          return std::abs(left.x() - right.x()) < WavelengthTolerance;
                      });
        }
    }   // namespace

    CompoundProduct::ExternalProperties
      external_properties(OpticsParser::ProductData const & product)
    {
        const auto to_microns{get_wavelength_unit_conversion_factor(product)};
        ExternalProperties result;
        for(auto const & row : measured_rows(product))
        {
            const auto direct{direct_component(row)};
            const auto wavelength{row.wavelength * to_microns};
            result.Tf.addProperty(wavelength, direct.tf);
            result.Tb.addProperty(wavelength, direct.tb);
            result.Rf.addProperty(wavelength, direct.rf);
            result.Rb.addProperty(wavelength, direct.rb);
        }
        return result;
    }

    double thickness_meters(OpticsParser::ProductData const & product)
    {
        if(!product.thickness.has_value())
        {
            throw std::runtime_error("Compound product: the product has no thickness.");
        }
        return product.thickness.value() * get_length_unit_conversion_factor(product);
    }

    CompoundProduct::WithDiagnostics<CompoundProduct::Monolithic>
      deconstruct_monolithic(OpticsParser::ProductData const & product,
                             const CompoundProduct::ReflectanceChoice choice,
                             CompoundProduct::Tolerances const & tolerances)
    {
        return external_properties(product).deconstructMonolithic(
          thickness_meters(product), choice, tolerances);
    }

    std::vector<CompoundProduct::ExternalProperties>
      at_common_wavelengths(std::vector<CompoundProduct::ExternalProperties> const & products)
    {
        if(products.empty())
        {
            return {};
        }
        std::ranges::for_each(products, require_measured);
        const auto wavelengths{
          inside_common_range(CompoundProduct::commonWavelengths(products), products)};
        if(wavelengths.empty())
        {
            throw std::runtime_error(
              "Compound product: the products have no common range of wavelengths.");
        }
        auto resampled{products | std::views::transform([&](ExternalProperties const & product) {
                           return at_wavelengths(product, wavelengths);
                       })};
        return {resampled.begin(), resampled.end()};
    }

    std::vector<OpticsParser::WLData>
      wavelength_data(CompoundProduct::ExternalProperties const & properties)
    {
        const auto & [Tf, Tb, Rf, Rb]{properties};
        if(!same_wavelengths(Tf, Tb) || !same_wavelengths(Tf, Rf) || !same_wavelengths(Tf, Rb))
        {
            throw std::runtime_error(
              "Compound product: all properties must be given at the same wavelengths.");
        }
        std::vector<OpticsParser::WLData> rows;
        rows.reserve(Tf.size());
        std::ranges::transform(std::views::iota(size_t{0}, Tf.size()),
                               std::back_inserter(rows),
                               [&](const size_t index) {
                                   return OpticsParser::WLData{
                                     Tf[index].x(),
                                     OpticsParser::MeasurementComponent{
                                       .tf = Tf[index].value(),
                                       .tb = Tb[index].value(),
                                       .rf = Rf[index].value(),
                                       .rb = Rb[index].value()}};
                               });
        return rows;
    }
}   // namespace wincalc
