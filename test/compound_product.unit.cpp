#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "wincalc/wincalc.h"
#include "paths.h"

using namespace wincalc;

namespace
{
    constexpr double Tolerance{1e-9};

    OpticsParser::ProductData product(std::string const & file_name)
    {
        const auto path{std::filesystem::path(test_dir) / "products" / file_name};
        return OpticsParser::parseOpticsFile(path.string());
    }

    window_standards::Optical_Standard standard()
    {
        const auto path{std::filesystem::path(test_dir) / "standards" / "W5_NFRC_2003.std"};
        return window_standards::load_optical_standard(path.string());
    }

    double visible_transmittance(std::vector<Product_Data_Optical_Thermal> const & layers)
    {
        Glazing_System glazing_system{standard(), layers};
        return glazing_system.optical_method_results("PHOTOPIC")
          .system_results.front.transmittance.direct_direct;
    }
}   // namespace

// Input:  CLEAR_3.DAT, wavelengths in microns, 111 rows
//         first row  0.300  0.0020  0.0470  0.0480
//         last row   2.500  0.8220  0.0680  0.0680
// Output: the same numbers as series, one transmittance for both directions
TEST(CompoundProductBridge, ExternalPropertiesOfAFileInMicrons)
{
    const auto measured{external_properties(product("CLEAR_3.DAT"))};

    ASSERT_EQ(measured.Tf.size(), 111u);
    EXPECT_NEAR(measured.Tf[0].x(), 0.300, Tolerance);
    EXPECT_NEAR(measured.Tf[0].value(), 0.0020, Tolerance);
    EXPECT_NEAR(measured.Tb[0].value(), 0.0020, Tolerance);
    EXPECT_NEAR(measured.Rf[0].value(), 0.0470, Tolerance);
    EXPECT_NEAR(measured.Rb[0].value(), 0.0480, Tolerance);
    EXPECT_NEAR(measured.Tf[110].x(), 2.500, Tolerance);
    EXPECT_NEAR(measured.Tf[110].value(), 0.8220, Tolerance);
    EXPECT_NEAR(measured.Rb[110].value(), 0.0680, Tolerance);
}

// Input:  OpticsNanometers.txt, wavelengths in nanometers, 441 rows
//         row  595.000  0.3300  0.0900  0.1100
// Output: wavelength 0.595 micron with the same values
TEST(CompoundProductBridge, ExternalPropertiesOfAFileInNanometers)
{
    const auto measured{external_properties(product("OpticsNanometers.txt"))};

    ASSERT_EQ(measured.Tf.size(), 441u);
    EXPECT_NEAR(measured.Tf[0].x(), 0.300, Tolerance);
    EXPECT_NEAR(measured.Tf[59].x(), 0.595, Tolerance);
    EXPECT_NEAR(measured.Tf[59].value(), 0.3300, Tolerance);
    EXPECT_NEAR(measured.Rf[59].value(), 0.0900, Tolerance);
    EXPECT_NEAR(measured.Rb[59].value(), 0.1100, Tolerance);
    EXPECT_NEAR(measured.Tf[440].x(), 2.500, Tolerance);
}

// Input:  thickness 3.048 (file CLEAR_3.DAT, millimeters) and 04.10 (OpticsNanometers.txt)
// Output: 0.003048 m and 0.0041 m
TEST(CompoundProductBridge, ThicknessInMeters)
{
    EXPECT_NEAR(thickness_meters(product("CLEAR_3.DAT")), 0.003048, Tolerance);
    EXPECT_NEAR(thickness_meters(product("OpticsNanometers.txt")), 0.0041, Tolerance);
}

// Input:  CLEAR_3.DAT, thickness 3.048 mm
// Output: the same surface and glass as the member function gives for the spectra and the
//         thickness of the file; the glass holds the thickness 0.003048 m
TEST(CompoundProductBridge, DeconstructMonolithicOfAProduct)
{
    const auto file{product("CLEAR_3.DAT")};

    const auto fromProduct{deconstruct_monolithic(file)};
    const auto fromSpectra{external_properties(file).deconstructMonolithic(0.003048)};

    EXPECT_NEAR(fromProduct.value.bulk.thickness, 0.003048, Tolerance);
    EXPECT_EQ(fromProduct.value.bulk.tau.getYArray(), fromSpectra.value.bulk.tau.getYArray());
    EXPECT_EQ(fromProduct.value.surfaceReflectance.getYArray(),
              fromSpectra.value.surfaceReflectance.getYArray());
    EXPECT_EQ(fromProduct.diagnostics.size(), fromSpectra.diagnostics.size());
}

