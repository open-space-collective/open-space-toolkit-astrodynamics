/// Apache License 2.0

#include <optional>

#include <OpenSpaceToolkit/Core/Container/Array.hpp>
#include <OpenSpaceToolkit/Core/Container/Table.hpp>
#include <OpenSpaceToolkit/Core/Container/Tuple.hpp>
#include <OpenSpaceToolkit/Core/FileSystem/File.hpp>
#include <OpenSpaceToolkit/Core/FileSystem/Path.hpp>

#include <OpenSpaceToolkit/Mathematics/CurveFitting/Interpolator.hpp>

#include <OpenSpaceToolkit/Physics/Coordinate/Spherical/AER.hpp>
#include <OpenSpaceToolkit/Physics/Coordinate/Spherical/LLA.hpp>
#include <OpenSpaceToolkit/Physics/Environment/Object/Celestial/Earth.hpp>
#include <OpenSpaceToolkit/Physics/Time/Time.hpp>

#include <OpenSpaceToolkit/Astrodynamics/Access/Generator.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/Kepler.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/Kepler/COE.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/SGP4.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/SGP4/TLE.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/Tabulated.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State.hpp>

#include <Global.test.hpp>

using ostk::core::container::Array;
using ostk::core::container::Table;
using ostk::core::container::Tuple;
using ostk::core::filesystem::File;
using ostk::core::filesystem::Path;
using ostk::core::type::Index;
using ostk::core::type::Shared;
using ostk::core::type::String;

using ostk::mathematics::curvefitting::Interpolator;
using ostk::mathematics::object::Matrix3d;
using ostk::mathematics::object::Vector3d;
using ostk::mathematics::object::VectorXd;

using ostk::physics::coordinate::Frame;
using ostk::physics::coordinate::Position;
using ostk::physics::coordinate::spherical::AER;
using ostk::physics::coordinate::spherical::LLA;
using ostk::physics::coordinate::Velocity;
using ostk::physics::Environment;
using ostk::physics::environment::object::celestial::Earth;
using EarthGravitationalModel = ostk::physics::environment::gravitational::Earth;
using ostk::physics::environment::object::Celestial;
using ostk::physics::time::DateTime;
using ostk::physics::time::Duration;
using ostk::physics::time::Instant;
using ostk::physics::time::Interval;
using ostk::physics::time::Scale;
using ostk::physics::unit::Angle;
using ostk::physics::unit::Derived;
using ostk::physics::unit::Length;

using ostk::astrodynamics::Access;
using ostk::astrodynamics::access::AccessTarget;
using ostk::astrodynamics::access::Generator;
using ostk::astrodynamics::access::VisibilityCriterion;
using ostk::astrodynamics::Trajectory;
using ostk::astrodynamics::trajectory::Orbit;
using ostk::astrodynamics::trajectory::orbit::model::Kepler;
using ostk::astrodynamics::trajectory::orbit::model::kepler::COE;
using ostk::astrodynamics::trajectory::orbit::model::SGP4;
using ostk::astrodynamics::trajectory::orbit::model::sgp4::TLE;
using ostk::astrodynamics::trajectory::orbit::model::Tabulated;
using ostk::astrodynamics::trajectory::State;

class OpenSpaceToolkit_Astrodynamics_Access_Generator : public ::testing::Test
{
   protected:
    Environment defaultEnvironment_ = Environment::Default();
    const Shared<const Celestial> defaultEarthSPtr_ = defaultEnvironment_.getCelestialObjectWithName("Earth");
    Duration defaultStep_ = Duration::Minutes(1.0);
    Duration defaultTolerance_ = Duration::Microseconds(1.0);
    Generator defaultGenerator_ = {this->defaultEnvironment_, this->defaultStep_, this->defaultTolerance_};
};

class OpenSpaceToolkit_Astrodynamics_Access_AccessTarget : public ::testing::Test
{
   protected:
    Environment defaultEnvironment_ = Environment::Default();
    const Shared<const Celestial> defaultEarthSPtr_ = defaultEnvironment_.getCelestialObjectWithName("Earth");
    const ostk::mathematics::object::Interval<double> defaultAzimuthInterval_ =
        ostk::mathematics::object::Interval<double>::Closed(0.0, 360.0);
    const ostk::mathematics::object::Interval<double> defaultElevationInterval_ =
        ostk::mathematics::object::Interval<double>::Closed(0.0, 90.0);
    const ostk::mathematics::object::Interval<double> defaultRangeInterval_ =
        ostk::mathematics::object::Interval<double>::Closed(0.0, 1.0e10);
    const LLA defaultLLA_ = LLA::Vector({0.0, 0.0, 0.0});

    const VisibilityCriterion defaultVisibilityCriterion_ =
        VisibilityCriterion::FromAERInterval(defaultAzimuthInterval_, defaultElevationInterval_, defaultRangeInterval_);

    const AccessTarget defaultAccessTarget_ =
        AccessTarget::FromLLA(defaultVisibilityCriterion_, defaultLLA_, defaultEarthSPtr_);
};

