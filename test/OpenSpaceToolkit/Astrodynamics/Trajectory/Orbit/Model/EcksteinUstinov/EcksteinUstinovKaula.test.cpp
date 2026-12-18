/// Apache License 2.0

#include <cmath>
#include <limits>
#include <tuple>
#include <vector>

#include <OpenSpaceToolkit/Core/Container/Array.hpp>
#include <OpenSpaceToolkit/Core/Type/Shared.hpp>

#include <OpenSpaceToolkit/Mathematics/Object/Vector.hpp>

#include <OpenSpaceToolkit/Physics/Coordinate/Frame.hpp>
#include <OpenSpaceToolkit/Physics/Coordinate/Position.hpp>
#include <OpenSpaceToolkit/Physics/Coordinate/Velocity.hpp>
#include <OpenSpaceToolkit/Physics/Environment/Gravitational/Earth.hpp>
#include <OpenSpaceToolkit/Physics/Environment/Object/Celestial/Earth.hpp>
#include <OpenSpaceToolkit/Physics/Time/DateTime.hpp>
#include <OpenSpaceToolkit/Physics/Time/Duration.hpp>
#include <OpenSpaceToolkit/Physics/Time/Instant.hpp>
#include <OpenSpaceToolkit/Physics/Time/Scale.hpp>
#include <OpenSpaceToolkit/Physics/Unit/Derived.hpp>
#include <OpenSpaceToolkit/Physics/Unit/Derived/Angle.hpp>
#include <OpenSpaceToolkit/Physics/Unit/Length.hpp>

#include <OpenSpaceToolkit/Astrodynamics/Dynamics/CentralBodyGravity.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Dynamics/PositionDerivative.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/EcksteinUstinov/EcksteinUstinov.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/EcksteinUstinov/EcksteinUstinovKaula.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/Kepler/COE.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Propagator.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/NumericalSolver.hpp>

#include <Global.test.hpp>

using ostk::core::container::Array;
using ostk::core::type::Shared;
using ostk::core::type::Size;

using ostk::mathematics::object::Vector6d;

using ostk::physics::coordinate::Frame;
using ostk::physics::coordinate::Position;
using ostk::physics::coordinate::Velocity;
using EarthGravitationalModel = ostk::physics::environment::gravitational::Earth;
using ostk::physics::environment::object::celestial::Earth;
using ostk::physics::time::DateTime;
using ostk::physics::time::Duration;
using ostk::physics::time::Instant;
using ostk::physics::time::Scale;
using ostk::physics::unit::Angle;
using ostk::physics::unit::Derived;
using ostk::physics::unit::Length;

using ostk::astrodynamics::Dynamics;
using ostk::astrodynamics::dynamics::CentralBodyGravity;
using ostk::astrodynamics::dynamics::PositionDerivative;
using ostk::astrodynamics::trajectory::orbit::model::eu::EcksteinUstinov;
using ostk::astrodynamics::trajectory::orbit::model::eu::EcksteinUstinovKaula;
using ostk::astrodynamics::trajectory::orbit::model::kepler::COE;
using ostk::astrodynamics::trajectory::Propagator;
using ostk::astrodynamics::trajectory::State;
using ostk::astrodynamics::trajectory::state::NumericalSolver;

namespace
{

/// @brief Peak-to-peak of a series after removing its linear trend (least squares).
double DetrendedPeakToPeak(const std::vector<double>& aTimeArray, const std::vector<double>& aValueArray)
{
    const double n = static_cast<double>(aTimeArray.size());

    double sumT = 0.0;
    double sumY = 0.0;
    double sumTT = 0.0;
    double sumTY = 0.0;

    for (std::size_t i = 0; i < aTimeArray.size(); ++i)
    {
        sumT += aTimeArray[i];
        sumY += aValueArray[i];
        sumTT += aTimeArray[i] * aTimeArray[i];
        sumTY += aTimeArray[i] * aValueArray[i];
    }

    const double slope = (n * sumTY - sumT * sumY) / (n * sumTT - sumT * sumT);
    const double intercept = (sumY - slope * sumT) / n;

    double minimum = std::numeric_limits<double>::max();
    double maximum = std::numeric_limits<double>::lowest();

    for (std::size_t i = 0; i < aTimeArray.size(); ++i)
    {
        const double residual = aValueArray[i] - (intercept + slope * aTimeArray[i]);

        minimum = std::min(minimum, residual);
        maximum = std::max(maximum, residual);
    }

    return maximum - minimum;
}

}  // namespace

class OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_EcksteinUstinovKaula : public ::testing::Test
{
   protected:
    // Gravitational parameter used by the osculating2mean reference implementation
    const Derived gravitationalParameter_ =
        Derived(3.986004418e14, EarthGravitationalModel::EGM2008.gravitationalParameter_.getUnit());

    const Instant epoch_ = Instant::DateTime(DateTime(2025, 3, 14, 6, 30, 0), Scale::UTC);

    const Position position_ = Position::Meters({6432900.0, -1577700.0, -2004100.0}, Frame::GCRF());
    const Velocity velocity_ = Velocity::MetersPerSecond({2800.0, 4200.0, 5600.0}, Frame::GCRF());

    const EcksteinUstinovKaula ecksteinUstinovKaula_ = {
        Length::Meters(6900000.0),
        Angle::Radians(1.2),
        0.0003,
        -0.0009,
        Angle::Radians(1.7016),
        Angle::Radians(2.1),
        epoch_,
        10,
    };
};

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_EcksteinUstinovKaula, Constructor)
{
    {
        EXPECT_NO_THROW(EcksteinUstinovKaula(
            Length::Kilometers(6900.0),
            Angle::Degrees(45.0),
            0.0001,
            0.0002,
            Angle::Degrees(53.0),
            Angle::Degrees(10.0),
            epoch_,
            20,
            EarthGravitationalModel::Type::EGM2008
        ));
    }

    {
        for (const Size degree : {Size(0), Size(1), Size(51)})
        {
            EXPECT_ANY_THROW(EcksteinUstinovKaula(
                Length::Kilometers(6900.0),
                Angle::Degrees(45.0),
                0.0001,
                0.0002,
                Angle::Degrees(53.0),
                Angle::Degrees(10.0),
                epoch_,
                degree
            ));
        }
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_EcksteinUstinovKaula, EqualToOperator)
{
    {
        EXPECT_TRUE(ecksteinUstinovKaula_ == ecksteinUstinovKaula_);
        EXPECT_FALSE(ecksteinUstinovKaula_ != ecksteinUstinovKaula_);
    }

    {
        const EcksteinUstinovKaula other = {
            Length::Meters(6900000.0),
            Angle::Radians(1.2),
            0.0003,
            -0.0009,
            Angle::Radians(1.7016),
            Angle::Radians(2.1),
            epoch_,
            12,
        };

        EXPECT_FALSE(ecksteinUstinovKaula_ == other);
        EXPECT_TRUE(ecksteinUstinovKaula_ != other);
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_EcksteinUstinovKaula, StreamOperator)
{
    {
        testing::internal::CaptureStdout();

        EXPECT_NO_THROW(std::cout << ecksteinUstinovKaula_ << std::endl);

        EXPECT_FALSE(testing::internal::GetCapturedStdout().empty());
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_EcksteinUstinovKaula, Getters)
{
    {
        EXPECT_EQ(Length::Meters(6900000.0), ecksteinUstinovKaula_.getSemiMajorAxis());
        EXPECT_EQ(epoch_, ecksteinUstinovKaula_.getEpoch());
        EXPECT_EQ(10, ecksteinUstinovKaula_.getDegree());
        EXPECT_EQ(EarthGravitationalModel::Type::EGM96, ecksteinUstinovKaula_.getGravitationalModelType());
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_EcksteinUstinovKaula, ComputeGreenwichMeanSiderealTime)
{
    {
        EXPECT_NEAR(
            4.705988954135988, EcksteinUstinovKaula::ComputeGreenwichMeanSiderealTime(epoch_).inRadians(), 1e-5
        );
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_EcksteinUstinovKaula, ComputeKaulaPerturbations)
{
    // Reference values computed with KaulaGeopotentialPerturbations_mex.F from
    // https://github.com/decenter2021/osculating2mean, compiled standalone, with the same epoch (UT1).
    // The reference uses a model radius of 6378136.3 m (6378137 m here) and single-precision eccentricity functions,
    // hence a relative tolerance of 4e-7 on the semi-major axis.

    // Mean elements, degree, expected [da, du, di, draan]
    const Array<std::tuple<Vector6d, Size, Vector6d>> testCases = {
        {
            {6915000.0, 5.9114, -0.0007, 0.00001, 0.9247, 6.2730},
            10,
            {4.3939363110350650e+03,
             5.3466351549339530e-01 - 5.3484698751569848e-01,
             0.0,
             0.0,
             2.4431146547765109e-04,
             -2.6012463554489886e-04},
        },
        {
            {6915000.0, 1.2, 0.0003, -0.0009, 1.7016, 2.1},
            20,
            {-6.9167493855061057e+03,
             -1.2179495834778731e+00 + 1.2185657502741525e+00,
             0.0,
             0.0,
             6.9775516057738902e-05,
             -2.9614679152122014e-05},
        },
        {
            {7078000.0, 3.0, 0.0011, 0.0005, 0.7, 4.5},
            30,
            {3.7727156142971821e+03,
             4.5088546536597679e-01 - 4.5097317672448883e-01,
             0.0,
             0.0,
             3.3420290275328903e-04,
             -1.3442277809154802e-04},
        },
        {
            {6878000.0, 0.4, -0.002, 0.004, 1.4, 0.3},
            50,
            {6.6133059495884945e+03,
             -3.5926391202825154e-02 + 3.6741295942759752e-02,
             0.0,
             0.0,
             7.4412132355153562e-05,
             1.0100629433472023e-04},
        },
    };

    for (const auto& testCase : testCases)
    {
        const Vector6d& meanElements = std::get<0>(testCase);
        const Size& degree = std::get<1>(testCase);
        const Vector6d& expected = std::get<2>(testCase);

        const Vector6d perturbations = EcksteinUstinovKaula::ComputeKaulaPerturbations(meanElements, epoch_, degree);

        EXPECT_NEAR(expected[0], perturbations[0], 4e-7 * std::abs(expected[0])) << degree;
        EXPECT_NEAR(expected[1], perturbations[1], 5e-10) << degree;
        EXPECT_EQ(0.0, perturbations[2]);
        EXPECT_EQ(0.0, perturbations[3]);
        EXPECT_NEAR(expected[4], perturbations[4], 5e-10) << degree;
        EXPECT_NEAR(expected[5], perturbations[5], 5e-10) << degree;
    }

    {
        // Circular orbit
        const Vector6d perturbations =
            EcksteinUstinovKaula::ComputeKaulaPerturbations({6915000.0, 1.2, 0.0, 0.0, 1.7016, 2.1}, epoch_, 10);

        EXPECT_TRUE(perturbations.allFinite());
    }

    {
        // Equatorial orbit
        EXPECT_ANY_THROW(
            EcksteinUstinovKaula::ComputeKaulaPerturbations({6915000.0, 1.2, 0.0001, 0.0, 0.0, 2.1}, epoch_, 10)
        );
    }

    {
        // Unsupported gravitational model type
        EXPECT_ANY_THROW(EcksteinUstinovKaula::ComputeKaulaPerturbations(
            {6915000.0, 1.2, 0.0001, 0.0, 1.0, 2.1}, epoch_, 10, EarthGravitationalModel::Type::Spherical
        ));
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_EcksteinUstinovKaula, ComputePeriodicVariations)
{
    {
        const Vector6d meanElements = {6915000.0, 1.2, 0.0003, -0.0009, 1.7016, 2.1};

        const Vector6d variations = EcksteinUstinovKaula::ComputePeriodicVariations(meanElements, epoch_, 20);
        const Vector6d kaulaPerturbations = EcksteinUstinovKaula::ComputeKaulaPerturbations(meanElements, epoch_, 20);
        const Vector6d ecksteinUstinovVariations = EcksteinUstinov::ComputeShortPeriodicVariations(meanElements);

        EXPECT_EQ(kaulaPerturbations[0], variations[0]);
        EXPECT_EQ(kaulaPerturbations[1], variations[1]);
        EXPECT_EQ(ecksteinUstinovVariations[2], variations[2]);
        EXPECT_EQ(ecksteinUstinovVariations[3], variations[3]);
        EXPECT_EQ(kaulaPerturbations[4], variations[4]);
        EXPECT_EQ(kaulaPerturbations[5], variations[5]);
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_EcksteinUstinovKaula, Cartesian)
{
    {
        const EcksteinUstinovKaula ecksteinUstinovKaula =
            EcksteinUstinovKaula::Cartesian({position_, velocity_}, gravitationalParameter_, epoch_, 10);

        EXPECT_EQ(epoch_, ecksteinUstinovKaula.getEpoch());
        EXPECT_EQ(10, ecksteinUstinovKaula.getDegree());
        EXPECT_EQ(EarthGravitationalModel::Type::EGM96, ecksteinUstinovKaula.getGravitationalModelType());

        EXPECT_NEAR(6.825676219782e+06, ecksteinUstinovKaula.getSemiMajorAxis().inMeters(), 1e-3);
        EXPECT_NEAR(5.905786620226936, ecksteinUstinovKaula.getArgumentOfLatitude().inRadians(), 1e-9);
        EXPECT_NEAR(-1.391327488863448e-02, ecksteinUstinovKaula.getEccentricityX(), 1e-9);
        EXPECT_NEAR(2.327564352954994e-03, ecksteinUstinovKaula.getEccentricityY(), 1e-9);
        EXPECT_NEAR(0.923869305904226, ecksteinUstinovKaula.getInclination().inRadians(), 1e-9);
        EXPECT_NEAR(6.273417651347846, ecksteinUstinovKaula.getRaan().inRadians(), 1e-9);

        // Round trip
        const COE::CartesianState cartesianState =
            ecksteinUstinovKaula.getCartesianState(gravitationalParameter_, Frame::GCRF());

        EXPECT_TRUE(cartesianState.first.getCoordinates().isApprox(position_.getCoordinates(), 1e-12));
        EXPECT_TRUE(cartesianState.second.getCoordinates().isApprox(velocity_.getCoordinates(), 1e-12));
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_EcksteinUstinovKaula, COE)
{
    {
        const COE osculatingCOE = ecksteinUstinovKaula_.toCOE();

        const EcksteinUstinovKaula ecksteinUstinovKaula = EcksteinUstinovKaula::COE(osculatingCOE, epoch_, 10);

        EXPECT_NEAR(6900000.0, ecksteinUstinovKaula.getSemiMajorAxis().inMeters(), 1e-6);
        EXPECT_NEAR(1.2, ecksteinUstinovKaula.getArgumentOfLatitude().inRadians(), 1e-12);
        EXPECT_NEAR(0.0003, ecksteinUstinovKaula.getEccentricityX(), 1e-12);
        EXPECT_NEAR(-0.0009, ecksteinUstinovKaula.getEccentricityY(), 1e-12);
        EXPECT_NEAR(1.7016, ecksteinUstinovKaula.getInclination().inRadians(), 1e-12);
        EXPECT_NEAR(2.1, ecksteinUstinovKaula.getRaan().inRadians(), 1e-12);
    }

    {
        // The eccentricity vector is close to the Eckstein-Ustinov one, the other elements differ by the non-J2 terms
        const COE osculatingCOE = COE::Cartesian({position_, velocity_}, gravitationalParameter_);

        const EcksteinUstinov ecksteinUstinov = EcksteinUstinov::COE(osculatingCOE);
        const EcksteinUstinovKaula ecksteinUstinovKaula = EcksteinUstinovKaula::COE(osculatingCOE, epoch_, 10);

        EXPECT_NEAR(ecksteinUstinov.getEccentricityX(), ecksteinUstinovKaula.getEccentricityX(), 1e-6);
        EXPECT_NEAR(ecksteinUstinov.getEccentricityY(), ecksteinUstinovKaula.getEccentricityY(), 1e-6);
        EXPECT_NEAR(
            ecksteinUstinov.getSemiMajorAxis().inMeters(), ecksteinUstinovKaula.getSemiMajorAxis().inMeters(), 200.0
        );
        EXPECT_NEAR(
            ecksteinUstinov.getInclination().inRadians(), ecksteinUstinovKaula.getInclination().inRadians(), 1e-4
        );
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_EcksteinUstinovKaula, MeanElementsAreSmooth)
{
    // Propagate a near-circular orbit in a 10x10 geopotential: the Eckstein-Ustinov-Kaula mean elements remove the
    // tesseral and higher-order zonal periodic perturbations that the Eckstein-Ustinov (J2) ones leave.

    const Shared<EarthGravitationalModel> gravitationalModel =
        std::make_shared<EarthGravitationalModel>(EarthGravitationalModel::Type::EGM96, 10, 10);
    const Shared<Earth> earth = std::make_shared<Earth>(Earth::FromModels(gravitationalModel, nullptr, nullptr));

    const Propagator propagator = {
        NumericalSolver(
            NumericalSolver::LogType::NoLog, NumericalSolver::StepperType::RungeKuttaFehlberg78, 5.0, 1e-12, 1e-12
        ),
        {std::make_shared<PositionDerivative>(), std::make_shared<CentralBodyGravity>(earth)},
    };

    const COE initialCOE = {
        Length::Kilometers(6900.0),
        0.001,
        Angle::Degrees(97.5),
        Angle::Degrees(30.0),
        Angle::Degrees(90.0),
        Angle::Degrees(0.0),
    };

    const COE::CartesianState initialCartesianState =
        initialCOE.getCartesianState(gravitationalParameter_, Frame::GCRF());

    Array<Instant> instants = Array<Instant>::Empty();
    for (int i = 0; i <= 48; ++i)
    {
        instants.add(epoch_ + Duration::Seconds(120.0 * i));
    }

    const Array<State> states = propagator.calculateStatesAt(
        State(epoch_, initialCartesianState.first, initialCartesianState.second), instants
    );

    std::vector<double> times;
    std::vector<Vector6d> ecksteinUstinovElements;
    std::vector<Vector6d> ecksteinUstinovKaulaElements;

    for (const State& state : states)
    {
        const COE::CartesianState cartesianState = {state.getPosition(), state.getVelocity()};

        times.push_back((state.getInstant() - epoch_).inSeconds());
        ecksteinUstinovElements.push_back(
            EcksteinUstinov::Cartesian(cartesianState, gravitationalParameter_).getSIVector()
        );
        ecksteinUstinovKaulaElements.push_back(
            EcksteinUstinovKaula::Cartesian(cartesianState, gravitationalParameter_, state.getInstant(), 10)
                .getSIVector()
        );
    }

    // Detrended peak-to-peak of an element [m] (angles are unwrapped and multiplied by the semi-major axis)
    const auto peakToPeak = [&times](const std::vector<Vector6d>& anElementsArray, const Size& anIndex) -> double
    {
        std::vector<double> values;

        double unwrapping = 0.0;

        for (std::size_t i = 0; i < anElementsArray.size(); ++i)
        {
            if ((i > 0) && (anIndex != 0))
            {
                unwrapping -=
                    2.0 * M_PI *
                    std::round((anElementsArray[i][anIndex] - anElementsArray[i - 1][anIndex]) / (2.0 * M_PI));
            }

            values.push_back(
                (anIndex == 0) ? anElementsArray[i][anIndex] : (anElementsArray[i][anIndex] + unwrapping) * 6900000.0
            );
        }

        return DetrendedPeakToPeak(times, values);
    };

    // Argument of latitude, inclination and raan
    for (const Size index : {Size(1), Size(4), Size(5)})
    {
        const double ecksteinUstinovPeakToPeak = peakToPeak(ecksteinUstinovElements, index);
        const double ecksteinUstinovKaulaPeakToPeak = peakToPeak(ecksteinUstinovKaulaElements, index);

        EXPECT_LT(ecksteinUstinovKaulaPeakToPeak, 0.3 * ecksteinUstinovPeakToPeak) << index;
    }
}