// Input:  CLEAR_3.DAT (111 wavelengths) and OpticsNanometers.txt (441 wavelengths, every 5 nm),
//         both from 0.3 to 2.5 micron
// Output: both products at the same 441 wavelengths (every wavelength of CLEAR_3.DAT is also a
//         wavelength of the other file); measured values are kept, CLEAR_3.DAT at 0.795 micron
//         is the mean of its rows 0.790 (0.8120) and 0.800 (0.8080)
TEST(CompoundProductBridge, ProductsAtCommonWavelengths)
{
    const auto products{
      at_common_wavelengths({external_properties(product("CLEAR_3.DAT")),
                             external_properties(product("OpticsNanometers.txt"))})};

    ASSERT_EQ(products.size(), 2u);
    const auto & clear{products[0]};
    const auto & laminate{products[1]};
    ASSERT_EQ(clear.Tf.size(), 441u);
    ASSERT_EQ(laminate.Tf.size(), 441u);
    EXPECT_NEAR(clear.Tf[0].x(), 0.300, Tolerance);
    EXPECT_NEAR(clear.Tf[440].x(), 2.500, Tolerance);
    EXPECT_NEAR(clear.Tf[0].value(), 0.0020, Tolerance);
    EXPECT_NEAR(clear.Tf[99].x(), 0.795, Tolerance);
    EXPECT_NEAR(clear.Tf[99].value(), 0.8100, Tolerance);
    EXPECT_NEAR(laminate.Tf[59].x(), 0.595, Tolerance);
    EXPECT_NEAR(laminate.Tf[59].value(), 0.3300, Tolerance);
}

TEST(CompoundProductBridge, CommonWavelengthsOfNoProducts)
{
    EXPECT_TRUE(at_common_wavelengths({}).empty());
}

TEST(CompoundProductBridge, ProductWithoutWavelengthsIsRejected)
{
    const CompoundProduct::ExternalProperties empty;
    EXPECT_THROW(std::ignore = at_common_wavelengths({empty}), std::runtime_error);
}

// Input:  properties at two wavelengths
// Output: two rows with the values as the direct component
TEST(CompoundProductBridge, WavelengthDataOfProperties)
{
    const CompoundProduct::ExternalProperties properties{.Tf = {{0.5, 0.80}, {0.6, 0.81}},
                                                         .Tb = {{0.5, 0.79}, {0.6, 0.78}},
                                                         .Rf = {{0.5, 0.07}, {0.6, 0.08}},
                                                         .Rb = {{0.5, 0.09}, {0.6, 0.10}}};

    const auto rows{wavelength_data(properties)};

    ASSERT_EQ(rows.size(), 2u);
    EXPECT_NEAR(rows[1].wavelength, 0.6, Tolerance);
    ASSERT_TRUE(rows[1].directComponent.has_value());
    EXPECT_NEAR(rows[1].directComponent.value().tf, 0.81, Tolerance);
    EXPECT_NEAR(rows[1].directComponent.value().tb, 0.78, Tolerance);
    EXPECT_NEAR(rows[1].directComponent.value().rf, 0.08, Tolerance);
    EXPECT_NEAR(rows[1].directComponent.value().rb, 0.10, Tolerance);
    EXPECT_FALSE(rows[1].diffuseComponent.has_value());
}

TEST(CompoundProductBridge, WavelengthDataRequiresEqualWavelengths)
{
    const CompoundProduct::ExternalProperties properties{.Tf = {{0.5, 0.80}, {0.6, 0.81}},
                                                         .Tb = {{0.5, 0.79}, {0.6, 0.78}},
                                                         .Rf = {{0.5, 0.07}},
                                                         .Rb = {{0.5, 0.09}, {0.6, 0.10}}};

    EXPECT_THROW(std::ignore = wavelength_data(properties), std::runtime_error);
}

// The whole way: a measured pane is read from a file, taken apart into surface and glass, put
// together again and used as a layer of a glazing system.
// Input:  CLEAR_3.DAT
// Output: the visible transmittance of the constructed pane is the one of the measured pane.
//         The two reflectances of the file differ by up to 0.001 and the deconstruction uses
//         their average, which is why the tolerance is not smaller.
TEST(CompoundProductBridge, DeconstructedAndConstructedPaneInAGlazingSystem)
{
    const auto file{product("CLEAR_3.DAT")};
    const CompoundProduct::Monolithic glass{deconstruct_monolithic(file).value};
    const auto surface{CompoundProduct::uncoatedInterface(glass)};
    const auto constructed{
      CompoundProduct::Assembly(surface).append(glass.bulk, surface).externalProperties()};

    const auto measured_layer{convert_to_solid_layer(file)};
    const auto optical{std::make_shared<Product_Data_N_Band_Optical>(
      FenestrationCommon::MaterialType::Monolithic,
      thickness_meters(file),
      wavelength_data(constructed),
      CoatedSide::NEITHER,
      file.IRTransmittance,
      file.IRTransmittance,
      file.frontEmissivity,
      file.backEmissivity)};
    const Product_Data_Optical_Thermal constructed_layer{optical, measured_layer.thermal_data};

    EXPECT_NEAR(visible_transmittance({constructed_layer}),
                visible_transmittance({measured_layer}),
                1e-4);
}
