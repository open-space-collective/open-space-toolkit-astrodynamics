/// Apache License 2.0

#include <cmath>
#include <limits>
#include <tuple>
#include <vector>

#include <OpenSpaceToolkit/Core/Container/Array.hpp>
#include <OpenSpaceToolkit/Core/Type/Shared.hpp>

#include <OpenSpaceToolkit/Mathematics/Object/Vector.hpp>

#include <OpenSpaceToolkit/Physics/Coordinate/Frame.hpp>
#include <OpenSpaceToolkit/Physics/Coordinate/Frame/Provider/IAU/Theory.hpp>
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
    // Gravitational parameter of EGM96 / EGM2008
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
    // Reference values computed with an independent Fortran implementation of Kaula's linear perturbation theory
    // (perturb_t2, C. Hwang, 1999), with the EGM96 coefficients (C20 set to zero) and the same epoch (UT1). It returns
    // the perturbations of the Keplerian elements (a, e, i, raan, aop, M), from which du = daop + dM, and
    // dex = de cos(aop) - e daop sin(aop), dey = de sin(aop) + e daop cos(aop).
    // It uses a model radius of 6378136.3 m (6378137 m here) and single-precision eccentricity functions, hence the
    // tolerances (1e-4 m on the semi-major axis, 5e-9 on the eccentricity vector, i.e. a few centimeters).

    // Mean elements, degree, expected [da, du, dex, dey, di, draan]
    const Array<std::tuple<Vector6d, Size, Vector6d>> testCases = {
        {
            {6915000.0, 5.9114, -0.0007, 0.00001, 0.9247, 6.2730},
            10,
            {-8.0867627894155760e+01,
             9.3241398672887221e-05,
             -9.1942895447475383e-06,
             2.2732335136866973e-05,
             6.8363642604563586e-08,
             2.1349441205686896e-05},
        },
        {
            {6915000.0, 1.2, 0.0003, -0.0009, 1.7016, 2.1},
            20,
            {1.0633063438781537e+01,
             -6.0002254300750568e-05,
             3.2481133820556053e-05,
             8.3818914461684035e-06,
             3.7614148865832361e-06,
             3.0801505645145592e-05},
        },
        {
            {7078000.0, 3.0, 0.0011, 0.0005, 0.7, 4.5},
            30,
            {7.5708437232674498e+01,
             -8.3472855619705962e-05,
             4.7088171019082080e-06,
             5.4590969773144054e-07,
             2.3049808844844691e-05,
             6.9617035997668577e-06},
        },
        {
            {6878000.0, 0.4, -0.002, 0.004, 1.4, 0.3},
            50,
            {-9.4539328642583698e+00,
             1.0280573033741389e-04,
             -1.9497625029113789e-05,
             4.8281828969895882e-06,
             -8.3844459316994574e-06,
             1.3854261606035749e-05},
        },
        {
            // Degree 2: C21, S21, C22 and S22 only (C20 is handled by the Eckstein-Ustinov theory)
            {6878000.0, 0.4, -0.002, 0.004, 1.4, 0.3},
            2,
            {-1.7951249808335170e+00,
             9.0446851848276699e-05,
             -2.4228411544465785e-06,
             -2.7985276550491173e-06,
             -1.6050072448336762e-05,
             7.1796718303956895e-06},
        },
    };

    for (const auto& testCase : testCases)
    {
        const Vector6d& meanElements = std::get<0>(testCase);
        const Size& degree = std::get<1>(testCase);
        const Vector6d& expected = std::get<2>(testCase);

        const Vector6d perturbations = EcksteinUstinovKaula::ComputeKaulaPerturbations(meanElements, epoch_, degree);

        EXPECT_NEAR(expected[0], perturbations[0], 1e-4) << degree;
        EXPECT_NEAR(expected[1], perturbations[1], 5e-10) << degree;
        EXPECT_NEAR(expected[2], perturbations[2], 5e-9) << degree;
        EXPECT_NEAR(expected[3], perturbations[3], 5e-9) << degree;
        EXPECT_NEAR(expected[4], perturbations[4], 5e-10) << degree;
        EXPECT_NEAR(expected[5], perturbations[5], 5e-10) << degree;
    }

    {
        // Circular orbit: the perturbations are regular for e -> 0
        const Vector6d circularPerturbations =
            EcksteinUstinovKaula::ComputeKaulaPerturbations({6915000.0, 1.2, 0.0, 0.0, 1.7016, 2.1}, epoch_, 10);
        const Vector6d nearCircularPerturbations =
            EcksteinUstinovKaula::ComputeKaulaPerturbations({6915000.0, 1.2, 1e-7, 0.0, 1.7016, 2.1}, epoch_, 10);

        EXPECT_TRUE(circularPerturbations.allFinite());
        EXPECT_NEAR(circularPerturbations[0], nearCircularPerturbations[0], 1e-3);
        EXPECT_NEAR(circularPerturbations[1], nearCircularPerturbations[1], 1e-9);
        EXPECT_NEAR(circularPerturbations[2], nearCircularPerturbations[2], 1e-9);
        EXPECT_NEAR(circularPerturbations[3], nearCircularPerturbations[3], 1e-9);
        EXPECT_NEAR(circularPerturbations[4], nearCircularPerturbations[4], 1e-9);
        EXPECT_NEAR(circularPerturbations[5], nearCircularPerturbations[5], 1e-9);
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

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_EcksteinUstinovKaula, ElementsFrame)
{
    {
        const Shared<const Frame> frameSPtr = EcksteinUstinovKaula::ElementsFrame(epoch_);

        EXPECT_EQ(*Frame::TOD(epoch_, ostk::physics::coordinate::frame::provider::iau::Theory::IAU_2006), *frameSPtr);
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

        EXPECT_NEAR(6.825648551151e+06, ecksteinUstinovKaula.getSemiMajorAxis().inMeters(), 1e-3);
        EXPECT_NEAR(5.908855022060318, ecksteinUstinovKaula.getArgumentOfLatitude().inRadians(), 1e-9);
        EXPECT_NEAR(-1.391390917671652e-02, ecksteinUstinovKaula.getEccentricityX(), 1e-9);
        EXPECT_NEAR(2.261984634508711e-03, ecksteinUstinovKaula.getEccentricityY(), 1e-9);
        EXPECT_NEAR(0.923934582537103, ecksteinUstinovKaula.getInclination().inRadians(), 1e-9);
        EXPECT_NEAR(6.277206423162636, ecksteinUstinovKaula.getRaan().inRadians(), 1e-9);

        // Round trip
        const COE::CartesianState cartesianState =
            ecksteinUstinovKaula.getCartesianState(gravitationalParameter_, Frame::GCRF());

        EXPECT_EQ(Frame::GCRF(), cartesianState.first.getFrame());
        EXPECT_EQ(Frame::GCRF(), cartesianState.second.getFrame());
        EXPECT_TRUE(cartesianState.first.getCoordinates().isApprox(position_.getCoordinates(), 1e-12));
        EXPECT_TRUE(cartesianState.second.getCoordinates().isApprox(velocity_.getCoordinates(), 1e-12));
    }

    {
        // The elements do not depend on the frame of the cartesian state: they are defined in the TOD frame
        const Position positionInITRF = position_.inFrame(Frame::ITRF(), epoch_);
        const Velocity velocityInITRF = velocity_.inFrame(position_, Frame::ITRF(), epoch_);

        const Vector6d expectedElements =
            EcksteinUstinovKaula::Cartesian({position_, velocity_}, gravitationalParameter_, epoch_, 10).getSIVector();
        const Vector6d elements =
            EcksteinUstinovKaula::Cartesian({positionInITRF, velocityInITRF}, gravitationalParameter_, epoch_, 10)
                .getSIVector();

        EXPECT_NEAR(expectedElements[0], elements[0], 1e-6);
        EXPECT_TRUE(expectedElements.tail<5>().isApprox(elements.tail<5>(), 1e-10));

        // And the elements in the TOD frame are the ones of the classical orbital elements in this frame
        const Shared<const Frame> elementsFrameSPtr = EcksteinUstinovKaula::ElementsFrame(epoch_);

        const COE osculatingCOE = COE::Cartesian(
            {position_.inFrame(elementsFrameSPtr, epoch_), velocity_.inFrame(position_, elementsFrameSPtr, epoch_)},
            gravitationalParameter_
        );

        EXPECT_TRUE(EcksteinUstinovKaula::COE(osculatingCOE, epoch_, 10).getSIVector().isApprox(expectedElements, 1e-12)
        );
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
        // The mean elements are the J2-mean (Eckstein-Ustinov) elements minus the Kaula perturbations of the other
        // harmonics, evaluated at the mean elements
        const COE osculatingCOE = COE::Cartesian({position_, velocity_}, gravitationalParameter_);

        const Vector6d j2MeanElements = EcksteinUstinov::COE(osculatingCOE).getSIVector();
        const Vector6d meanElements = EcksteinUstinovKaula::COE(osculatingCOE, epoch_, 10).getSIVector();

        const Vector6d kaulaPerturbations = EcksteinUstinovKaula::ComputeKaulaPerturbations(meanElements, epoch_, 10);

        EXPECT_NEAR(j2MeanElements[0] - kaulaPerturbations[0], meanElements[0], 1e-6);
        EXPECT_TRUE((j2MeanElements - kaulaPerturbations).tail<5>().isApprox(meanElements.tail<5>(), 1e-12));
    }

    {
        // The conversion converges, and inverts the mean to osculating mapping, up to the maximum degree, at low,
        // polar and retrograde inclinations
        for (const double inclination : {0.4, 1.5707963267948966, 2.6})
        {
            const EcksteinUstinovKaula meanElements = {
                Length::Meters(6900000.0),
                Angle::Radians(1.2),
                0.0003,
                -0.0009,
                Angle::Radians(inclination),
                Angle::Radians(2.1),
                epoch_,
                EcksteinUstinovKaula::MaximumDegree,
            };

            const COE osculatingCOE = meanElements.toCOE();

            const EcksteinUstinovKaula recoveredMeanElements =
                EcksteinUstinovKaula::COE(osculatingCOE, epoch_, EcksteinUstinovKaula::MaximumDegree);

            EXPECT_NEAR(6900000.0, recoveredMeanElements.getSemiMajorAxis().inMeters(), 1e-5) << inclination;
            EXPECT_NEAR(1.2, recoveredMeanElements.getArgumentOfLatitude().inRadians(), 1e-11) << inclination;
            EXPECT_NEAR(0.0003, recoveredMeanElements.getEccentricityX(), 1e-11) << inclination;
            EXPECT_NEAR(-0.0009, recoveredMeanElements.getEccentricityY(), 1e-11) << inclination;
            EXPECT_NEAR(inclination, recoveredMeanElements.getInclination().inRadians(), 1e-11) << inclination;
            EXPECT_NEAR(2.1, recoveredMeanElements.getRaan().inRadians(), 1e-11) << inclination;
        }
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_EcksteinUstinovKaula, MeanElementsAreSmooth)
{
    // Propagate a near-circular orbit in a 10x10 geopotential over 3 hours: the Eckstein-Ustinov-Kaula mean elements
    // remove the tesseral and non-J2 zonal periodic perturbations that the Eckstein-Ustinov (J2-mean) ones leave. As in
    // Spiridonova, Kirschner and Hugentobler (2014), the remaining variation of the mean semi-major axis is at the
    // meter level, against about a hundred meters for the J2-mean one.

    const Shared<EarthGravitationalModel> gravitationalModel =
        std::make_shared<EarthGravitationalModel>(EarthGravitationalModel::Type::EGM96, 10, 10);
    const Shared<Earth> earth = std::make_shared<Earth>(Earth::FromModels(gravitationalModel, nullptr, nullptr));

    const Propagator propagator = {
        NumericalSolver(
            NumericalSolver::LogType::NoLog, NumericalSolver::StepperType::RungeKuttaFehlberg78, 5.0, 1e-12, 1e-12
        ),
        {std::make_shared<PositionDerivative>(), std::make_shared<CentralBodyGravity>(earth)},
    };

    const Shared<const Frame> elementsFrameSPtr = EcksteinUstinovKaula::ElementsFrame(epoch_);

    const COE initialCOE = {
        Length::Kilometers(6900.0),
        0.001,
        Angle::Degrees(97.5),
        Angle::Degrees(30.0),
        Angle::Degrees(90.0),
        Angle::Degrees(0.0),
    };

    const COE::CartesianState initialCartesianState =
        initialCOE.getCartesianState(gravitationalParameter_, elementsFrameSPtr);

    Array<Instant> instants = Array<Instant>::Empty();
    for (int i = 0; i <= 180; ++i)
    {
        instants.add(epoch_ + Duration::Seconds(60.0 * i));
    }

    const Array<State> states = propagator.calculateStatesAt(
        State(epoch_, initialCartesianState.first, initialCartesianState.second).inFrame(Frame::GCRF()), instants
    );

    std::vector<double> times;
    std::vector<Vector6d> ecksteinUstinovElements;
    std::vector<Vector6d> ecksteinUstinovKaulaElements;

    for (const State& state : states)
    {
        // The J2-mean elements are computed in the same (TOD) frame as the Eckstein-Ustinov-Kaula ones
        const State stateInElementsFrame = state.inFrame(elementsFrameSPtr);

        times.push_back((state.getInstant() - epoch_).inSeconds());
        ecksteinUstinovElements.push_back(EcksteinUstinov::Cartesian(
                                              {stateInElementsFrame.getPosition(), stateInElementsFrame.getVelocity()},
                                              gravitationalParameter_
        )
                                              .getSIVector());
        ecksteinUstinovKaulaElements.push_back(
            EcksteinUstinovKaula::Cartesian(
                {state.getPosition(), state.getVelocity()}, gravitationalParameter_, state.getInstant(), 10
            )
                .getSIVector()
        );
    }

    // Detrended peak-to-peak of an element [m] (angles are unwrapped, angles and eccentricity vector components are
    // multiplied by the semi-major axis)
    const auto peakToPeak = [&times](const std::vector<Vector6d>& anElementsArray, const Size& anIndex) -> double
    {
        std::vector<double> values;

        double unwrapping = 0.0;

        for (std::size_t i = 0; i < anElementsArray.size(); ++i)
        {
            if ((i > 0) && ((anIndex == 1) || (anIndex == 5)))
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

    // Maximum detrended peak-to-peak [m] of [a, u, ex, ey, i, raan], and maximum ratio to the J2-mean one
    // (measured: a 2.0 m vs 212 m, u 30 m vs 408 m, ex 32 m vs 259 m, ey 57 m vs 192 m, i 2.6 m vs 166 m, raan 1.3 m
    // vs 169 m)
    const std::vector<double> maximumPeakToPeak = {4.0, 50.0, 60.0, 90.0, 5.0, 3.0};
    const std::vector<double> maximumRatio = {0.05, 0.15, 0.25, 0.4, 0.05, 0.05};

    for (const Size index : {Size(0), Size(1), Size(2), Size(3), Size(4), Size(5)})
    {
        const double ecksteinUstinovPeakToPeak = peakToPeak(ecksteinUstinovElements, index);
        const double ecksteinUstinovKaulaPeakToPeak = peakToPeak(ecksteinUstinovKaulaElements, index);

        EXPECT_LT(ecksteinUstinovKaulaPeakToPeak, maximumPeakToPeak[index]) << index;
        EXPECT_LT(ecksteinUstinovKaulaPeakToPeak, maximumRatio[index] * ecksteinUstinovPeakToPeak) << index;
    }
}