TEST_F(OpenSpaceToolkit_Astrodynamics_Access_AccessTarget, Constructor)
{
    // Constructor

    {
        // FromLLA

        {
            EXPECT_NO_THROW(AccessTarget::FromLLA(defaultVisibilityCriterion_, defaultLLA_, defaultEarthSPtr_));
        }

        // FromPosition

        {
            {
                const Position position = Position::Meters({0.0, 0.0, 0.0}, Frame::ITRF());
                EXPECT_NO_THROW(AccessTarget::FromPosition(defaultVisibilityCriterion_, position));
            }
        }

        // FromTrajectory

        {
            {
                const Trajectory trajectory = Trajectory::Position(Position::Meters({0.0, 0.0, 0.0}, Frame::ITRF()));
                EXPECT_NO_THROW(AccessTarget::FromTrajectory(defaultVisibilityCriterion_, trajectory));
            }
        }
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Access_Generator, Constructor)
{
    {
        EXPECT_NO_THROW(Generator generator(defaultEnvironment_););
    }

    {
        const auto accessFilter = [](const Access&) -> bool
        {
            return true;
        };

        EXPECT_NO_THROW(Generator generator(defaultEnvironment_, defaultStep_, defaultTolerance_, accessFilter););
    }

    {
        const auto accessFilter = [](const Access&) -> bool
        {
            return true;
        };

        const auto stateFilter = [](const State&, const State&) -> bool
        {
            return true;
        };

        EXPECT_NO_THROW(
            Generator generator(defaultEnvironment_, defaultStep_, defaultTolerance_, accessFilter, stateFilter);
        );
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Access_AccessTarget, GetType)
{
    EXPECT_EQ(defaultAccessTarget_.getType(), AccessTarget::Type::Fixed);
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Access_AccessTarget, GetVisibilityCriterion)
{
    EXPECT_EQ(defaultAccessTarget_.getVisibilityCriterion(), defaultVisibilityCriterion_);
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Access_AccessTarget, GetTrajectory)
{
    EXPECT_NO_THROW(defaultAccessTarget_.getTrajectory());
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Access_AccessTarget, GetPosition)
{
    {
        EXPECT_VECTORS_ALMOST_EQUAL(
            defaultAccessTarget_.getPosition(defaultEarthSPtr_).getCoordinates(),
            Position::Meters(
                defaultLLA_.toCartesian(
                    EarthGravitationalModel::EGM2008.equatorialRadius_, EarthGravitationalModel::EGM2008.flattening_
                ),
                defaultEarthSPtr_->getFrame()
            )
                .getCoordinates(),
            1e-13
        );
    }

    {
        const AccessTarget nonFixedAccessTarget = AccessTarget::FromTrajectory(
            defaultVisibilityCriterion_, Trajectory::Position(defaultAccessTarget_.getPosition(defaultEarthSPtr_))
        );
        EXPECT_THROW(nonFixedAccessTarget.getPosition(defaultEarthSPtr_), ostk::core::error::RuntimeError);
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Access_AccessTarget, GetLLA)
{
    EXPECT_VECTORS_ALMOST_EQUAL(
        defaultAccessTarget_.getLLA(defaultEarthSPtr_).toVector(), defaultLLA_.toVector(), 1e-15
    );
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Access_AccessTarget, ComputeR_SEZ_ECEF)
{
    Matrix3d r_SEZ_ECEF;
    r_SEZ_ECEF.row(0) = Vector3d {0.0, 0.0, -1.0};
    r_SEZ_ECEF.row(1) = Vector3d {0.0, 1.0, 0.0};
    r_SEZ_ECEF.row(2) = Vector3d {1.0, 0.0, 0.0};

    EXPECT_MATRICES_ALMOST_EQUAL(defaultAccessTarget_.computeR_SEZ_ECEF(defaultEarthSPtr_), r_SEZ_ECEF, 1e-15);
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Access_AccessTarget, FromLLA)
{
    const AccessTarget accessTarget =
        AccessTarget::FromLLA(defaultVisibilityCriterion_, defaultLLA_, defaultEarthSPtr_);

    EXPECT_EQ(accessTarget.getType(), AccessTarget::Type::Fixed);
    EXPECT_EQ(accessTarget.getVisibilityCriterion(), defaultVisibilityCriterion_);
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Access_AccessTarget, FromPosition)
{
    const Position position = Position::Meters({0.0, 0.0, 0.0}, Frame::ITRF());
    const AccessTarget accessTarget = AccessTarget::FromPosition(defaultVisibilityCriterion_, position);

    EXPECT_EQ(accessTarget.getType(), AccessTarget::Type::Fixed);
    EXPECT_EQ(accessTarget.getVisibilityCriterion(), defaultVisibilityCriterion_);
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Access_AccessTarget, FromTrajectory)
{
    const Trajectory trajectory = Trajectory::Position(Position::Meters({0.0, 0.0, 0.0}, Frame::ITRF()));
    const AccessTarget accessTarget = AccessTarget::FromTrajectory(defaultVisibilityCriterion_, trajectory);

    EXPECT_EQ(accessTarget.getType(), AccessTarget::Type::Trajectory);
    EXPECT_EQ(accessTarget.getVisibilityCriterion(), defaultVisibilityCriterion_);
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Access_Generator, GetStep)
{
    {
        EXPECT_EQ(defaultStep_, defaultGenerator_.getStep());
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Access_Generator, GetTolerance)
{
    {
        EXPECT_EQ(defaultTolerance_, defaultGenerator_.getTolerance());
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Access_Generator, GetAccessFilter)
{
    {
        EXPECT_EQ(nullptr, defaultGenerator_.getAccessFilter());
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Access_Generator, GetStateFilter)
{
    {
        EXPECT_EQ(nullptr, defaultGenerator_.getStateFilter());
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Access_Generator, GetConditionFunction)
{
    const Instant epoch = Instant::DateTime(DateTime(2018, 1, 1, 0, 0, 0), Scale::UTC);

    const auto generateFirstOrbit = [this, &epoch]() -> Orbit
    {
        const Length semiMajorAxis = Length::Kilometers(7000.0);
        const double eccentricity = 0.0;
        const Angle inclination = Angle::Degrees(+45.0);
        const Angle raan = Angle::Degrees(0.0);
        const Angle aop = Angle::Degrees(0.0);
        const Angle trueAnomaly = Angle::Degrees(0.0);

        const COE coe = {semiMajorAxis, eccentricity, inclination, raan, aop, trueAnomaly};

        const Derived gravitationalParameter = EarthGravitationalModel::EGM2008.gravitationalParameter_;
        const Length equatorialRadius = EarthGravitationalModel::EGM2008.equatorialRadius_;
        const double J2 = EarthGravitationalModel::EGM2008.J2_;
        const double J4 = EarthGravitationalModel::EGM2008.J4_;

        const Kepler keplerianModel = {
            coe, epoch, gravitationalParameter, equatorialRadius, J2, J4, Kepler::PerturbationType::None
        };

        const Orbit orbit = {keplerianModel, defaultEnvironment_.getCelestialObjectWithName("Earth")};

        return orbit;
    };

    const auto generateSecondOrbit = [this, &epoch]() -> Orbit
    {
        const Length semiMajorAxis = Length::Kilometers(7000.0);
        const double eccentricity = 0.0;
        const Angle inclination = Angle::Degrees(+45.0);
        const Angle raan = Angle::Degrees(180.0);
        const Angle aop = Angle::Degrees(0.0);
        const Angle trueAnomaly = Angle::Degrees(180.0);

        const COE coe = {semiMajorAxis, eccentricity, inclination, raan, aop, trueAnomaly};

        const Derived gravitationalParameter = EarthGravitationalModel::EGM2008.gravitationalParameter_;
        const Length equatorialRadius = EarthGravitationalModel::EGM2008.equatorialRadius_;
        const double J2 = EarthGravitationalModel::EGM2008.J2_;
        const double J4 = EarthGravitationalModel::EGM2008.J4_;

        const Kepler keplerianModel = {
            coe, epoch, gravitationalParameter, equatorialRadius, J2, J4, Kepler::PerturbationType::None
        };

        const Orbit orbit = {keplerianModel, defaultEnvironment_.getCelestialObjectWithName("Earth")};

        return orbit;
    };

    const Orbit fromOrbit = generateFirstOrbit();
    const Orbit toOrbit = generateSecondOrbit();

    const VisibilityCriterion visibilityCriterion = VisibilityCriterion::FromAERInterval(
        ostk::mathematics::object::Interval<double>::Closed(0.0, 360.0),
        ostk::mathematics::object::Interval<double>::Closed(-90.0, 90.0),
        ostk::mathematics::object::Interval<double>::Closed(0.0, 1.0e10)
    );
    const AccessTarget accessTarget = AccessTarget::FromTrajectory(visibilityCriterion, fromOrbit);

    {
        const auto conditionFunction = defaultGenerator_.getConditionFunction(accessTarget, toOrbit);

        EXPECT_NE(nullptr, conditionFunction);
        EXPECT_TRUE(conditionFunction(epoch));
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Access_Generator, ComputeAccesses_1)
{
    const Instant startInstant = Instant::DateTime(DateTime(2018, 1, 1, 0, 0, 0), Scale::UTC);
    const Instant endInstant = Instant::DateTime(DateTime(2018, 1, 2, 0, 0, 0), Scale::UTC);

    const Interval interval = Interval::Closed(startInstant, endInstant);

    const auto generateFirstOrbit = [this, &startInstant]() -> Orbit
    {
        const Length semiMajorAxis = Length::Kilometers(7000.0);
        const double eccentricity = 0.0;
        const Angle inclination = Angle::Degrees(+45.0);
        const Angle raan = Angle::Degrees(0.0);
        const Angle aop = Angle::Degrees(0.0);
        const Angle trueAnomaly = Angle::Degrees(0.0);

        const COE coe = {semiMajorAxis, eccentricity, inclination, raan, aop, trueAnomaly};

        const Instant epoch = startInstant;
        const Derived gravitationalParameter = EarthGravitationalModel::EGM2008.gravitationalParameter_;
        const Length equatorialRadius = EarthGravitationalModel::EGM2008.equatorialRadius_;
        const double J2 = EarthGravitationalModel::EGM2008.J2_;
        const double J4 = EarthGravitationalModel::EGM2008.J4_;

        const Kepler keplerianModel = {
            coe, epoch, gravitationalParameter, equatorialRadius, J2, J4, Kepler::PerturbationType::None
        };

        const Orbit orbit = {keplerianModel, defaultEnvironment_.getCelestialObjectWithName("Earth")};

        return orbit;
    };

    const auto generateSecondOrbit = [this, &startInstant]() -> Orbit
    {
        const Length semiMajorAxis = Length::Kilometers(7000.0);
        const double eccentricity = 0.0;
        const Angle inclination = Angle::Degrees(+45.0);
        const Angle raan = Angle::Degrees(180.0);
        const Angle aop = Angle::Degrees(0.0);
        const Angle trueAnomaly = Angle::Degrees(180.0);

        const COE coe = {semiMajorAxis, eccentricity, inclination, raan, aop, trueAnomaly};

        const Instant epoch = startInstant;
        const Derived gravitationalParameter = EarthGravitationalModel::EGM2008.gravitationalParameter_;
        const Length equatorialRadius = EarthGravitationalModel::EGM2008.equatorialRadius_;
        const double J2 = EarthGravitationalModel::EGM2008.J2_;
        const double J4 = EarthGravitationalModel::EGM2008.J4_;

        const Kepler keplerianModel = {
            coe, epoch, gravitationalParameter, equatorialRadius, J2, J4, Kepler::PerturbationType::None
        };

        const Orbit orbit = {keplerianModel, defaultEnvironment_.getCelestialObjectWithName("Earth")};

        return orbit;
    };

    const Orbit fromOrbit = generateFirstOrbit();
    const Orbit toOrbit = generateSecondOrbit();

    const VisibilityCriterion visibilityCriterion = VisibilityCriterion::FromLineOfSight(defaultEnvironment_);

    const AccessTarget accessTarget = AccessTarget::FromTrajectory(visibilityCriterion, fromOrbit);

    const Array<Access> accesses = defaultGenerator_.computeAccesses(interval, accessTarget, toOrbit);

    // Reference data setup

    const File referenceDataFile = File::Path(
        Path::Parse("/app/test/OpenSpaceToolkit/Astrodynamics/Access/Generator/ComputeAccesses/Scenario 1.csv")
    );

    const Table referenceData = Table::Load(referenceDataFile, Table::Format::CSV, true);

    const Duration toleranceDuration = Duration::Seconds(0.1);

    // Test

    ASSERT_EQ(referenceData.getRowCount(), accesses.getSize());

    for (const auto accessTuple : ostk::core::container::iterator::Zip(referenceData, accesses))
    {
        const auto& referenceRow = std::get<0>(accessTuple);
        const Access& access = std::get<1>(accessTuple);

        const Instant reference_acquisitionOfSignal =
            Instant::DateTime(DateTime::Parse(referenceRow[0].getString()), Scale::UTC);
        const Instant reference_timeOfClosestApproach =
            Instant::DateTime(DateTime::Parse(referenceRow[1].getString()), Scale::UTC);
        const Instant reference_lossOfSignal =
            Instant::DateTime(DateTime::Parse(referenceRow[2].getString()), Scale::UTC);
        const Duration reference_duration = Duration::Seconds(referenceRow[3].getReal());

        ASSERT_TRUE(access.getAcquisitionOfSignal().isNear(reference_acquisitionOfSignal, toleranceDuration))
            << String::Format(
                   "{} ~ {}", reference_acquisitionOfSignal.toString(), access.getAcquisitionOfSignal().toString()
               );
        ASSERT_TRUE(access.getTimeOfClosestApproach().value().isNear(reference_timeOfClosestApproach, toleranceDuration)
        )
            << String::Format(
                   "{} ~ {}",
                   reference_timeOfClosestApproach.toString(),
                   access.getTimeOfClosestApproach().value().toString()
               );
        ASSERT_TRUE(access.getLossOfSignal().isNear(reference_lossOfSignal, toleranceDuration))
            << String::Format("{} ~ {}", reference_lossOfSignal.toString(), access.getLossOfSignal().toString());
        ASSERT_TRUE(access.getDuration().isNear(reference_duration, toleranceDuration))
            << String::Format("{} ~ {}", reference_duration.toString(), access.getDuration().toString());
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Access_Generator, ComputeAccesses_2)
{
    const Instant startInstant = Instant::DateTime(DateTime(2018, 1, 1, 0, 0, 0), Scale::UTC);
    const Instant endInstant = Instant::DateTime(DateTime(2018, 1, 3, 0, 0, 0), Scale::UTC);

    const Interval interval = Interval::Closed(startInstant, endInstant);

    const LLA groundStationLla = {Angle::Degrees(0.0), Angle::Degrees(0.0), Length::Meters(20.0)};

    const auto generateSatelliteOrbit = [this, &startInstant]() -> Orbit
    {
        const Length semiMajorAxis = Length::Kilometers(7000.0);
        const double eccentricity = 0.0;
        const Angle inclination = Angle::Degrees(+45.0);
        const Angle raan = Angle::Degrees(0.0);
        const Angle aop = Angle::Degrees(0.0);
        const Angle trueAnomaly = Angle::Degrees(0.0);

        const COE coe = {semiMajorAxis, eccentricity, inclination, raan, aop, trueAnomaly};

        const Instant epoch = startInstant;
        const Derived gravitationalParameter = EarthGravitationalModel::EGM2008.gravitationalParameter_;
        const Length equatorialRadius = EarthGravitationalModel::EGM2008.equatorialRadius_;
        const double J2 = EarthGravitationalModel::EGM2008.J2_;
        const double J4 = EarthGravitationalModel::EGM2008.J4_;

        const Kepler keplerianModel = {
            coe, epoch, gravitationalParameter, equatorialRadius, J2, J4, Kepler::PerturbationType::None
        };

        const Orbit orbit = {keplerianModel, defaultEnvironment_.getCelestialObjectWithName("Earth")};

        return orbit;
    };

    const VisibilityCriterion visibilityCriterion = VisibilityCriterion::FromLineOfSight(defaultEnvironment_);

    const AccessTarget groundStationTarget =
        AccessTarget::FromLLA(visibilityCriterion, groundStationLla, defaultEarthSPtr_);

    const Trajectory groundTrajectory = groundStationTarget.getTrajectory();

    const Orbit satelliteOrbit = generateSatelliteOrbit();

    const Array<Access> accesses = defaultGenerator_.computeAccesses(interval, groundStationTarget, satelliteOrbit);

    // Reference data setup

    const File referenceDataFile = File::Path(
        Path::Parse("/app/test/OpenSpaceToolkit/Astrodynamics/Access/Generator/ComputeAccesses/Scenario 2.csv")
    );

    const Table referenceData = Table::Load(referenceDataFile, Table::Format::CSV, true);

    const Duration toleranceDuration = Duration::Seconds(0.1);

    const auto calculateAer = [](const Instant& anInstant,
                                 const Position& aFromPosition,
                                 const Position& aToPosition,
                                 const Shared<const Celestial>& anEarthSPtr) -> AER
    {
        const Vector3d referenceCoordinates_ITRF = aFromPosition.inFrame(Frame::ITRF(), anInstant).getCoordinates();

        const LLA referencePoint_LLA =
            LLA::Cartesian(referenceCoordinates_ITRF, anEarthSPtr->getEquatorialRadius(), anEarthSPtr->getFlattening());

        const Shared<const Frame> nedFrameSPtr = anEarthSPtr->getFrameAt(referencePoint_LLA, Earth::FrameType::NED);

        const Position fromPosition_NED = aFromPosition.inFrame(nedFrameSPtr, anInstant);
        const Position toPosition_NED = aToPosition.inFrame(nedFrameSPtr, anInstant);

        return AER::FromPositionToPosition(fromPosition_NED, toPosition_NED, true);
    };

    // Test

    ASSERT_EQ(referenceData.getRowCount(), accesses.getSize());

    for (const auto accessTuple : ostk::core::container::iterator::Zip(referenceData, accesses))
    {
        const auto& referenceRow = std::get<0>(accessTuple);
        const Access& access = std::get<1>(accessTuple);

        const Instant reference_acquisitionOfSignal =
            Instant::DateTime(DateTime::Parse(referenceRow[0].getString()), Scale::UTC);
        const Instant reference_timeOfClosestApproach =
            Instant::DateTime(DateTime::Parse(referenceRow[1].getString()), Scale::UTC);
        const Instant reference_lossOfSignal =
            Instant::DateTime(DateTime::Parse(referenceRow[2].getString()), Scale::UTC);
        const Duration reference_duration = Duration::Seconds(referenceRow[3].getReal());

        EXPECT_TRUE(access.getAcquisitionOfSignal().isNear(reference_acquisitionOfSignal, toleranceDuration))
            << String::Format(
                   "{} ~ {}", reference_acquisitionOfSignal.toString(), access.getAcquisitionOfSignal().toString()
               );
        EXPECT_TRUE(access.getTimeOfClosestApproach().value().isNear(reference_timeOfClosestApproach, toleranceDuration)
        )
            << String::Format(
                   "{} ~ {}",
                   reference_timeOfClosestApproach.toString(),
                   access.getTimeOfClosestApproach().value().toString()
               );
        EXPECT_TRUE(access.getLossOfSignal().isNear(reference_lossOfSignal, toleranceDuration))
            << String::Format("{} ~ {}", reference_lossOfSignal.toString(), access.getLossOfSignal().toString());
        EXPECT_TRUE(access.getDuration().isNear(reference_duration, toleranceDuration))
            << String::Format("{} ~ {}", reference_duration.toString(), access.getDuration().toString());

        const State groundStateAtTCA = groundTrajectory.getStateAt(access.getTimeOfClosestApproach().value());
        const State satelliteStateAtTCA = satelliteOrbit.getStateAt(access.getTimeOfClosestApproach().value());
        const AER aerAtTCA = calculateAer(
            access.getTimeOfClosestApproach().value(),
            groundStateAtTCA.getPosition(),
            satelliteStateAtTCA.getPosition(),
            defaultEarthSPtr_
        );

        EXPECT_LT(access.getMaxElevation().value().inDegrees() - aerAtTCA.getElevation().inDegrees(), 1e-6);
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Access_Generator, ComputeAccesses_3)
{
    const Instant startInstant = Instant::DateTime(DateTime(2018, 9, 6, 0, 0, 0), Scale::UTC);
    const Instant endInstant = Instant::DateTime(DateTime(2018, 9, 7, 0, 0, 0), Scale::UTC);

    const Interval interval = Interval::Closed(startInstant, endInstant);

    const LLA groundStationLla = {Angle::Degrees(-45.0), Angle::Degrees(-170.0), Length::Meters(5.0)};

    const auto generateSatelliteOrbit = [this, &startInstant]() -> Orbit
    {
        const TLE tle = {
            "1 39419U 13066D   18248.44969859 -.00000394  00000-0 -31796-4 0  9997",
            "2 39419  97.6313 314.6863 0012643 218.7350 141.2966 14.93878994260975"
        };

        const SGP4 orbitalModel = {tle};

        const Orbit orbit = {orbitalModel, defaultEarthSPtr_};

        return orbit;
    };

    const VisibilityCriterion visibilityCriterion = VisibilityCriterion::FromLineOfSight(defaultEnvironment_);

    const AccessTarget groundStationTarget =
        AccessTarget::FromLLA(visibilityCriterion, groundStationLla, defaultEarthSPtr_);
    const Orbit satelliteOrbit = generateSatelliteOrbit();

    const Array<Access> accesses = defaultGenerator_.computeAccesses(interval, groundStationTarget, satelliteOrbit);

    // Reference data setup

    const File referenceDataFile = File::Path(
        Path::Parse("/app/test/OpenSpaceToolkit/Astrodynamics/Access/Generator/ComputeAccesses/Scenario 3.csv")
    );

    const Table referenceData = Table::Load(referenceDataFile, Table::Format::CSV, true);

    const Duration toleranceDuration = Duration::Seconds(0.1);

    // Test

    ASSERT_EQ(referenceData.getRowCount(), accesses.getSize());

    for (const auto accessTuple : ostk::core::container::iterator::Zip(referenceData, accesses))
    {
        const auto& referenceRow = std::get<0>(accessTuple);
        const Access& access = std::get<1>(accessTuple);

        const Instant reference_acquisitionOfSignal =
            Instant::DateTime(DateTime::Parse(referenceRow[0].getString()), Scale::UTC);
        const Instant reference_timeOfClosestApproach =
            Instant::DateTime(DateTime::Parse(referenceRow[1].getString()), Scale::UTC);
        const Instant reference_lossOfSignal =
            Instant::DateTime(DateTime::Parse(referenceRow[2].getString()), Scale::UTC);
        const Duration reference_duration = Duration::Seconds(referenceRow[3].getReal());

        EXPECT_TRUE(access.getAcquisitionOfSignal().isNear(reference_acquisitionOfSignal, toleranceDuration))
            << String::Format(
                   "{} ~ {}", reference_acquisitionOfSignal.toString(), access.getAcquisitionOfSignal().toString()
               );
        EXPECT_TRUE(access.getTimeOfClosestApproach().value().isNear(reference_timeOfClosestApproach, toleranceDuration)
        )
            << String::Format(
                   "{} ~ {}",
                   reference_timeOfClosestApproach.toString(),
                   access.getTimeOfClosestApproach().value().toString()
               );
        EXPECT_TRUE(access.getLossOfSignal().isNear(reference_lossOfSignal, toleranceDuration))
            << String::Format("{} ~ {}", reference_lossOfSignal.toString(), access.getLossOfSignal().toString());
        EXPECT_TRUE(access.getDuration().isNear(reference_duration, toleranceDuration))
            << String::Format("{} ~ {}", reference_duration.toString(), access.getDuration().toString());
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Access_Generator, TimeOfClosestApproachIsARangeMinimum)
{
    // The time of closest approach is solved for as the sign change of the range derivative rather than by
    // minimizing the range. The range at the reported instant is smaller
    // than the range just before and just after it.

    const Instant startInstant = Instant::DateTime(DateTime(2018, 1, 1, 0, 0, 0), Scale::UTC);
    const Instant endInstant = Instant::DateTime(DateTime(2018, 1, 2, 0, 0, 0), Scale::UTC);
    const Interval interval = Interval::Closed(startInstant, endInstant);

    const TLE tle = {
        "1 39419U 13066D   18248.44969859 -.00000394  00000-0 -31796-4 0  9997",
        "2 39419  97.6313 314.6863 0012643 218.7350 141.2966 14.93878994260975"
    };
    const Orbit orbit = {SGP4(tle), defaultEarthSPtr_};

    const VisibilityCriterion visibilityCriterion =
        VisibilityCriterion::FromElevationInterval(ostk::mathematics::object::Interval<double>::Closed(0.0, 90.0));

    const AccessTarget accessTarget = AccessTarget::FromLLA(
        visibilityCriterion, LLA(Angle::Degrees(-45.0), Angle::Degrees(-170.0), Length::Meters(0.0)), defaultEarthSPtr_
    );

    const Array<Access> accesses = defaultGenerator_.computeAccesses(interval, accessTarget, orbit);

    ASSERT_FALSE(accesses.isEmpty());

    const Trajectory targetTrajectory = accessTarget.getTrajectory();

    const auto rangeAt = [&targetTrajectory, &orbit, this](const Instant& anInstant) -> double
    {
        const Shared<const Frame> earthFrameSPtr = defaultEarthSPtr_->getFrame();

        return (orbit.getStateAt(anInstant).getPosition().inFrame(earthFrameSPtr, anInstant).getCoordinates() -
                targetTrajectory.getStateAt(anInstant).getPosition().inFrame(earthFrameSPtr, anInstant).getCoordinates()
        )
            .norm();
    };

    for (const Access& access : accesses)
    {
        ASSERT_TRUE(access.getTimeOfClosestApproach().has_value());

        const Instant timeOfClosestApproach = access.getTimeOfClosestApproach().value();

        EXPECT_TRUE(access.getAcquisitionOfSignal() <= timeOfClosestApproach);
        EXPECT_TRUE(timeOfClosestApproach <= access.getLossOfSignal());

        // A complete pass has its closest approach strictly inside the interval, so both neighbours are farther.
        if (access.getType() == Access::Type::Complete)
        {
            const double rangeAtClosestApproach = rangeAt(timeOfClosestApproach);

            EXPECT_LT(rangeAtClosestApproach, rangeAt(timeOfClosestApproach - Duration::Seconds(1.0)));
            EXPECT_LT(rangeAtClosestApproach, rangeAt(timeOfClosestApproach + Duration::Seconds(1.0)));
        }
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Access_Generator, ComputeAccesses_4)
{
    const Instant startInstant = Instant::DateTime(DateTime(2020, 1, 1, 0, 0, 0), Scale::UTC);
    const Instant endInstant = Instant::DateTime(DateTime(2020, 1, 1, 0, 10, 0), Scale::UTC);

    const Interval interval = Interval::Closed(startInstant, endInstant);
    const Duration step = Duration::Minutes(1.0);

    const auto generateTrajectory = [&interval,
                                     &step](const Position& aStartPosition, const Velocity& aVelocity) -> Trajectory
    {
        Array<State> states = Array<State>::Empty();

        for (const auto& instant : interval.generateGrid(step))
        {
            const State state = {
                instant,
                Position::Meters(
                    aStartPosition.getCoordinates() +
                        (aVelocity.getCoordinates() * (instant - interval.getStart()).inSeconds()),
                    Frame::GCRF()
                ),
                aVelocity
            };

            states.add(state);
        }

        return Trajectory(states);
    };

    const Trajectory firstTrajectory = generateTrajectory(
        Position::Meters({0.0, 0.0, 0.0}, Frame::GCRF()), Velocity::MetersPerSecond({1.0, 0.0, 0.0}, Frame::GCRF())
    );

    const VisibilityCriterion visibilityCriterion = VisibilityCriterion::FromLineOfSight(defaultEnvironment_);

    const AccessTarget accessTarget = AccessTarget::FromTrajectory(visibilityCriterion, firstTrajectory);

    const Trajectory secondTrajectory = generateTrajectory(
        Position::Meters({0.0, 0.0, 0.0}, Frame::GCRF()), Velocity::MetersPerSecond({0.0, 0.0, 1.0}, Frame::GCRF())
    );

    {
        const auto stateFilter = [](const State& aFirstState, const State& aSecondState) -> bool
        {
            (void)aFirstState;
            (void)aSecondState;
            return true;
        };

        const Generator generator = {defaultEnvironment_, defaultStep_, defaultTolerance_, {}, stateFilter};

        const Array<Access> accesses = generator.computeAccesses(interval, accessTarget, secondTrajectory);

        EXPECT_EQ(1, accesses.getSize());

        const Duration toleranceDuration = Duration::Microseconds(1.0);

        EXPECT_TRUE(accesses.at(0).getAcquisitionOfSignal().isNear(startInstant, toleranceDuration));
        EXPECT_TRUE(accesses.at(0).getLossOfSignal().isNear(endInstant, toleranceDuration));
    }

    {
        const auto stateFilter = [](const State& aFirstState, const State& aSecondState) -> bool
        {
            (void)aSecondState;
            return (aFirstState.getInstant() - Instant::DateTime(DateTime(2020, 1, 1, 0, 5, 0), Scale::UTC))
                       .getAbsolute() >= Duration::Minutes(2.0);
        };

        const Generator generator = {defaultEnvironment_, defaultStep_, defaultTolerance_, {}, stateFilter};

        const Array<Access> accesses = generator.computeAccesses(interval, accessTarget, secondTrajectory);

        EXPECT_EQ(2, accesses.getSize());

        const Duration toleranceDuration = Duration::Microseconds(1.0);

        EXPECT_TRUE(accesses.at(0).getAcquisitionOfSignal().isNear(startInstant, toleranceDuration));
        EXPECT_TRUE(accesses.at(0).getLossOfSignal().isNear(
            Instant::DateTime(DateTime(2020, 1, 1, 0, 3, 0), Scale::UTC), toleranceDuration
        ));

        EXPECT_TRUE(accesses.at(1).getAcquisitionOfSignal().isNear(
            Instant::DateTime(DateTime(2020, 1, 1, 0, 7, 0), Scale::UTC), toleranceDuration
        ));
        EXPECT_TRUE(accesses.at(1).getLossOfSignal().isNear(endInstant, toleranceDuration));
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Access_Generator, ComputeAccesses)
{
    {
        const Instant startInstant = Instant::J2000();
        const Instant endInstant = startInstant + Duration::Days(1.0);
        const Interval interval = Interval::Closed(startInstant, endInstant);

        const TLE tle = {
            "1 39419U 13066D   18248.44969859 -.00000394  00000-0 -31796-4 0  9997",
            "2 39419  97.6313 314.6863 0012643 218.7350 141.2966 14.93878994260975"
        };

        const SGP4 sgp4 = SGP4(tle);
        const Orbit orbit = Orbit(sgp4, defaultEarthSPtr_);

        const ostk::mathematics::object::Interval<double> azimuthInterval =
            ostk::mathematics::object::Interval<double>::Closed(0.0, 360.0);
        const ostk::mathematics::object::Interval<double> elevationInterval =
            ostk::mathematics::object::Interval<double>::Closed(0.0, 90.0);
        const ostk::mathematics::object::Interval<double> rangeInterval =
            ostk::mathematics::object::Interval<double>::Closed(0.0, 1.0e10);

        const VisibilityCriterion visibilityCriterion =
            VisibilityCriterion::FromAERInterval(azimuthInterval, elevationInterval, rangeInterval);

        const AccessTarget accessTarget = AccessTarget::FromLLA(
            visibilityCriterion,
            LLA(Angle::Degrees(53.406), Angle::Degrees(-6.225), Length::Meters(50.5)),
            defaultEarthSPtr_
        );

        const AccessTarget trajectoryTarget = AccessTarget::FromTrajectory(visibilityCriterion, orbit);

        // Array of targets

        {
            EXPECT_THROW(defaultGenerator_.computeAccesses(interval, {}, orbit), ostk::core::error::runtime::Undefined);

            EXPECT_THROW(
                defaultGenerator_.computeAccesses(interval, {trajectoryTarget}, orbit, true),
                ostk::core::error::RuntimeError
            );

            EXPECT_THROW(
                defaultGenerator_.computeAccesses(interval, {trajectoryTarget, accessTarget}, orbit, true),
                ostk::core::error::RuntimeError
            );
        }

        // Single target

        {
            EXPECT_THROW(
                defaultGenerator_.computeAccesses(interval, trajectoryTarget, orbit, true),
                ostk::core::error::RuntimeError
            );
        }
    }

    {
        const TLE tle = {
            "1 60504U 24149AN  24293.10070306  .00000000  00000-0  58313-3 0    08",
            "2 60504  97.4383   7.6998 0003154 274.9510 182.9597 15.19652001  9607",
        };
        const SGP4 sgp4 = SGP4(tle);
        const Orbit toTrajectory = Orbit(sgp4, defaultEnvironment_.getCelestialObjectWithName("Earth"));

        const Instant startInstant = Instant::Parse("2024-10-19 02:25:00.744.384", Scale::UTC);
        const Instant endInstant = startInstant + Duration::Hours(6.0);
        const Interval interval = Interval::Closed(startInstant, endInstant);

        const Array<LLA> LLAs = {
            LLA(Angle::Degrees(53.406), Angle::Degrees(-6.225), Length::Meters(50.5)),
            LLA(Angle::Degrees(13.51), Angle::Degrees(144.82), Length::Meters(46)),
            LLA(Angle::Degrees(42.77), Angle::Degrees(141.62), Length::Meters(100)),
            LLA(Angle::Degrees(47.2393), Angle::Degrees(-119.88515), Length::Meters(392.5)),
            LLA(Angle::Degrees(78.22702), Angle::Degrees(15.38624), Length::Meters(493)),
            LLA(Angle::Degrees(60.674), Angle::Degrees(17.142), Length::Meters(100)),
            LLA(Angle::Degrees(37.7716), Angle::Degrees(-122.4135), Length::Meters(100)),
            LLA(Angle::Degrees(69.09), Angle::Degrees(17.6986), Length::Meters(12)),
            LLA(Angle::Degrees(78.23164), Angle::Degrees(15.37725), Length::Meters(483)),
            LLA(Angle::Degrees(-72.0021), Angle::Degrees(2.5251), Length::Meters(1401)),
            LLA(Angle::Degrees(-25.89), Angle::Degrees(27.71), Length::Meters(1562.66)),
            LLA(Angle::Degrees(-46.53), Angle::Degrees(168.38), Length::Meters(13.65)),
            LLA(Angle::Degrees(71.275), Angle::Degrees(-156.806), Length::Meters(24)),
            LLA(Angle::Degrees(-52.9351), Angle::Degrees(-70.8713), Length::Meters(23))
        };

        // AER Interval visibility criterion, multiple targets

        {
            const ostk::mathematics::object::Interval<double> azimuthInterval =
                ostk::mathematics::object::Interval<double>::Closed(0.0, 360.0);
            const ostk::mathematics::object::Interval<double> elevationInterval =
                ostk::mathematics::object::Interval<double>::Closed(0.0, 90.0);
            const ostk::mathematics::object::Interval<double> rangeInterval =
                ostk::mathematics::object::Interval<double>::Closed(0.0, 1.0e10);

            const VisibilityCriterion visibilityCriterion =
                VisibilityCriterion::FromAERInterval(azimuthInterval, elevationInterval, rangeInterval);

            Array<AccessTarget> accessTargets = LLAs.map<AccessTarget>(
                [&visibilityCriterion, this](const LLA& lla) -> AccessTarget
                {
                    return AccessTarget::FromLLA(visibilityCriterion, lla, defaultEarthSPtr_);
                }
            );

            const Array<Array<Access>> accessesPerTarget =
                defaultGenerator_.computeAccesses(interval, accessTargets, toTrajectory);

            ASSERT_EQ(accessesPerTarget.getSize(), accessTargets.getSize());

            for (Index i = 0; i < accessesPerTarget.getSize(); ++i)
            {
                const Array<Access> accesses = accessesPerTarget.at(i);
                const AccessTarget accessTarget = accessTargets.at(i);

                const Array<Access> expectedAccesses =
                    defaultGenerator_.computeAccesses(interval, accessTarget, toTrajectory);

                ASSERT_EQ(accesses.getSize(), expectedAccesses.getSize());

                for (Index j = 0; j < accesses.getSize(); ++j)
                {
                    const Access& access = accesses.at(j);
                    const Access& expectedAccess = expectedAccesses.at(j);

                    EXPECT_TRUE(access.getAcquisitionOfSignal().isNear(
                        expectedAccess.getAcquisitionOfSignal(), Duration::Microseconds(1.0)
                    )) << access.getAcquisitionOfSignal().toString()
                       << " ~ " << expectedAccess.getAcquisitionOfSignal().toString();
                    EXPECT_TRUE(access.getTimeOfClosestApproach().value().isNear(
                        expectedAccess.getTimeOfClosestApproach().value(), Duration::Microseconds(1.0)
                    )) << access.getTimeOfClosestApproach().value().toString()
                       << " ~ " << expectedAccess.getTimeOfClosestApproach().value().toString();
                    EXPECT_TRUE(
                        access.getLossOfSignal().isNear(expectedAccess.getLossOfSignal(), Duration::Microseconds(1.0))
                    ) << access.getLossOfSignal().toString()
                      << " ~ " << expectedAccess.getLossOfSignal().toString();
                    EXPECT_TRUE(access.getDuration().isNear(expectedAccess.getDuration(), Duration::Microseconds(1.0)))
                        << access.getDuration().toString() << " ~ " << expectedAccess.getDuration().toString();
                }
            }
        }

        // Elevation Interval visibility criterion, multiple targets

        {
            const ostk::mathematics::object::Interval<double> elevationInterval =
                ostk::mathematics::object::Interval<double>::Closed(0.0, 90.0);

            const VisibilityCriterion visibilityCriterion =
                VisibilityCriterion::FromElevationInterval(elevationInterval);

            Array<AccessTarget> accessTargets = LLAs.map<AccessTarget>(
                [&visibilityCriterion, this](const LLA& lla) -> AccessTarget
                {
                    return AccessTarget::FromLLA(visibilityCriterion, lla, defaultEarthSPtr_);
                }
            );

            const Array<Array<Access>> accessesPerTarget =
                defaultGenerator_.computeAccesses(interval, accessTargets, toTrajectory);

            ASSERT_EQ(accessesPerTarget.getSize(), accessTargets.getSize());

            for (Index i = 0; i < accessesPerTarget.getSize(); ++i)
            {
                const Array<Access> accesses = accessesPerTarget.at(i);
                const AccessTarget accessTarget = accessTargets.at(i);

                const Array<Access> expectedAccesses =
                    defaultGenerator_.computeAccesses(interval, accessTarget, toTrajectory);

                ASSERT_EQ(accesses.getSize(), expectedAccesses.getSize());

                for (Index j = 0; j < accesses.getSize(); ++j)
                {
                    const Access& access = accesses.at(j);
                    const Access& expectedAccess = expectedAccesses.at(j);

                    EXPECT_TRUE(access.getAcquisitionOfSignal().isNear(
                        expectedAccess.getAcquisitionOfSignal(), Duration::Microseconds(1.0)
                    )) << access.getAcquisitionOfSignal().toString()
                       << " ~ " << expectedAccess.getAcquisitionOfSignal().toString();
                    EXPECT_TRUE(access.getTimeOfClosestApproach().value().isNear(
                        expectedAccess.getTimeOfClosestApproach().value(), Duration::Microseconds(1.0)
                    )) << access.getTimeOfClosestApproach().value().toString()
                       << " ~ " << expectedAccess.getTimeOfClosestApproach().value().toString();
                    EXPECT_TRUE(
                        access.getLossOfSignal().isNear(expectedAccess.getLossOfSignal(), Duration::Microseconds(1.0))
                    ) << access.getLossOfSignal().toString()
                      << " ~ " << expectedAccess.getLossOfSignal().toString();
                    EXPECT_TRUE(access.getDuration().isNear(expectedAccess.getDuration(), Duration::Microseconds(1.0)))
                        << access.getDuration().toString() << " ~ " << expectedAccess.getDuration().toString();
                }
            }
        }

        // Elevation Interval visibility criterion, target with state filter that always returns false

        {
            const auto stateFilter = [](const State& aFirstState, const State& aSecondState) -> bool
            {
                (void)aFirstState;
                (void)aSecondState;
                return false;
            };

            const Generator generator =
                Generator(defaultEnvironment_, Duration::Minutes(1.0), Duration::Seconds(5.0), {}, stateFilter);

            const ostk::mathematics::object::Interval<double> elevationInterval =
                ostk::mathematics::object::Interval<double>::Closed(0.0, 90.0);

            const VisibilityCriterion visibilityCriterion =
                VisibilityCriterion::FromElevationInterval(elevationInterval);

            const AccessTarget accessTarget = AccessTarget::FromLLA(visibilityCriterion, LLAs[0], defaultEarthSPtr_);

            const Array<Access> accesses = generator.computeAccesses(interval, accessTarget, toTrajectory);

            ASSERT_EQ(accesses.getSize(), 0);
        }

        // Elevation Interval visibility criterion, target with state filter excluding a window within an access
        // Unlike the always-false filter above, this yields coarse intervals that must be refined. The window bounds
        // fall between grid points, so the refined endpoints only match them if the state filter is applied when
        // refining crossings, not just on the coarse grid.
        //
        // Grid (1 min):  |     |     |     |     |     |     |     |
        // Reference:     [=========================================]
        // Excluded by state filter:     [xxxxxxxxxxxxxxxxx]
        // Expected:      [==============]                 [========]
        //                AOS          start     TCA      end     LOS

        {
            const ostk::mathematics::object::Interval<double> elevationInterval =
                ostk::mathematics::object::Interval<double>::Closed(0.0, 90.0);

            const VisibilityCriterion visibilityCriterion =
                VisibilityCriterion::FromElevationInterval(elevationInterval);

            // High latitude target, so that the sun-synchronous orbit passes over it within the interval
            const AccessTarget accessTarget = AccessTarget::FromLLA(visibilityCriterion, LLAs[4], defaultEarthSPtr_);

            const Array<Access> referenceAccesses =
                defaultGenerator_.computeAccesses(interval, accessTarget, toTrajectory);

            ASSERT_FALSE(referenceAccesses.isEmpty());

            Access referenceAccess = referenceAccesses.getFirst();

            for (const Access& access : referenceAccesses)
            {
                if (access.getDuration() > referenceAccess.getDuration())
                {
                    referenceAccess = access;
                }
            }

            // The excluded window must fit within the access for it to be split in two
            ASSERT_GT(referenceAccess.getDuration(), Duration::Minutes(2.0));

            // Non-integer offset, to keep the window bounds off the 1 minute grid starting at the acquisition of signal
            const Instant windowStartInstant =
                referenceAccess.getTimeOfClosestApproach().value() - Duration::Seconds(45.5);
            const Instant windowEndInstant =
                referenceAccess.getTimeOfClosestApproach().value() + Duration::Seconds(45.5);

            const auto stateFilter = [windowStartInstant,
                                      windowEndInstant](const State& aFirstState, const State& aSecondState) -> bool
            {
                (void)aFirstState;
                return (aSecondState.getInstant() < windowStartInstant) ||
                       (aSecondState.getInstant() > windowEndInstant);
            };

            const Generator generator = {defaultEnvironment_, defaultStep_, defaultTolerance_, {}, stateFilter};

            const Array<Access> accesses = generator.computeAccesses(
                Interval::Closed(referenceAccess.getAcquisitionOfSignal(), referenceAccess.getLossOfSignal()),
                accessTarget,
                toTrajectory
            );

            ASSERT_EQ(accesses.getSize(), 2);
            EXPECT_TRUE(accesses[0].getLossOfSignal().isNear(windowStartInstant, Duration::Milliseconds(1.0)))
                << accesses[0].getLossOfSignal().toString() << " ~ " << windowStartInstant.toString();
            EXPECT_TRUE(accesses[1].getAcquisitionOfSignal().isNear(windowEndInstant, Duration::Milliseconds(1.0)))
                << accesses[1].getAcquisitionOfSignal().toString() << " ~ " << windowEndInstant.toString();
        }
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Access_Generator, ComputeAccesses_5)
{
    // Regression test for a bug where elevation intervals were not being correctly computed if the trajectory target
    // was fixed

    {
        const Instant instant = Instant::J2000();
        const Position position = Position::Meters({7e6, 0.0, 0.0}, Frame::GCRF());
        const Velocity velocity = Velocity::MetersPerSecond({0.0, 0.0, 8e3}, Frame::GCRF());

        const Orbit orbit = {
            Kepler(
                COE::Cartesian({position, velocity}, defaultEarthSPtr_->getGravitationalParameter()),
                instant,
                defaultEarthSPtr_->getGravitationalParameter(),
                defaultEarthSPtr_->getEquatorialRadius(),
                EarthGravitationalModel::EGM2008.J2_,
                EarthGravitationalModel::EGM2008.J4_,
                Kepler::PerturbationType::J2
            ),
            defaultEarthSPtr_
        };

        const LLA lla = {
            Angle::Degrees(90.0),
            Angle::Degrees(0.0),
            Length::Meters(0.0),
        };

        const Trajectory trajectory = Trajectory::Position(Position::Meters(
            lla.toCartesian(defaultEarthSPtr_->getEquatorialRadius(), defaultEarthSPtr_->getFlattening()), Frame::ITRF()
        ));

        const VisibilityCriterion visibilityCriterion =
            VisibilityCriterion::FromElevationInterval(ostk::mathematics::object::Interval<double>::Closed(5.0, 90.0));

        const AccessTarget accessTarget = AccessTarget::FromTrajectory(visibilityCriterion, trajectory);

        const Generator generator =
            Generator(defaultEnvironment_, Duration::Minutes(1.0), Duration::Seconds(5.0), {}, {});

        const Array<Access> accesses =
            generator.computeAccesses(Interval::Closed(instant, instant + Duration::Hours(6.0)), accessTarget, orbit);

        EXPECT_EQ(accesses.getSize(), 3);
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Access_Generator, ComputeAccesses_6)
{
    // Ensure no interpolation is performed outside of the analysis interval at the end of the interval
    // Expects a single complete access ending somewhere between [analysis end - step, analysis end]

    {
        const Instant instant = Instant::J2000();
        const Position position = Position::Meters({7e6, 0.0, 0.0}, Frame::GCRF());
        const Velocity velocity = Velocity::MetersPerSecond({0.0, 0.0, 8e3}, Frame::GCRF());

        const Orbit orbit = {
            Kepler(
                COE::Cartesian({position, velocity}, defaultEarthSPtr_->getGravitationalParameter()),
                instant,
                defaultEarthSPtr_->getGravitationalParameter(),
                defaultEarthSPtr_->getEquatorialRadius(),
                EarthGravitationalModel::EGM2008.J2_,
                EarthGravitationalModel::EGM2008.J4_,
                Kepler::PerturbationType::J2
            ),
            defaultEarthSPtr_
        };

        // The interval is chosen such that there is a single complete access ending somewhere between [analysis end -
        // step, analysis end]

        const Interval interval = Interval::Closed(
            Instant::Parse("2000-01-01 15:00:30.000.000.000", Scale::UTC),
            Instant::Parse("2000-01-01 16:34:00.000.000.000", Scale::UTC)
        );

        const Orbit tabulatedOrbit = {
            Tabulated(
                orbit.getStatesAt(interval.generateGrid(Duration::Seconds(20.0))),
                Interpolator::Type::BarycentricRational,
                Frame::GCRF(),
                1
            ),
            defaultEarthSPtr_
        };

        const LLA lla = {
            Angle::Degrees(90.0),
            Angle::Degrees(0.0),
            Length::Meters(0.0),
        };

        const VisibilityCriterion visibilityCriterion =
            VisibilityCriterion::FromElevationInterval(ostk::mathematics::object::Interval<double>::Closed(5.0, 90.0));

        const AccessTarget accessTarget =
            AccessTarget::FromPosition(visibilityCriterion, Position::FromLLA(lla, defaultEarthSPtr_));

        const Generator generator =
            Generator(defaultEnvironment_, Duration::Minutes(1.0), Duration::Seconds(5.0), {}, {});

        const Array<Access> accesses = generator.computeAccesses(interval, accessTarget, tabulatedOrbit);

        EXPECT_EQ(accesses.getSize(), 1);

        EXPECT_EQ(accesses[0].getType(), Access::Type::Complete);

        EXPECT_LT(interval.getEnd() - accesses[0].getLossOfSignal(), generator.getStep());
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Access_Generator, ComputeAccesses_7)
{
    // Ensure we do not overshoot a gap in accesses at the end of the analysis interval.

    {
        // Create an orbit that is directly overhead the North Pole at its epoch.
        const Instant orbitEpoch = Instant::Parse("2025-01-01T00:00:00", Scale::UTC, DateTime::Format::ISO8601);
        const Position position = Position::Meters({0.0, 0.0, 7e6}, Frame::GCRF());
        const Velocity velocity = Velocity::MetersPerSecond({8e3, 0.0, 0.0}, Frame::GCRF());

        const Orbit orbit = {
            Kepler(
                COE::Cartesian({position, velocity}, defaultEarthSPtr_->getGravitationalParameter()),
                orbitEpoch,
                defaultEarthSPtr_->getGravitationalParameter(),
                defaultEarthSPtr_->getEquatorialRadius(),
                EarthGravitationalModel::EGM2008.J2_,
                EarthGravitationalModel::EGM2008.J4_,
                Kepler::PerturbationType::J2
            ),
            defaultEarthSPtr_
        };

        // Create an AccessTarget at the North Pole, with a "blind spot" between 85 and 90 degrees elevation (i.e.
        // directly overhead)
        const LLA lla = {
            Angle::Degrees(90.0),
            Angle::Degrees(0.0),
            Length::Meters(0.0),
        };

        const VisibilityCriterion visibilityCriterion =
            VisibilityCriterion::FromElevationInterval(ostk::mathematics::object::Interval<double>::Closed(0.0, 85.0));

        const AccessTarget accessTarget =
            AccessTarget::FromPosition(visibilityCriterion, Position::FromLLA(lla, defaultEarthSPtr_));

        // Compute Accesses
        // Choose the analysis interval and step size such that:
        // - Exactly 1 coarse instant is out-of-access (at the orbitEpoch).
        // - The final coarse instant is less than one step after the previous coarse instant, and is in-access.
        // - The final coarse instant, minus one step (2024-12-31 23:59:30), is in-access.
        // 2024-12-31 23:57:00 [UTC] | inAccess: 1
        // 2024-12-31 23:58:00 [UTC] | inAccess: 1
        // 2024-12-31 23:59:00 [UTC] | inAccess: 1
        //     2024-12-31 23:59:30 [UTC] | inAccess: 1 (not a coarse instant)
        // 2025-01-01 00:00:00 [UTC] | inAccess: 0
        // 2025-01-01 00:00:30 [UTC] | inAccess: 1 (final coarse instant)
        const Interval accessAnalysisInterval =
            Interval::Closed(orbitEpoch - Duration::Minutes(3.0), orbitEpoch + Duration::Seconds(30.0));

        const Generator generator =
            Generator(defaultEnvironment_, Duration::Seconds(60.0), Duration::Seconds(5.0), {}, {});

        const Array<Access> accesses = generator.computeAccesses(accessAnalysisInterval, accessTarget, orbit);

        // Expect 2 partial accesses; one before the satellite reaches overhead, and one ending at the end of the
        // analysis interval.
        EXPECT_EQ(accesses.getSize(), 2);

        EXPECT_EQ(accesses[0].getType(), Access::Type::Partial);
        EXPECT_EQ(accesses[1].getType(), Access::Type::Partial);
        EXPECT_EQ(accesses[1].getInterval().getEnd(), accessAnalysisInterval.getEnd());
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Access_Generator, ComputeAccesses_8)
{
    // Ensure that accesses not found by the coarse search are not inadvertedly used when computing precise crossings.

    {
        // Create an orbit that is directly overhead the North Pole at its epoch, and flies "west to east" (270 -> 90
        // degrees azimuth)
        const Instant orbitEpoch = Instant::Parse("2025-01-01T00:00:00", Scale::UTC, DateTime::Format::ISO8601);
        const Position position = Position::Meters({0.0, 0.0, 7e6}, Frame::ITRF()).inFrame(Frame::GCRF(), orbitEpoch);
        const Velocity velocity =
            Velocity::MetersPerSecond({0.0, 8e3, 0.0}, Frame::ITRF()).inFrame(position, Frame::GCRF(), orbitEpoch);

        const Orbit orbit = {
            Kepler(
                COE::Cartesian({position, velocity}, defaultEarthSPtr_->getGravitationalParameter()),
                orbitEpoch,
                defaultEarthSPtr_->getGravitationalParameter(),
                defaultEarthSPtr_->getEquatorialRadius(),
                EarthGravitationalModel::EGM2008.J2_,
                EarthGravitationalModel::EGM2008.J4_,
                Kepler::PerturbationType::None
            ),
            defaultEarthSPtr_
        };

        // Create an AccessTarget at the North Pole with an azimuth-elevation mask such that:
        // - Access 1 (~orbitEpoch - 1 orbital period) is longer than the coarse step size
        // - Access 2 (~orbitEpoch) is shorter than the coarse step size
        // - Access 3 (~orbitEpoch + 1 orbital period) is longer than the coarse step size
        // - The midpoint of [<coarse LOS of Access 1> + 1 step, <coarse AOS of Access 3>] falls within Access 2
        const LLA lla = {
            Angle::Degrees(90.0),
            Angle::Degrees(0.0),
            Length::Meters(0.0),
        };

        // - A "tall blockage" around 270 -> 90 azimuth makes Access 2 shorter, but doesn't affect Access 1 or 3
        // - A "low point" around 295 azimuth makes Access 3's AOS earlier, which is needed so that the midpoint between
        // the coarse LOS of Access 1 and coarse AOS of Access 3 falls within Access 2.
        const ostk::core::container::Map<double, double> azimuthElevationMask = {
            {1.0, 5.0},
            {1.5, 0.0},
            {2.0, 0.0},
            {84.0, 5.0},
            {85.0, 55.0},
            {95.0, 55.0},
            {96.0, 5.0},
            {264.0, 5.0},
            {265.0, 87.0},
            {275.0, 87.0},
            {276.0, 5.0},
            {290.0, -5.0},
            {300.0, -5.0},
            {359.0, 0.0}
        };
        const ostk::mathematics::object::Interval<double> rangeRange =
            ostk::mathematics::object::Interval<double>::Closed(0.0, 10000e3);

        const VisibilityCriterion visibilityCriterion =
            VisibilityCriterion::FromAERMask(azimuthElevationMask, rangeRange);

        const AccessTarget accessTarget =
            AccessTarget::FromPosition(visibilityCriterion, Position::FromLLA(lla, defaultEarthSPtr_));

        // Compute Accesses
        // Choose the analysis interval and step size such that Access 2 is not found in the coarse search.
        const Interval accessAnalysisInterval = Interval::Closed(
            orbitEpoch - Duration::Hours(2.0) + Duration::Minutes(1.0), orbitEpoch + Duration::Hours(2.0)
        );

        const Generator generator =
            Generator(defaultEnvironment_, Duration::Seconds(120.0), Duration::Seconds(5.0), {}, {});

        const Array<Access> accesses = generator.computeAccesses(accessAnalysisInterval, accessTarget, orbit);

        // Expect 2 accesses (1 and 3)
        EXPECT_EQ(accesses.getSize(), 2);

        // Regression test; if Access 2 was found when computing precise crossings for Access 3, then Access 3 would be
        // around 2 hours long.
        EXPECT_LT(accesses[1].getInterval().getDuration(), Duration::Minutes(20.0));
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Access_Generator, ComputeAccesses_FixedTargetsCoarseIntervals)
{
    // The batched fixed-target path builds the coarse access intervals from visibility transitions while stepping,
    // and evaluates elevation bounds in sine space. Check it against a brute-force oracle: the geocentric elevation of
    // every target at every grid instant, grouped into closed runs from the first to the last visible grid instant.
    // The analysis interval starts and ends inside accesses, so runs open at the first and at the last grid instant
    // are covered, and the elevation upper bound is below 90 deg, so high passes are split in two.

    const Instant epoch = Instant::DateTime(DateTime(2025, 1, 1, 0, 0, 0), Scale::UTC);
    const Orbit orbit = Orbit::SunSynchronous(
        epoch, Length::Kilometers(500.0), ostk::physics::time::Time(10, 30, 0), defaultEarthSPtr_
    );

    const double lowerBound_deg = 10.0;
    const double upperBound_deg = 75.0;
    const VisibilityCriterion visibilityCriterion = VisibilityCriterion::FromElevationInterval(
        ostk::mathematics::object::Interval<double>::Closed(lowerBound_deg, upperBound_deg)
    );

    Array<AccessTarget> accessTargets = Array<AccessTarget>::Empty();
    for (double latitude_deg = -60.0; latitude_deg <= 60.0; latitude_deg += 20.0)
    {
        for (double longitude_deg = -180.0; longitude_deg < 180.0; longitude_deg += 30.0)
        {
            accessTargets.add(AccessTarget::FromLLA(
                visibilityCriterion,
                LLA(Angle::Degrees(latitude_deg), Angle::Degrees(longitude_deg), Length::Meters(0.0)),
                defaultEarthSPtr_
            ));
        }
    }

    const Generator generator = {defaultEnvironment_, Duration::Seconds(30.0), defaultTolerance_};

    // Start and end the analysis interval inside accesses of the first targets that have one.
    const Array<Array<Access>> referenceAccesses =
        generator.computeAccesses(Interval::Closed(epoch, epoch + Duration::Hours(12.0)), accessTargets, orbit, true);

    std::optional<Instant> startInstant;
    std::optional<Instant> endInstant;
    for (const Array<Access>& accesses : referenceAccesses)
    {
        for (const Access& access : accesses)
        {
            if (access.getDuration() < Duration::Minutes(2.0))
            {
                continue;
            }

            const Instant midInstant = access.getAcquisitionOfSignal() + access.getDuration() / 2.0;

            if (!startInstant.has_value() && midInstant < epoch + Duration::Hours(3.0))
            {
                startInstant = midInstant;
            }

            if (midInstant > epoch + Duration::Hours(9.0))
            {
                endInstant = midInstant;
            }
        }
    }

    ASSERT_TRUE(startInstant.has_value());
    ASSERT_TRUE(endInstant.has_value());

    const Interval analysisInterval = Interval::Closed(startInstant.value(), endInstant.value());

    const Array<Array<Access>> accessesPerTarget =
        generator.computeAccesses(analysisInterval, accessTargets, orbit, true);

    ASSERT_EQ(accessesPerTarget.getSize(), accessTargets.getSize());

    // Oracle
    const Array<Instant> instants = analysisInterval.generateGrid(generator.getStep());

    Array<Vector3d> satellitePositions_ITRF = Array<Vector3d>::Empty();
    for (const Instant& instant : instants)
    {
        satellitePositions_ITRF.add(orbit.getStateAt(instant).inFrame(Frame::ITRF()).getPosition().getCoordinates());
    }

    const double lowerBound_rad = lowerBound_deg * M_PI / 180.0;
    const double upperBound_rad = upperBound_deg * M_PI / 180.0;

    Index runCount = 0;
    bool hasRunOpenAtStart = false;
    bool hasRunOpenAtEnd = false;

    for (Index i = 0; i < accessTargets.getSize(); ++i)
    {
        const Vector3d targetPosition_ITRF = accessTargets[i].getPosition(defaultEarthSPtr_).getCoordinates();

        Array<Interval> expectedIntervals = Array<Interval>::Empty();
        std::optional<Index> runStartIndex;

        for (Index k = 0; k < instants.getSize(); ++k)
        {
            const Vector3d dx = satellitePositions_ITRF[k] - targetPosition_ITRF;
            const double elevation_rad = std::asin(dx.dot(targetPosition_ITRF.normalized()) / dx.norm());
            const bool inAccess = (elevation_rad > lowerBound_rad) && (elevation_rad < upperBound_rad);

            if (inAccess && !runStartIndex.has_value())
            {
                runStartIndex = k;
            }

            if (!inAccess && runStartIndex.has_value())
            {
                expectedIntervals.add(Interval::Closed(instants[runStartIndex.value()], instants[k - 1]));
                runStartIndex.reset();
            }
        }

        if (runStartIndex.has_value())
        {
            expectedIntervals.add(Interval::Closed(instants[runStartIndex.value()], instants.getLast()));
        }

        const Array<Access>& accesses = accessesPerTarget[i];

        ASSERT_EQ(accesses.getSize(), expectedIntervals.getSize()) << "Target " << i;

        for (Index j = 0; j < accesses.getSize(); ++j)
        {
            EXPECT_EQ(accesses[j].getAcquisitionOfSignal(), expectedIntervals[j].getStart()) << "Target " << i;
            EXPECT_EQ(accesses[j].getLossOfSignal(), expectedIntervals[j].getEnd()) << "Target " << i;

            hasRunOpenAtStart = hasRunOpenAtStart || (expectedIntervals[j].getStart() == instants.getFirst());
            hasRunOpenAtEnd = hasRunOpenAtEnd || (expectedIntervals[j].getEnd() == instants.getLast());
        }

        runCount += accesses.getSize();
    }

    EXPECT_GT(runCount, 50);
    EXPECT_TRUE(hasRunOpenAtStart);
    EXPECT_TRUE(hasRunOpenAtEnd);

    // The refined accesses of the batched path match the single-target path, for a subset of targets.
    {
        const Array<Array<Access>> refinedAccessesPerTarget =
            generator.computeAccesses(analysisInterval, accessTargets, orbit);

        for (Index i = 0; i < accessTargets.getSize(); i += 7)
        {
            const Array<Access> expectedAccesses = generator.computeAccesses(analysisInterval, accessTargets[i], orbit);

            ASSERT_EQ(refinedAccessesPerTarget[i].getSize(), expectedAccesses.getSize());

            for (Index j = 0; j < expectedAccesses.getSize(); ++j)
            {
                EXPECT_EQ(
                    refinedAccessesPerTarget[i][j].getAcquisitionOfSignal(),
                    expectedAccesses[j].getAcquisitionOfSignal()
                );
                EXPECT_EQ(refinedAccessesPerTarget[i][j].getLossOfSignal(), expectedAccesses[j].getLossOfSignal());
            }
        }
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Access_Generator, SetStep)
{
    {
        const Duration step = Duration::Seconds(1.0);

        EXPECT_NO_THROW(defaultGenerator_.setStep(step));
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Access_Generator, SetTolerance)
{
    {
        const Duration tolerance = Duration::Seconds(1.0);

        EXPECT_NO_THROW(defaultGenerator_.setTolerance(tolerance));
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Access_Generator, SetAccessFilter)
{
    {
        const auto accessFilter = [](const Access&) -> bool
        {
            return true;
        };

        EXPECT_NO_THROW(defaultGenerator_.setAccessFilter(accessFilter));

        EXPECT_NO_THROW(defaultGenerator_.setAccessFilter({}));
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Access_Generator, SetStateFilter)
{
    {
        const auto stateFilter = [](const State&, const State&) -> bool
        {
            return true;
        };

        EXPECT_NO_THROW(defaultGenerator_.setStateFilter(stateFilter));

        EXPECT_NO_THROW(defaultGenerator_.setStateFilter({}));
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Access_Generator, AerRanges_1)
{
    {
        // Access computation

        const ostk::mathematics::object::Interval<double> azimuthRange =
            ostk::mathematics::object::Interval<double>::Closed(0.0, 360.0);
        const ostk::mathematics::object::Interval<double> elevationRange =
            ostk::mathematics::object::Interval<double>::Closed(60.0, 90.0);
        const ostk::mathematics::object::Interval<double> rangeRange =
            ostk::mathematics::object::Interval<double>::Closed(0.0, 10000e3);

        const VisibilityCriterion visibilityCriterion =
            VisibilityCriterion::FromAERInterval(azimuthRange, elevationRange, rangeRange);

        const Instant startInstant = Instant::DateTime(DateTime(2018, 1, 1, 0, 0, 0), Scale::UTC);
        const Instant endInstant = Instant::DateTime(DateTime(2018, 1, 10, 0, 0, 0), Scale::UTC);

        const Interval interval = Interval::Closed(startInstant, endInstant);

        const LLA groundStationLla = {Angle::Degrees(47.8864), Angle::Degrees(106.906), Length::Meters(10.0)};

        const auto generateSatelliteOrbit = [this, &startInstant]() -> Orbit
        {
            const Length semiMajorAxis = Length::Kilometers(6878.14);
            const double eccentricity = 0.0;
            const Angle inclination = Angle::Degrees(97.5034);
            const Angle raan = Angle::Degrees(0.0);
            const Angle aop = Angle::Degrees(0.0);
            const Angle trueAnomaly = Angle::Degrees(0.0);

            const COE coe = {semiMajorAxis, eccentricity, inclination, raan, aop, trueAnomaly};

            const Instant epoch = startInstant;
            const Derived gravitationalParameter = EarthGravitationalModel::EGM2008.gravitationalParameter_;
            const Length equatorialRadius = EarthGravitationalModel::EGM2008.equatorialRadius_;
            const double J2 = EarthGravitationalModel::EGM2008.J2_;
            const double J4 = EarthGravitationalModel::EGM2008.J4_;

            const Kepler keplerianModel = {
                coe, epoch, gravitationalParameter, equatorialRadius, J2, J4, Kepler::PerturbationType::J2
            };

            const Orbit orbit = {keplerianModel, defaultEnvironment_.getCelestialObjectWithName("Earth")};

            return orbit;
        };

        const AccessTarget groundStationTarget =
            AccessTarget::FromLLA(visibilityCriterion, groundStationLla, defaultEarthSPtr_);
        const Orbit satelliteOrbit = generateSatelliteOrbit();

        const Array<Access> accesses = defaultGenerator_.computeAccesses(interval, groundStationTarget, satelliteOrbit);

        // Reference data setup

        const File referenceDataFile =
            File::Path(Path::Parse("/app/test/OpenSpaceToolkit/Astrodynamics/Access/Generator/AerRanges/Scenario 1.csv")
            );

        const Table referenceData = Table::Load(referenceDataFile, Table::Format::CSV, true);

        const Duration toleranceDuration = Duration::Seconds(0.5);

        // Test

        ASSERT_EQ(referenceData.getRowCount(), accesses.getSize());

        for (const auto accessTuple : ostk::core::container::iterator::Zip(referenceData, accesses))
        {
            const auto& referenceRow = std::get<0>(accessTuple);
            const Access& access = std::get<1>(accessTuple);

            const Instant reference_acquisitionOfSignal =
                Instant::DateTime(DateTime::Parse(referenceRow[0].getString()), Scale::UTC);
            // const Instant reference_timeOfClosestApproach =
            // Instant::DateTime(DateTime::Parse(referenceRow[1].getString()), Scale::UTC);
            const Instant reference_lossOfSignal =
                Instant::DateTime(DateTime::Parse(referenceRow[2].getString()), Scale::UTC);
            const Duration reference_duration = Duration::Seconds(referenceRow[3].getReal());

            EXPECT_TRUE(access.getAcquisitionOfSignal().isNear(reference_acquisitionOfSignal, toleranceDuration))
                << String::Format(
                       "{} ~ {}", reference_acquisitionOfSignal.toString(), access.getAcquisitionOfSignal().toString()
                   );
            // EXPECT_TRUE(access.getTimeOfClosestApproach().isNear(reference_timeOfClosestApproach,
            // toleranceDuration))
            // << String::Format("{} ~ {}", reference_timeOfClosestApproach.toString(),
            // access.getTimeOfClosestApproach().toString());
            EXPECT_TRUE(access.getLossOfSignal().isNear(reference_lossOfSignal, toleranceDuration))
                << String::Format("{} ~ {}", reference_lossOfSignal.toString(), access.getLossOfSignal().toString());
            EXPECT_TRUE(access.getDuration().isNear(reference_duration, toleranceDuration))
                << String::Format("{} ~ {}", reference_duration.toString(), access.getDuration().toString());
        }
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Access_Generator, AerMask_1)
{
    {
        // Access computation

        const ostk::core::container::Map<double, double> azimuthElevationMask = {
            {0.0, 30.0}, {90.0, 60.0}, {180.0, 60.0}, {270.0, 30.0}, {359.0, 30.0}
        };
        const ostk::mathematics::object::Interval<double> rangeRange =
            ostk::mathematics::object::Interval<double>::Closed(0.0, 10000e3);

        const VisibilityCriterion visibilityCriterion =
            VisibilityCriterion::FromAERMask(azimuthElevationMask, rangeRange);

        const Instant startInstant = Instant::DateTime(DateTime(2018, 1, 1, 0, 0, 0), Scale::UTC);
        const Instant endInstant = Instant::DateTime(DateTime(2018, 1, 5, 0, 0, 0), Scale::UTC);

        const Interval interval = Interval::Closed(startInstant, endInstant);

        const LLA groundStationLla = {Angle::Degrees(47.8864), Angle::Degrees(106.906), Length::Meters(10.0)};

        const auto generateSatelliteOrbit = [this, &startInstant]() -> Orbit
        {
            const Length semiMajorAxis = Length::Kilometers(6878.14);
            const double eccentricity = 0.0;
            const Angle inclination = Angle::Degrees(97.5034);
            const Angle raan = Angle::Degrees(0.0);
            const Angle aop = Angle::Degrees(0.0);
            const Angle trueAnomaly = Angle::Degrees(0.0);

            const COE coe = {semiMajorAxis, eccentricity, inclination, raan, aop, trueAnomaly};

            const Instant epoch = startInstant;
            const Derived gravitationalParameter = EarthGravitationalModel::EGM2008.gravitationalParameter_;
            const Length equatorialRadius = EarthGravitationalModel::EGM2008.equatorialRadius_;
            const double J2 = EarthGravitationalModel::EGM2008.J2_;
            const double J4 = EarthGravitationalModel::EGM2008.J4_;

            const Kepler keplerianModel = {
                coe, epoch, gravitationalParameter, equatorialRadius, J2, J4, Kepler::PerturbationType::J2
            };

            const Orbit orbit = {keplerianModel, defaultEnvironment_.getCelestialObjectWithName("Earth")};

            return orbit;
        };

        const AccessTarget groundStationTarget =
            AccessTarget::FromLLA(visibilityCriterion, groundStationLla, defaultEarthSPtr_);

        const Orbit satelliteOrbit = generateSatelliteOrbit();

        const Array<Access> accesses = defaultGenerator_.computeAccesses(interval, groundStationTarget, satelliteOrbit);

        // Reference data setup

        const File referenceDataFile =
            File::Path(Path::Parse("/app/test/OpenSpaceToolkit/Astrodynamics/Access/Generator/AerMask/Scenario 1.csv"));

        const Table referenceData = Table::Load(referenceDataFile, Table::Format::CSV, true);

        const Duration toleranceDuration = Duration::Seconds(0.5);

        // Test

        ASSERT_EQ(referenceData.getRowCount(), accesses.getSize());

        for (const auto accessTuple : ostk::core::container::iterator::Zip(referenceData, accesses))
        {
            const auto& referenceRow = std::get<0>(accessTuple);
            const Access& access = std::get<1>(accessTuple);

            const Instant reference_acquisitionOfSignal =
                Instant::DateTime(DateTime::Parse(referenceRow[0].getString()), Scale::UTC);
            // const Instant reference_timeOfClosestApproach =
            // Instant::DateTime(DateTime::Parse(referenceRow[1].getString()), Scale::UTC);
            const Instant reference_lossOfSignal =
                Instant::DateTime(DateTime::Parse(referenceRow[2].getString()), Scale::UTC);
            const Duration reference_duration = Duration::Seconds(referenceRow[3].getReal());

            EXPECT_TRUE(access.getAcquisitionOfSignal().isNear(reference_acquisitionOfSignal, toleranceDuration))
                << String::Format(
                       "{} ~ {}", reference_acquisitionOfSignal.toString(), access.getAcquisitionOfSignal().toString()
                   );
            // EXPECT_TRUE(access.getTimeOfClosestApproach().isNear(reference_timeOfClosestApproach,
            // toleranceDuration))
            // << String::Format("{} ~ {}", reference_timeOfClosestApproach.toString(),
            // access.getTimeOfClosestApproach().toString());
            EXPECT_TRUE(access.getLossOfSignal().isNear(reference_lossOfSignal, toleranceDuration))
                << String::Format("{} ~ {}", reference_lossOfSignal.toString(), access.getLossOfSignal().toString());
            EXPECT_TRUE(access.getDuration().isNear(reference_duration, toleranceDuration))
                << String::Format("{} ~ {}", reference_duration.toString(), access.getDuration().toString());
        }
    }
}
