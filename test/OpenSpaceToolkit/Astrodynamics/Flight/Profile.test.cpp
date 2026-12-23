/// Apache License 2.0

#include <cmath>
#include <optional>
#include <unordered_set>

#include <OpenSpaceToolkit/Core/Container/Array.hpp>
#include <OpenSpaceToolkit/Core/Container/Table.hpp>
#include <OpenSpaceToolkit/Core/Type/Shared.hpp>

#include <OpenSpaceToolkit/Mathematics/CurveFitting/Interpolator.hpp>
#include <OpenSpaceToolkit/Mathematics/Geometry/3D/Transformation/Rotation/RotationVector.hpp>
#include <OpenSpaceToolkit/Mathematics/Object/Vector.hpp>

#include <OpenSpaceToolkit/Physics/Coordinate/Frame/Manager.hpp>
#include <OpenSpaceToolkit/Physics/Coordinate/Spherical/LLA.hpp>
#include <OpenSpaceToolkit/Physics/Environment.hpp>
#include <OpenSpaceToolkit/Physics/Environment/Object/Celestial/Earth.hpp>
#include <OpenSpaceToolkit/Physics/Environment/Object/Celestial/Moon.hpp>
#include <OpenSpaceToolkit/Physics/Environment/Object/Celestial/Sun.hpp>
#include <OpenSpaceToolkit/Physics/Time/DateTime.hpp>
#include <OpenSpaceToolkit/Physics/Time/Duration.hpp>
#include <OpenSpaceToolkit/Physics/Time/Instant.hpp>
#include <OpenSpaceToolkit/Physics/Time/Interval.hpp>
#include <OpenSpaceToolkit/Physics/Time/Scale.hpp>
#include <OpenSpaceToolkit/Physics/Unit/Derived.hpp>
#include <OpenSpaceToolkit/Physics/Unit/Derived/Angle.hpp>
#include <OpenSpaceToolkit/Physics/Unit/Length.hpp>

#include <OpenSpaceToolkit/Astrodynamics/Flight/Profile.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Flight/Profile/Model/Tabulated.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Flight/Profile/Model/Transform.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Model/Nadir.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Model/Tabulated.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/Composite.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/Kepler.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/Kepler/COE.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/SGP4.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/SGP4/TLE.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/Tabulated.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/CoordinateSubset/CartesianPosition.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/CoordinateSubset/CartesianVelocity.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Utility/FiniteDifference.hpp>

#include <Global.test.hpp>

using ostk::core::container::Array;
using ostk::core::container::Map;
using ostk::core::container::Pair;
using ostk::core::container::Table;
using ostk::core::filesystem::File;
using ostk::core::filesystem::Path;
using ostk::core::type::Index;
using ostk::core::type::Shared;
using ostk::core::type::String;

using ostk::mathematics::curvefitting::Interpolator;
using ostk::mathematics::geometry::d3::transformation::rotation::Quaternion;
using ostk::mathematics::geometry::d3::transformation::rotation::RotationVector;
using ostk::mathematics::object::Vector3d;
using ostk::mathematics::object::Vector4d;

using ostk::physics::coordinate::Frame;
using ostk::physics::coordinate::frame::Manager;
using ostk::physics::coordinate::Position;
using ostk::physics::coordinate::spherical::LLA;
using ostk::physics::coordinate::Velocity;
using ostk::physics::Environment;
using ostk::physics::environment::object::celestial::Earth;
using ostk::physics::environment::object::celestial::Moon;
using ostk::physics::environment::object::celestial::Sun;
using EarthGravitationalModel = ostk::physics::environment::gravitational::Earth;
using ostk::physics::time::DateTime;
using ostk::physics::time::Duration;
using ostk::physics::time::Instant;
using ostk::physics::time::Interval;
using ostk::physics::time::Scale;
using ostk::physics::time::Time;
using ostk::physics::unit::Angle;
using ostk::physics::unit::Derived;
using ostk::physics::unit::Length;

using ostk::astrodynamics::flight::Profile;
using ostk::astrodynamics::flight::profile::model::Tabulated;
using ostk::astrodynamics::flight::profile::model::Transform;
using ostk::astrodynamics::Trajectory;
using ostk::astrodynamics::trajectory::model::Nadir;
using ostk::astrodynamics::trajectory::Orbit;
using ostk::astrodynamics::trajectory::orbit::model::Composite;
using ostk::astrodynamics::trajectory::orbit::model::Kepler;
using ostk::astrodynamics::trajectory::orbit::model::kepler::COE;
using ostk::astrodynamics::trajectory::orbit::model::SGP4;
using ostk::astrodynamics::trajectory::orbit::model::sgp4::TLE;
using OrbitModel = ostk::astrodynamics::trajectory::orbit::Model;
using TabulatedOrbitModel = ostk::astrodynamics::trajectory::orbit::model::Tabulated;
using TabulatedTrajectoryModel = ostk::astrodynamics::trajectory::model::Tabulated;
using ostk::astrodynamics::trajectory::State;
using ostk::astrodynamics::trajectory::state::CoordinateSubset;
using ostk::astrodynamics::trajectory::state::coordinatesubset::CartesianPosition;
using ostk::astrodynamics::trajectory::state::coordinatesubset::CartesianVelocity;
using ostk::astrodynamics::utility::ComputeRotationVector;

class OpenSpaceToolkit_Astrodynamics_Flight_Profile : public ::testing::Test
{
   protected:
    static Orbit GenerateOrbit()
    {
        const Environment environment = Environment::Default();

        const Length semiMajorAxis = Length::Kilometers(7000.0);
        const double eccentricity = 0.0;
        const Angle inclination = Angle::Degrees(0.0);
        const Angle raan = Angle::Degrees(0.0);
        const Angle aop = Angle::Degrees(0.0);
        const Angle trueAnomaly = Angle::Degrees(0.0);

        const COE coe = {semiMajorAxis, eccentricity, inclination, raan, aop, trueAnomaly};

        const Instant epoch = Instant::DateTime(DateTime(2018, 1, 1, 0, 0, 0), Scale::UTC);
        const Derived gravitationalParameter = EarthGravitationalModel::EGM2008.gravitationalParameter_;
        const Length equatorialRadius = EarthGravitationalModel::EGM2008.equatorialRadius_;
        const double J2 = EarthGravitationalModel::EGM2008.J2_;
        const double J4 = EarthGravitationalModel::EGM2008.J4_;

        const Kepler keplerianModel = {
            coe, epoch, gravitationalParameter, equatorialRadius, J2, J4, Kepler::PerturbationType::None
        };

        return {keplerianModel, environment.getCelestialObjectWithName("Earth")};
    }

    // The profile references the orbit, so the orbit must outlive it
    Orbit orbit_ = GenerateOrbit();
    Profile profile_ = Profile::ConstantLocalOrbitalFramePointing(orbit_, Orbit::FrameType::VVLH);
};

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile, Constructor)
{
    {
        EXPECT_NO_THROW(Profile {profile_.getModel()};);
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile, CopyConstructor)
{
    {
        EXPECT_NO_THROW(Profile profile(profile_););
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile, CopyAssignmentOperator)
{
    {
        EXPECT_NO_THROW(Profile profile = profile_;);
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile, StreamOperator)
{
    {
        testing::internal::CaptureStdout();

        EXPECT_NO_THROW(std::cout << profile_ << std::endl);

        EXPECT_FALSE(testing::internal::GetCapturedStdout().empty());
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile, GetModel)
{
    {
        EXPECT_NO_THROW(profile_.getModel());
        EXPECT_TRUE(profile_.getModel().is<Transform>());
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile, GetStateAt)
{
    {
        const State state = profile_.getStateAt(Instant::J2000());

        EXPECT_EQ(Instant::J2000(), state.getInstant());
        EXPECT_TRUE(state.getPosition().getCoordinates().isNear(Vector3d {1220971.34506, -6892693.88371, 0.0}, 1e-5));
        EXPECT_TRUE(state.getVelocity().getCoordinates().isNear(Vector3d {7430.37647704, 1316.21640458, 0.0}, 1e-5));
        EXPECT_TRUE(state.getAttitude().isNear(
            Quaternion::XYZS(-0.704392, -0.061906, 0.061906, 0.704392).toNormalized(), Angle::Degrees(1e-3)
        ));
        EXPECT_TRUE(state.getAngularVelocity().isNear(Vector3d {0.0, -0.00107800762584, 0.0}, 1e-5));
        EXPECT_EQ(Frame::GCRF(), state.getFrame());
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile, GetStatesAt)
{
    {
        const Array<Instant> referenceInstants = {
            Instant::DateTime(DateTime(2018, 1, 1, 0, 0, 0, 0), Scale::UTC),
            Instant::DateTime(DateTime(2018, 1, 1, 0, 0, 0, 500), Scale::UTC),
            Instant::DateTime(DateTime(2018, 1, 1, 0, 0, 1, 0), Scale::UTC),
        };

        const Array<State> referenceStates = {
            {Instant::DateTime(DateTime(2018, 1, 1, 0, 0, 0), Scale::UTC),
             Position::Meters({7000000.000000000000, 0.000000000000, 0.000000000000}, Frame::GCRF()),
             Velocity::MetersPerSecond({0.000000000000, 7546.053287267836, 0.000000000000}, Frame::GCRF()),
             Quaternion::XYZS(-0.500000000000, -0.500000000000, 0.500000000000, 0.500000000000),
             {0.000000000000, -0.001078007612, 0.000000000000},
             Frame::GCRF()},
            {Instant::DateTime(DateTime(2018, 1, 1, 0, 0, 0, 500), Scale::UTC),
             Position::Meters({6999998.983162164688, 3773.026460940484, 0.000000000000}, Frame::GCRF()),
             Velocity::MetersPerSecond({-4.067351246933, 7546.052191108910, 0.000000000000}, Frame::GCRF()),
             Quaternion::XYZS(-0.499865230892, -0.500134732792, 0.500134732792, 0.499865230892),
             {0.000000000000, -0.001078007612, 0.000000000000},
             Frame::GCRF()},
            {Instant::DateTime(DateTime(2018, 1, 1, 0, 0, 1), Scale::UTC),
             Position::Meters({6999995.932648953050, 7546.051825722679, 0.000000000000}, Frame::GCRF()),
             Velocity::MetersPerSecond({-8.134701312198, 7546.048902632449, 0.000000000000}, Frame::GCRF()),
             Quaternion::XYZS(-0.499730425479, -0.500269429259, 0.500269429259, 0.499730425479),
             {0.000000000000, -0.001078007612, 0.000000000000},
             Frame::GCRF()}
        };

        const Array<State> states = profile_.getStatesAt(referenceInstants);

        EXPECT_EQ(referenceStates.getSize(), states.getSize());

        for (const auto stateTuple : ostk::core::container::iterator::Zip(referenceStates, states))
        {
            const State& referenceState = std::get<0>(stateTuple);
            const State& state = std::get<1>(stateTuple);

            EXPECT_EQ(state.getInstant(), referenceState.getInstant());
            EXPECT_TRUE(state.getPosition().getCoordinates().isNear(referenceState.getPosition().getCoordinates(), 1e-5)
            );
            EXPECT_TRUE(state.getVelocity().getCoordinates().isNear(referenceState.getVelocity().getCoordinates(), 1e-5)
            );
            EXPECT_TRUE(state.getAttitude().isNear(referenceState.getAttitude().toNormalized(), Angle::Degrees(1e-3)));
            EXPECT_TRUE(state.getAngularVelocity().isNear(referenceState.getAngularVelocity(), 1e-5));
            EXPECT_EQ(state.getFrame(), referenceState.getFrame());
        }
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile, ConstructBodyFrame)
{
    {
        const String frameName = "test_construct_body_frame";

        // basic construction
        EXPECT_NO_THROW(profile_.constructBodyFrame(frameName));
        EXPECT_TRUE(Manager::Get().hasFrameWithName(frameName));

        // calling again without overwrite (default false) throws
        EXPECT_THROW(profile_.constructBodyFrame(frameName), ostk::core::error::RuntimeError);

        // calling with overwrite = false throws
        EXPECT_THROW(profile_.constructBodyFrame(frameName, false), ostk::core::error::RuntimeError);

        // calling with overwrite = true succeeds
        EXPECT_NO_THROW(profile_.constructBodyFrame(frameName, true));

        // frame still exists after overwrite
        EXPECT_TRUE(Manager::Get().hasFrameWithName(frameName));
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile, ConstantInertialPointing)
{
    {
        const Environment environment = Environment::Default();

        const Length semiMajorAxis = Length::Kilometers(7000.0);
        const double eccentricity = 0.0;
        const Angle inclination = Angle::Degrees(45.0);
        const Angle raan = Angle::Degrees(0.0);
        const Angle aop = Angle::Degrees(0.0);
        const Angle trueAnomaly = Angle::Degrees(0.0);

        const COE coe = {semiMajorAxis, eccentricity, inclination, raan, aop, trueAnomaly};

        const Instant epoch = Instant::DateTime(DateTime(2018, 1, 1, 0, 0, 0), Scale::UTC);
        const Derived gravitationalParameter = EarthGravitationalModel::EGM2008.gravitationalParameter_;
        const Length equatorialRadius = EarthGravitationalModel::EGM2008.equatorialRadius_;
        const double J2 = EarthGravitationalModel::EGM2008.J2_;
        const double J4 = EarthGravitationalModel::EGM2008.J4_;

        const Kepler keplerianModel = {
            coe, epoch, gravitationalParameter, equatorialRadius, J2, J4, Kepler::PerturbationType::None
        };

        const Orbit orbit = {keplerianModel, environment.getCelestialObjectWithName("Earth")};

        const Profile profile = Profile::ConstantInertialPointing(orbit, Quaternion::Unit());

        const double positionTolerance_m = 1e-3;
        const double velocityTolerance_meterPerSec = 1e-6;
        const double angularTolerance_asec = 0.0;
        const double angularVelocityTolerance_radPerSec = 1e-10;

        // Reference data setup

        const File referenceDataFile =
            File::Path(Path::Parse("/app/test/OpenSpaceToolkit/Astrodynamics/Flight/Profile/InertialPointing/Satellite "
                                   "t_UTC x_GCRF v_GCRF q_B_GCRF w_B_GCRF_in_GCRF.csv"));

        const Table referenceData = Table::Load(referenceDataFile, Table::Format::CSV, true);

        for (const auto& referenceRow : referenceData)
        {
            const Instant instant_ref =
                Instant::DateTime(DateTime::Parse(referenceRow["Time (UTCG)"].getString()), Scale::UTC);

            const Vector3d x_BODY_GCRF_ref = {
                referenceRow["x (m)"].getReal(), referenceRow["y (m)"].getReal(), referenceRow["z (m)"].getReal()
            };
            const Vector3d v_BODY_GCRF_in_GCRF_ref = {
                referenceRow["vx (m/sec)"].getReal(),
                referenceRow["vy (m/sec)"].getReal(),
                referenceRow["vz (m/sec)"].getReal()
            };
            const Quaternion q_BODY_GCRF_ref = Quaternion::XYZS(
                                                   referenceRow["q1"].getReal(),
                                                   referenceRow["q2"].getReal(),
                                                   referenceRow["q3"].getReal(),
                                                   referenceRow["q4"].getReal()
            )
                                                   .normalize();
            const Vector3d w_BODY_GCRF_in_BODY_ref = {
                referenceRow["wx (rad/sec)"].getReal(),
                referenceRow["wy (rad/sec)"].getReal(),
                referenceRow["wz (rad/sec)"].getReal()
            };

            const State state = profile.getStateAt(instant_ref);

            const Vector3d x_BODY_GCRF = state.getPosition().getCoordinates();
            const Vector3d v_BODY_GCRF_in_GCRF = state.getVelocity().getCoordinates();
            const Quaternion q_BODY_GCRF = state.getAttitude();
            const Vector3d w_BODY_GCRF_in_BODY = state.getAngularVelocity();

            ASSERT_TRUE(x_BODY_GCRF.isNear(x_BODY_GCRF_ref, positionTolerance_m)) << String::Format(
                "@ {}: {} - {} = {} [m]",
                instant_ref.toString(),
                x_BODY_GCRF.toString(),
                x_BODY_GCRF_ref.toString(),
                (x_BODY_GCRF - x_BODY_GCRF_ref).norm()
            );
            ASSERT_TRUE(v_BODY_GCRF_in_GCRF.isNear(v_BODY_GCRF_in_GCRF_ref, velocityTolerance_meterPerSec))
                << String::Format(
                       "@ {}: {} - {} = {} [m/s]",
                       instant_ref.toString(),
                       v_BODY_GCRF_in_GCRF.toString(),
                       v_BODY_GCRF_in_GCRF_ref.toString(),
                       (v_BODY_GCRF_in_GCRF - v_BODY_GCRF_in_GCRF_ref).norm()
                   );
            ASSERT_TRUE(q_BODY_GCRF.isNear(q_BODY_GCRF_ref, Angle::Arcseconds(angularTolerance_asec)))
                << String::Format(
                       "@ {}: {} / {} = {} [asec]",
                       instant_ref.toString(),
                       q_BODY_GCRF_ref.toString(),
                       q_BODY_GCRF.toString(),
                       q_BODY_GCRF.angularDifferenceWith(q_BODY_GCRF_ref).inArcseconds()
                   );
            ASSERT_TRUE(w_BODY_GCRF_in_BODY.isNear(w_BODY_GCRF_in_BODY_ref, angularVelocityTolerance_radPerSec))
                << String::Format(
                       "@ {}: {} - {} = {} [rad/s]",
                       instant_ref.toString(),
                       w_BODY_GCRF_in_BODY_ref.toString(),
                       w_BODY_GCRF_in_BODY.toString(),
                       (w_BODY_GCRF_in_BODY - w_BODY_GCRF_in_BODY_ref).norm()
                   );
        }
    }
}

// TBI: Should move these tests to the Transform test suite and only test interface here
TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile, ConstantLocalOrbitalFramePointing_VVLH)
{
    // VVLH #1

    {
        const Environment environment = Environment::Default();

        const Length semiMajorAxis = Length::Kilometers(7000.0);
        const double eccentricity = 0.0;
        const Angle inclination = Angle::Degrees(0.0);
        const Angle raan = Angle::Degrees(0.0);
        const Angle aop = Angle::Degrees(0.0);
        const Angle trueAnomaly = Angle::Degrees(0.0);

        const COE coe = {semiMajorAxis, eccentricity, inclination, raan, aop, trueAnomaly};

        const Instant epoch = Instant::DateTime(DateTime(2018, 1, 1, 0, 0, 0), Scale::UTC);
        const Derived gravitationalParameter = EarthGravitationalModel::EGM2008.gravitationalParameter_;
        const Length equatorialRadius = EarthGravitationalModel::EGM2008.equatorialRadius_;
        const double J2 = EarthGravitationalModel::EGM2008.J2_;
        const double J4 = EarthGravitationalModel::EGM2008.J4_;

        const Kepler keplerianModel = {
            coe, epoch, gravitationalParameter, equatorialRadius, J2, J4, Kepler::PerturbationType::None
        };

        const Orbit orbit = {keplerianModel, environment.getCelestialObjectWithName("Earth")};

        const Profile profile = Profile::ConstantLocalOrbitalFramePointing(orbit, Orbit::FrameType::VVLH);

        const double positionTolerance_m = 1e-3;
        const double velocityTolerance_meterPerSec = 1e-6;
        const double angularTolerance_asec = 0.0;
        const double angularVelocityTolerance_radPerSec = 1e-10;

        // Reference data setup

        const File referenceDataFile = File::Path(
            Path::Parse("/app/test/OpenSpaceToolkit/Astrodynamics/Flight/Profile/LocalOrbitalFramePointing/VVLH/"
                        "Satellite_1 t_UTC x_GCRF v_GCRF q_B_GCRF w_B_GCRF_in_GCRF.csv")
        );

        const Table referenceData = Table::Load(referenceDataFile, Table::Format::CSV, true);

        for (const auto& referenceRow : referenceData)
        {
            const Instant instant_ref =
                Instant::DateTime(DateTime::Parse(referenceRow["Time (UTCG)"].getString()), Scale::UTC);

            const Vector3d x_BODY_GCRF_ref = {
                referenceRow["x (m)"].getReal(), referenceRow["y (m)"].getReal(), referenceRow["z (m)"].getReal()
            };
            const Vector3d v_BODY_GCRF_in_GCRF_ref = {
                referenceRow["vx (m/sec)"].getReal(),
                referenceRow["vy (m/sec)"].getReal(),
                referenceRow["vz (m/sec)"].getReal()
            };
            const Quaternion q_BODY_GCRF_ref = Quaternion::XYZS(
                                                   referenceRow["q1"].getReal(),
                                                   referenceRow["q2"].getReal(),
                                                   referenceRow["q3"].getReal(),
                                                   referenceRow["q4"].getReal()
            )
                                                   .normalize();
            const Vector3d w_BODY_GCRF_in_BODY_ref = {
                referenceRow["wx (rad/sec)"].getReal(),
                referenceRow["wy (rad/sec)"].getReal(),
                referenceRow["wz (rad/sec)"].getReal()
            };

            const State state = profile.getStateAt(instant_ref);

            const Vector3d x_BODY_GCRF = state.getPosition().getCoordinates();
            const Vector3d v_BODY_GCRF_in_GCRF = state.getVelocity().getCoordinates();
            const Quaternion q_BODY_GCRF = state.getAttitude();
            const Vector3d w_BODY_GCRF_in_BODY = state.getAngularVelocity();

            ASSERT_TRUE(x_BODY_GCRF.isNear(x_BODY_GCRF_ref, positionTolerance_m)) << String::Format(
                "@ {}: {} - {} = {} [m]",
                instant_ref.toString(),
                x_BODY_GCRF.toString(),
                x_BODY_GCRF_ref.toString(),
                (x_BODY_GCRF - x_BODY_GCRF_ref).norm()
            );
            ASSERT_TRUE(v_BODY_GCRF_in_GCRF.isNear(v_BODY_GCRF_in_GCRF_ref, velocityTolerance_meterPerSec))
                << String::Format(
                       "@ {}: {} - {} = {} [m/s]",
                       instant_ref.toString(),
                       v_BODY_GCRF_in_GCRF.toString(),
                       v_BODY_GCRF_in_GCRF_ref.toString(),
                       (v_BODY_GCRF_in_GCRF - v_BODY_GCRF_in_GCRF_ref).norm()
                   );
            ASSERT_TRUE(q_BODY_GCRF.isNear(q_BODY_GCRF_ref, Angle::Arcseconds(angularTolerance_asec)))
                << String::Format(
                       "@ {}: {} / {} = {} [asec]",
                       instant_ref.toString(),
                       q_BODY_GCRF_ref.toString(),
                       q_BODY_GCRF.toString(),
                       q_BODY_GCRF.angularDifferenceWith(q_BODY_GCRF_ref).inArcseconds()
                   );
            ASSERT_TRUE(w_BODY_GCRF_in_BODY.isNear(w_BODY_GCRF_in_BODY_ref, angularVelocityTolerance_radPerSec))
                << String::Format(
                       "@ {}: {} - {} = {} [rad/s]",
                       instant_ref.toString(),
                       w_BODY_GCRF_in_BODY_ref.toString(),
                       w_BODY_GCRF_in_BODY.toString(),
                       (w_BODY_GCRF_in_BODY - w_BODY_GCRF_in_BODY_ref).norm()
                   );
        }
    }

    // VVLH #2

    {
        const Environment environment = Environment::Default();

        const Length semiMajorAxis = Length::Kilometers(7000.0);
        const double eccentricity = 0.0;
        const Angle inclination = Angle::Degrees(45.0);
        const Angle raan = Angle::Degrees(0.0);
        const Angle aop = Angle::Degrees(0.0);
        const Angle trueAnomaly = Angle::Degrees(0.0);

        const COE coe = {semiMajorAxis, eccentricity, inclination, raan, aop, trueAnomaly};

        const Instant epoch = Instant::DateTime(DateTime(2018, 1, 1, 0, 0, 0), Scale::UTC);
        const Derived gravitationalParameter = EarthGravitationalModel::EGM2008.gravitationalParameter_;
        const Length equatorialRadius = EarthGravitationalModel::EGM2008.equatorialRadius_;
        const double J2 = EarthGravitationalModel::EGM2008.J2_;
        const double J4 = EarthGravitationalModel::EGM2008.J4_;

        const Kepler keplerianModel = {
            coe, epoch, gravitationalParameter, equatorialRadius, J2, J4, Kepler::PerturbationType::None
        };

        const Orbit orbit = {keplerianModel, environment.getCelestialObjectWithName("Earth")};

        const Profile profile = Profile::ConstantLocalOrbitalFramePointing(orbit, Orbit::FrameType::VVLH);

        const double positionTolerance_m = 1e-3;
        const double velocityTolerance_meterPerSec = 1e-6;
        const double angularTolerance_asec = 0.0;
        const double angularVelocityTolerance_radPerSec = 1e-10;

        // Reference data setup

        const File referenceDataFile = File::Path(
            Path::Parse("/app/test/OpenSpaceToolkit/Astrodynamics/Flight/Profile/LocalOrbitalFramePointing/VVLH/"
                        "Satellite_2 t_UTC x_GCRF v_GCRF q_B_GCRF w_B_GCRF_in_GCRF.csv")
        );

        const Table referenceData = Table::Load(referenceDataFile, Table::Format::CSV, true);

        for (const auto& referenceRow : referenceData)
        {
            const Instant instant_ref =
                Instant::DateTime(DateTime::Parse(referenceRow["Time (UTCG)"].getString()), Scale::UTC);

            const Vector3d x_BODY_GCRF_ref = {
                referenceRow["x (m)"].getReal(), referenceRow["y (m)"].getReal(), referenceRow["z (m)"].getReal()
            };
            const Vector3d v_BODY_GCRF_in_GCRF_ref = {
                referenceRow["vx (m/sec)"].getReal(),
                referenceRow["vy (m/sec)"].getReal(),
                referenceRow["vz (m/sec)"].getReal()
            };
            const Quaternion q_BODY_GCRF_ref = Quaternion::XYZS(
                                                   referenceRow["q1"].getReal(),
                                                   referenceRow["q2"].getReal(),
                                                   referenceRow["q3"].getReal(),
                                                   referenceRow["q4"].getReal()
            )
                                                   .normalize();
            const Vector3d w_BODY_GCRF_in_BODY_ref = {
                referenceRow["wx (rad/sec)"].getReal(),
                referenceRow["wy (rad/sec)"].getReal(),
                referenceRow["wz (rad/sec)"].getReal()
            };

            const State state = profile.getStateAt(instant_ref);

            const Vector3d x_BODY_GCRF = state.getPosition().getCoordinates();
            const Vector3d v_BODY_GCRF_in_GCRF = state.getVelocity().getCoordinates();
            const Quaternion q_BODY_GCRF = state.getAttitude();
            const Vector3d w_BODY_GCRF_in_BODY = state.getAngularVelocity();

            ASSERT_TRUE(x_BODY_GCRF.isNear(x_BODY_GCRF_ref, positionTolerance_m)) << String::Format(
                "@ {}: {} - {} = {} [m]",
                instant_ref.toString(),
                x_BODY_GCRF.toString(),
                x_BODY_GCRF_ref.toString(),
                (x_BODY_GCRF - x_BODY_GCRF_ref).norm()
            );
            ASSERT_TRUE(v_BODY_GCRF_in_GCRF.isNear(v_BODY_GCRF_in_GCRF_ref, velocityTolerance_meterPerSec))
                << String::Format(
                       "@ {}: {} - {} = {} [m/s]",
                       instant_ref.toString(),
                       v_BODY_GCRF_in_GCRF.toString(),
                       v_BODY_GCRF_in_GCRF_ref.toString(),
                       (v_BODY_GCRF_in_GCRF - v_BODY_GCRF_in_GCRF_ref).norm()
                   );
            ASSERT_TRUE(q_BODY_GCRF.isNear(q_BODY_GCRF_ref, Angle::Arcseconds(angularTolerance_asec)))
                << String::Format(
                       "@ {}: {} / {} = {} [asec]",
                       instant_ref.toString(),
                       q_BODY_GCRF_ref.toString(),
                       q_BODY_GCRF.toString(),
                       q_BODY_GCRF.angularDifferenceWith(q_BODY_GCRF_ref).inArcseconds()
                   );
            ASSERT_TRUE(w_BODY_GCRF_in_BODY.isNear(w_BODY_GCRF_in_BODY_ref, angularVelocityTolerance_radPerSec))
                << String::Format(
                       "@ {}: {} - {} = {} [rad/s]",
                       instant_ref.toString(),
                       w_BODY_GCRF_in_BODY_ref.toString(),
                       w_BODY_GCRF_in_BODY.toString(),
                       (w_BODY_GCRF_in_BODY - w_BODY_GCRF_in_BODY_ref).norm()
                   );
        }
    }

    // VVLH #3

    {
        const Environment environment = Environment::Default();

        const Length semiMajorAxis = Length::Kilometers(7000.0);
        const double eccentricity = 0.05;
        const Angle inclination = Angle::Degrees(45.0);
        const Angle raan = Angle::Degrees(10.0);
        const Angle aop = Angle::Degrees(20.0);
        const Angle trueAnomaly = Angle::Degrees(30.0);

        const COE coe = {semiMajorAxis, eccentricity, inclination, raan, aop, trueAnomaly};

        const Instant epoch = Instant::DateTime(DateTime(2018, 1, 1, 0, 0, 0), Scale::UTC);
        const Derived gravitationalParameter = EarthGravitationalModel::EGM2008.gravitationalParameter_;
        const Length equatorialRadius = EarthGravitationalModel::EGM2008.equatorialRadius_;
        const double J2 = EarthGravitationalModel::EGM2008.J2_;
        const double J4 = EarthGravitationalModel::EGM2008.J4_;

        const Kepler keplerianModel = {
            coe, epoch, gravitationalParameter, equatorialRadius, J2, J4, Kepler::PerturbationType::None
        };

        const Orbit orbit = {keplerianModel, environment.getCelestialObjectWithName("Earth")};

        const Profile profile = Profile::ConstantLocalOrbitalFramePointing(orbit, Orbit::FrameType::VVLH);

        const double positionTolerance_m = 1e-3;
        const double velocityTolerance_meterPerSec = 1e-6;
        const double angularTolerance_asec = 0.0;
        const double angularVelocityTolerance_radPerSec = 1e-7;

        // Reference data setup

        const File referenceDataFile = File::Path(
            Path::Parse("/app/test/OpenSpaceToolkit/Astrodynamics/Flight/Profile/LocalOrbitalFramePointing/VVLH/"
                        "Satellite_3 t_UTC x_GCRF v_GCRF q_B_GCRF w_B_GCRF_in_GCRF.csv")
        );

        const Table referenceData = Table::Load(referenceDataFile, Table::Format::CSV, true);

        for (const auto& referenceRow : referenceData)
        {
            const Instant instant_ref =
                Instant::DateTime(DateTime::Parse(referenceRow["Time (UTCG)"].getString()), Scale::UTC);

            const Vector3d x_BODY_GCRF_ref = {
                referenceRow["x (m)"].getReal(), referenceRow["y (m)"].getReal(), referenceRow["z (m)"].getReal()
            };
            const Vector3d v_BODY_GCRF_in_GCRF_ref = {
                referenceRow["vx (m/sec)"].getReal(),
                referenceRow["vy (m/sec)"].getReal(),
                referenceRow["vz (m/sec)"].getReal()
            };
            const Quaternion q_BODY_GCRF_ref = Quaternion::XYZS(
                                                   referenceRow["q1"].getReal(),
                                                   referenceRow["q2"].getReal(),
                                                   referenceRow["q3"].getReal(),
                                                   referenceRow["q4"].getReal()
            )
                                                   .normalize();
            const Vector3d w_BODY_GCRF_in_BODY_ref = {
                referenceRow["wx (rad/sec)"].getReal(),
                referenceRow["wy (rad/sec)"].getReal(),
                referenceRow["wz (rad/sec)"].getReal()
            };

            const State state = profile.getStateAt(instant_ref);

            const Vector3d x_BODY_GCRF = state.getPosition().getCoordinates();
            const Vector3d v_BODY_GCRF_in_GCRF = state.getVelocity().getCoordinates();
            const Quaternion q_BODY_GCRF = state.getAttitude();
            const Vector3d w_BODY_GCRF_in_BODY = state.getAngularVelocity();

            ASSERT_TRUE(x_BODY_GCRF.isNear(x_BODY_GCRF_ref, positionTolerance_m)) << String::Format(
                "@ {}: {} - {} = {} [m]",
                instant_ref.toString(),
                x_BODY_GCRF.toString(),
                x_BODY_GCRF_ref.toString(),
                (x_BODY_GCRF - x_BODY_GCRF_ref).norm()
            );
            ASSERT_TRUE(v_BODY_GCRF_in_GCRF.isNear(v_BODY_GCRF_in_GCRF_ref, velocityTolerance_meterPerSec))
                << String::Format(
                       "@ {}: {} - {} = {} [m/s]",
                       instant_ref.toString(),
                       v_BODY_GCRF_in_GCRF.toString(),
                       v_BODY_GCRF_in_GCRF_ref.toString(),
                       (v_BODY_GCRF_in_GCRF - v_BODY_GCRF_in_GCRF_ref).norm()
                   );
            ASSERT_TRUE(q_BODY_GCRF.isNear(q_BODY_GCRF_ref, Angle::Arcseconds(angularTolerance_asec)))
                << String::Format(
                       "@ {}: {} / {} = {} [asec]",
                       instant_ref.toString(),
                       q_BODY_GCRF_ref.toString(),
                       q_BODY_GCRF.toString(),
                       q_BODY_GCRF.angularDifferenceWith(q_BODY_GCRF_ref).inArcseconds()
                   );
            ASSERT_TRUE(w_BODY_GCRF_in_BODY.isNear(w_BODY_GCRF_in_BODY_ref, angularVelocityTolerance_radPerSec))
                << String::Format(
                       "@ {}: {} - {} = {} [rad/s]",
                       instant_ref.toString(),
                       w_BODY_GCRF_in_BODY_ref.toString(),
                       w_BODY_GCRF_in_BODY.toString(),
                       (w_BODY_GCRF_in_BODY - w_BODY_GCRF_in_BODY_ref).norm()
                   );
        }
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile, Tabulated)
{
    {
        const Array<State> tabulatedStates = {
            {
                Instant::DateTime(DateTime(2020, 1, 1, 0, 0, 0), Scale::UTC),
                Position::Meters({1.0, 2.0, 3.0}, Frame::GCRF()),
                Velocity::MetersPerSecond({4.0, 5.0, 6.0}, Frame::GCRF()),
                Quaternion::RotationVector(RotationVector::X(Angle::Degrees(0.0))),
                {0.0, 0.0, 1.0},
                Frame::GCRF(),
            },
            {
                Instant::DateTime(DateTime(2020, 1, 1, 0, 1, 0), Scale::UTC),
                Position::Meters({2.0, 3.0, 4.0}, Frame::GCRF()),
                Velocity::MetersPerSecond({3.0, 4.0, 5.0}, Frame::GCRF()),
                Quaternion::RotationVector(RotationVector::X(Angle::Degrees(10.0))),
                {0.0, 0.0, 2.0},
                Frame::GCRF(),
            },
            {
                Instant::DateTime(DateTime(2020, 1, 1, 0, 2, 0), Scale::UTC),
                Position::Meters({4.0, 5.0, 6.0}, Frame::GCRF()),
                Velocity::MetersPerSecond({1.0, 2.0, 3.0}, Frame::GCRF()),
                Quaternion::RotationVector(RotationVector::X(Angle::Degrees(30.0))),
                {0.0, 0.0, 4.0},
                Frame::GCRF(),
            },
        };

        const Tabulated tabulated = {tabulatedStates, Interpolator::Type::Linear};

        const Profile profile = {tabulated};

        const Array<Instant> referenceInstants = {
            Instant::DateTime(DateTime(2020, 1, 1, 0, 0, 0), Scale::UTC),
            Instant::DateTime(DateTime(2020, 1, 1, 0, 0, 30), Scale::UTC),
            Instant::DateTime(DateTime(2020, 1, 1, 0, 1, 0), Scale::UTC),
            Instant::DateTime(DateTime(2020, 1, 1, 0, 1, 30), Scale::UTC),
            Instant::DateTime(DateTime(2020, 1, 1, 0, 2, 0), Scale::UTC),
        };

        const Array<State> states = profile.getStatesAt(referenceInstants);

        const Array<State> referenceStates = {
            {
                Instant::DateTime(DateTime(2020, 1, 1, 0, 0, 0), Scale::UTC),
                Position::Meters({1.0, 2.0, 3.0}, Frame::GCRF()),
                Velocity::MetersPerSecond({4.0, 5.0, 6.0}, Frame::GCRF()),
                Quaternion::RotationVector(RotationVector::X(Angle::Degrees(0.0))),
                {0.0, 0.0, 1.0},
                Frame::GCRF(),
            },
            {
                Instant::DateTime(DateTime(2020, 1, 1, 0, 0, 30), Scale::UTC),
                Position::Meters({1.5, 2.5, 3.5}, Frame::GCRF()),
                Velocity::MetersPerSecond({3.5, 4.5, 5.5}, Frame::GCRF()),
                Quaternion::RotationVector(RotationVector::X(Angle::Degrees(5.0))),
                {0.0, 0.0, 1.5},
                Frame::GCRF(),
            },
            {
                Instant::DateTime(DateTime(2020, 1, 1, 0, 1, 0), Scale::UTC),
                Position::Meters({2.0, 3.0, 4.0}, Frame::GCRF()),
                Velocity::MetersPerSecond({3.0, 4.0, 5.0}, Frame::GCRF()),
                Quaternion::RotationVector(RotationVector::X(Angle::Degrees(10.0))),
                {0.0, 0.0, 2.0},
                Frame::GCRF(),
            },
            {
                Instant::DateTime(DateTime(2020, 1, 1, 0, 1, 30), Scale::UTC),
                Position::Meters({3.0, 4.0, 5.0}, Frame::GCRF()),
                Velocity::MetersPerSecond({2.0, 3.0, 4.0}, Frame::GCRF()),
                Quaternion::RotationVector(RotationVector::X(Angle::Degrees(20.0))),
                {0.0, 0.0, 3.0},
                Frame::GCRF(),
            },
            {
                Instant::DateTime(DateTime(2020, 1, 1, 0, 2, 0), Scale::UTC),
                Position::Meters({4.0, 5.0, 6.0}, Frame::GCRF()),
                Velocity::MetersPerSecond({1.0, 2.0, 3.0}, Frame::GCRF()),
                Quaternion::RotationVector(RotationVector::X(Angle::Degrees(30.0))),
                {0.0, 0.0, 4.0},
                Frame::GCRF(),
            },
        };

        EXPECT_EQ(referenceStates.getSize(), states.getSize());

        for (const auto stateTuple : ostk::core::container::iterator::Zip(referenceStates, states))
        {
            const State& referenceState = std::get<0>(stateTuple);
            const State& state = std::get<1>(stateTuple);

            EXPECT_EQ(state.getInstant(), referenceState.getInstant());
            EXPECT_TRUE(state.getPosition().getCoordinates().isNear(referenceState.getPosition().getCoordinates(), 1e-5)
            ) << state
              << referenceState;
            EXPECT_TRUE(state.getVelocity().getCoordinates().isNear(referenceState.getVelocity().getCoordinates(), 1e-5)
            );
            EXPECT_TRUE(state.getAttitude().isNear(referenceState.getAttitude().toNormalized(), Angle::Degrees(1e-3)));
            EXPECT_TRUE(state.getAngularVelocity().isNear(referenceState.getAngularVelocity(), 1e-5));
            EXPECT_EQ(state.getFrame(), referenceState.getFrame());
        }
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile, PointingTarget)
{
    {
        EXPECT_NO_THROW(Profile::PointingTarget(Profile::PointingTarget::Type::GeocentricNadir, Vector3d::X()));

        EXPECT_THROW(
            Profile::PointingTarget(Profile::PointingTarget::Type::GeocentricNadir, Vector3d::X() * 2.0),
            ostk::core::error::RuntimeError
        );
    }

    {
        const Vector3d customDirection = Vector3d(1.0, 2.0, 3.0).normalized();
        Profile::PointingTarget pointing(Profile::PointingTarget::Type::GeocentricNadir, customDirection);
        EXPECT_TRUE(pointing.directionInBodyFrame.isNear(customDirection, 1e-12));
        EXPECT_EQ(pointing.type, Profile::PointingTarget::Type::GeocentricNadir);
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile, TrajectoryPointingTarget)
{
    // Test valid trajectory
    {
        const Trajectory trajectory = Trajectory::Position(Position::Meters({0.0, 0.0, 0.0}, Frame::ITRF()));

        EXPECT_NO_THROW(Profile::TrajectoryPointingTarget::TargetPosition(trajectory, Vector3d::X()));
        EXPECT_NO_THROW(Profile::TrajectoryPointingTarget::TargetVelocity(trajectory, Vector3d::Y()));
        EXPECT_NO_THROW(Profile::TrajectoryPointingTarget::TargetSlidingGroundVelocity(trajectory, Vector3d::Z()));
    }

    // Verify direction and type are correctly set
    {
        const Trajectory trajectory = Trajectory::Position(Position::Meters({0.0, 0.0, 0.0}, Frame::ITRF()));
        const Vector3d customDirection = Vector3d(1.0, 2.0, 3.0).normalized();

        Profile::TrajectoryPointingTarget trajectoryPosition =
            Profile::TrajectoryPointingTarget::TargetPosition(trajectory, customDirection);
        EXPECT_TRUE(trajectoryPosition.directionInBodyFrame.isNear(customDirection, 1e-12));
        EXPECT_EQ(trajectoryPosition.type, Profile::PointingTarget::Type::TrajectoryPosition);

        Profile::TrajectoryPointingTarget trajectoryVelocity =
            Profile::TrajectoryPointingTarget::TargetVelocity(trajectory, customDirection);
        EXPECT_TRUE(trajectoryVelocity.directionInBodyFrame.isNear(customDirection, 1e-12));
        EXPECT_EQ(trajectoryVelocity.type, Profile::PointingTarget::Type::TrajectoryVelocity);

        Profile::TrajectoryPointingTarget trajectorySlidingGroundVelocity =
            Profile::TrajectoryPointingTarget::TargetSlidingGroundVelocity(trajectory, customDirection);
        EXPECT_TRUE(trajectorySlidingGroundVelocity.directionInBodyFrame.isNear(customDirection, 1e-12));
        EXPECT_EQ(trajectorySlidingGroundVelocity.type, Profile::PointingTarget::Type::TrajectorySlidingGroundVelocity);
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile, PointingTargetGenerator)
{
    std::function<Vector3d(const State&)> pointingProfileGeneratorInECI = [](const State&) -> Vector3d
    {
        return Vector3d::X();
    };

    {
        EXPECT_NO_THROW(Profile::PointingTargetGenerator(pointingProfileGeneratorInECI, Vector3d::X()));
        EXPECT_NO_THROW(Profile::PointingTargetGenerator(pointingProfileGeneratorInECI, Vector3d::Y()));
    }

    {
        const Vector3d customDirection = Vector3d(1.0, 2.0, 3.0).normalized();
        const Profile::PointingTargetGenerator pointing =
            Profile::PointingTargetGenerator(pointingProfileGeneratorInECI, customDirection);
        EXPECT_TRUE(pointing.directionInBodyFrame.isNear(customDirection, 1e-12));
        EXPECT_EQ(pointing.type, Profile::PointingTarget::Type::Generator);
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile, TabulatedPointingTarget)
{
    // Test empty pointing profile throws
    {
        EXPECT_THROW(Profile::TabulatedPointingTarget({}, Vector3d::X()), ostk::core::error::runtime::Undefined);
    }

    // Test valid pointing profile
    {
        const Array<Pair<Instant, Vector3d>> pointingProfileInECI = {
            {Instant::J2000(), Vector3d::X()},
            {Instant::J2000() + Duration::Seconds(10.0), Vector3d::X()},
            {Instant::J2000() + Duration::Seconds(20.0), Vector3d::X()},
            {Instant::J2000() + Duration::Seconds(30.0), Vector3d::X()},
            {Instant::J2000() + Duration::Seconds(40.0), Vector3d::X()},
        };
        EXPECT_NO_THROW(Profile::TabulatedPointingTarget(pointingProfileInECI, Vector3d::X()));
        EXPECT_NO_THROW(
            Profile::TabulatedPointingTarget(pointingProfileInECI, Vector3d::X(), Interpolator::Type::Linear)
        );
    }

    // Verify direction and type are correctly set
    {
        const Array<Pair<Instant, Vector3d>> pointingProfileInECI = {
            {Instant::J2000(), Vector3d::X()},
            {Instant::J2000() + Duration::Seconds(10.0), Vector3d::X()},
            {Instant::J2000() + Duration::Seconds(20.0), Vector3d::X()},
            {Instant::J2000() + Duration::Seconds(30.0), Vector3d::X()},
            {Instant::J2000() + Duration::Seconds(40.0), Vector3d::X()},
        };
        const Vector3d customDirection = Vector3d(1.0, 2.0, 3.0).normalized();
        Profile::TabulatedPointingTarget pointing(pointingProfileInECI, customDirection);
        EXPECT_TRUE(pointing.directionInBodyFrame.isNear(customDirection, 1e-12));
        EXPECT_EQ(pointing.type, Profile::PointingTarget::Type::Tabulated);
    }

    // Verify pointing vector interpolation
    {
        const Array<Pair<Instant, Vector3d>> pointingProfileInECI = {
            {Instant::J2000(), Vector3d::X()},
            {Instant::J2000() + Duration::Seconds(10.0), Vector3d::Y()},
        };
        const Profile::TabulatedPointingTarget pointing(
            pointingProfileInECI, Vector3d::X(), Interpolator::Type::Linear
        );

        EXPECT_VECTORS_ALMOST_EQUAL(pointing.interpolatePointingVectorAt(Instant::J2000()), Vector3d::X(), 1e-12);
        EXPECT_VECTORS_ALMOST_EQUAL(
            pointing.interpolatePointingVectorAt(Instant::J2000() + Duration::Seconds(5.0)),
            Vector3d(0.5, 0.5, 0.0),
            1e-12
        );
        EXPECT_VECTORS_ALMOST_EQUAL(
            pointing.interpolatePointingVectorAt(Instant::J2000() + Duration::Seconds(10.0)), Vector3d::Y(), 1e-12
        );
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile, YawCompensationOrekit)
{
    const Shared<const Earth> earthSPtr_ = std::make_shared<Earth>(Earth::WGS84());

    const Length semiMajorAxis = Length::Kilometers(7000.0);
    const double eccentricity = 0.0;
    const Angle inclination = Angle::Degrees(98.0);
    const Angle raan = Angle::Degrees(0.0);
    const Angle aop = Angle::Degrees(0.0);
    const Angle trueAnomaly = Angle::Degrees(0.0);

    const COE coe = {semiMajorAxis, eccentricity, inclination, raan, aop, trueAnomaly};

    const Instant instant = Instant::DateTime(DateTime(2018, 1, 1, 0, 0, 0), Scale::UTC);
    const Derived gravitationalParameter = EarthGravitationalModel::EGM2008.gravitationalParameter_;
    const Length equatorialRadius = EarthGravitationalModel::EGM2008.equatorialRadius_;
    const double J2 = EarthGravitationalModel::EGM2008.J2_;
    const double J4 = EarthGravitationalModel::EGM2008.J4_;

    const Kepler keplerianModel = {
        coe, instant, gravitationalParameter, equatorialRadius, J2, J4, Kepler::PerturbationType::None
    };
    const Orbit orbit = {keplerianModel, earthSPtr_};
    const Trajectory targetTrajectory = Trajectory(Nadir(orbit));

    // Yaw compensated clocking profile
    const Profile targetSlidingGroundVelocityClockedProfile = Profile::AlignedAndConstrainedPointing(
        orbit,
        std::make_shared<const Profile::TrajectoryPointingTarget>(
            Profile::TrajectoryPointingTarget::TargetPosition(targetTrajectory, Vector3d::Z())
        ),
        std::make_shared<const Profile::TrajectoryPointingTarget>(
            Profile::TrajectoryPointingTarget::TargetSlidingGroundVelocity(targetTrajectory, Vector3d::X())
        )
    );

    // Non-yaw compensated clocking profile
    const Profile targetVelocityClockedProfile = Profile::AlignedAndConstrainedPointing(
        orbit,
        std::make_shared<const Profile::TrajectoryPointingTarget>(
            Profile::TrajectoryPointingTarget::TargetPosition(targetTrajectory, Vector3d::Z())
        ),
        std::make_shared<const Profile::TrajectoryPointingTarget>(
            Profile::TrajectoryPointingTarget::TargetVelocity(targetTrajectory, Vector3d::X())
        )
    );

    const Profile satelliteVelocityClockedProfile = Profile::AlignedAndConstrainedPointing(
        orbit,
        std::make_shared<const Profile::TrajectoryPointingTarget>(
            Profile::TrajectoryPointingTarget::TargetPosition(targetTrajectory, Vector3d::Z())
        ),
        std::make_shared<const Profile::PointingTarget>(Profile::PointingTarget::Type::VelocityECI, Vector3d::X())
    );

    const State targetSlidingGroundVelocityClockedState = targetSlidingGroundVelocityClockedProfile.getStateAt(instant);
    const State targetVelocityClockedProfileState = targetVelocityClockedProfile.getStateAt(instant);
    const State satelliteVelocityClockedState = satelliteVelocityClockedProfile.getStateAt(instant);

    // Values taken from Orekit for unit test
    const Vector4d expectedTargetSlidingGroundVelocityClockedQuaternion = {
        0.07270744620256138, -0.7033625816898471, -0.07270667666769966, 0.7033551344187611
    };
    const Vector4d expectedSatelliteVelocityClockedQuaternion = {
        0.049325536600717236, -0.7053880389500211, -0.04932501463561278, 0.7053805702431075
    };

    EXPECT_VECTORS_ALMOST_EQUAL(
        expectedTargetSlidingGroundVelocityClockedQuaternion,
        targetSlidingGroundVelocityClockedState.getAttitude().toNormalized().toVector(Quaternion::Format::XYZS),
        1e-8
    );
    EXPECT_VECTORS_ALMOST_EQUAL(
        expectedSatelliteVelocityClockedQuaternion,
        targetVelocityClockedProfileState.getAttitude().toNormalized().toVector(Quaternion::Format::XYZS),
        1e-3  // Not as close because this is targetVelocity clocked instead of satelliteVelocity clocked
    );
    EXPECT_VECTORS_ALMOST_EQUAL(
        expectedSatelliteVelocityClockedQuaternion,
        satelliteVelocityClockedState.getAttitude().toNormalized().toVector(Quaternion::Format::XYZS),
        1e-8
    );

    EXPECT_NEAR(
        targetSlidingGroundVelocityClockedState.getAttitude()
            .angularDifferenceWith(satelliteVelocityClockedState.getAttitude())
            .inDegrees(),
        3.803545407107513,
        1e-4
    );
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile, AlignAndConstrainGenerator)
{
    const Instant epoch = Instant::J2000();

    const Shared<Earth> earthSPtr = std::make_shared<Earth>(Earth::Default());

    const Orbit orbit = Orbit::SunSynchronous(epoch, Length::Kilometers(500.0), Time(6, 0, 0), earthSPtr);

    const State state = orbit.getStateAt(epoch);

    {
        // Trajectory
        {
            const Trajectory trajectory = Trajectory::Position(Position::Meters({0.0, 0.0, 0.0}, Frame::ITRF()));
            const auto orientation = Profile::AlignAndConstrainGenerator(
                earthSPtr,
                std::make_shared<Profile::TrajectoryPointingTarget>(
                    Profile::TrajectoryPointingTarget::TargetPosition(trajectory, Vector3d::X())
                ),
                std::make_shared<Profile::PointingTarget>(Profile::PointingTarget::Type::VelocityECI, Vector3d::Y())
            );

            const Quaternion q_B_GCRF = orientation(state);

            EXPECT_VECTORS_ALMOST_EQUAL(
                q_B_GCRF * -state.getPosition().getCoordinates().normalized(), Vector3d::X(), 1e-12
            );
        }

        // Tabulated
        {
            const Array<Pair<Instant, Vector3d>> pointingProfileInECI = {
                {Instant::J2000(), Vector3d::X()},
                {Instant::J2000() + Duration::Seconds(10.0), Vector3d::X()},
                {Instant::J2000() + Duration::Seconds(20.0), Vector3d::X()},
                {Instant::J2000() + Duration::Seconds(30.0), Vector3d::X()},
                {Instant::J2000() + Duration::Seconds(40.0), Vector3d::X()},
            };

            const auto orientation = Profile::AlignAndConstrainGenerator(
                earthSPtr,
                std::make_shared<Profile::TabulatedPointingTarget>(pointingProfileInECI, Vector3d::X()),
                std::make_shared<Profile::PointingTarget>(Profile::PointingTarget::Type::VelocityECI, Vector3d::Y())
            );

            const Quaternion q_B_GCRF = orientation(state);

            EXPECT_VECTORS_ALMOST_EQUAL(q_B_GCRF * Vector3d::X(), Vector3d::X(), 1e-12);
        }

        // Generator
        {
            std::function<Vector3d(const State&)> pointingProfileGeneratorInECI = [](const State&) -> Vector3d
            {
                return Vector3d::X();
            };

            const auto orientation = Profile::AlignAndConstrainGenerator(
                earthSPtr,
                std::make_shared<Profile::PointingTargetGenerator>(pointingProfileGeneratorInECI, Vector3d::X()),
                std::make_shared<Profile::PointingTarget>(Profile::PointingTarget::Type::VelocityECI, Vector3d::Y())
            );

            const Quaternion q_B_GCRF = orientation(state);

            EXPECT_VECTORS_ALMOST_EQUAL(q_B_GCRF * Vector3d::X(), Vector3d::X(), 1e-12);
        }

        // Velocity ECEF
        {
            const auto orientation = Profile::AlignAndConstrainGenerator(
                earthSPtr,
                std::make_shared<Profile::PointingTarget>(Profile::PointingTarget::Type::VelocityECEF, Vector3d::X()),
                std::make_shared<Profile::PointingTarget>(Profile::PointingTarget::Type::GeocentricNadir, Vector3d::Z())
            );

            const Quaternion q_B_GCRF = orientation(state);

            const Vector3d expectedVelocityDirection_ECEF_in_GCRF =
                Frame::ITRF()
                    ->getTransformTo(Frame::GCRF(), epoch)
                    .applyToVector(state.inFrame(Frame::ITRF()).getVelocity().getCoordinates())
                    .normalized();

            EXPECT_VECTORS_ALMOST_EQUAL(
                q_B_GCRF.toInverse() * Vector3d::X(), expectedVelocityDirection_ECEF_in_GCRF, 1e-12
            );
            // Ensure that the result is far off from the ECI velocity direction (we want the ECEF here)
            EXPECT_GT(
                Angle::Between(expectedVelocityDirection_ECEF_in_GCRF, state.getVelocity().getCoordinates())
                    .inDegrees(),
                1.0
            );
        }
    }

    {
        // Test angular clocking offset: verify that a 90 degree offset results in a 90 degree angle
        // between the VelocityECI direction and the clocking axis
        const Shared<const Profile::PointingTarget> alignmentPointingTargetSPtr =
            std::make_shared<Profile::PointingTarget>(Profile::PointingTarget::Type::GeocentricNadir, Vector3d::X());

        const Shared<const Profile::PointingTarget> clockingPointingTargetSPtr =
            std::make_shared<Profile::PointingTarget>(Profile::PointingTarget::Type::VelocityECI, Vector3d::Y());

        // Apply 90 degree angular clocking offset
        const Angle angularClockingOffset = Angle::Degrees(90.0);
        const auto orientation = Profile::AlignAndConstrainGenerator(
            earthSPtr, alignmentPointingTargetSPtr, clockingPointingTargetSPtr, angularClockingOffset
        );

        const Quaternion q_B_GCRF = orientation(state);

        // Get the clocking axis (Y axis) in body frame, transformed to ECI frame
        const Vector3d clockingAxisInECI = q_B_GCRF.toInverse() * Vector3d::Y();

        // Get the VelocityECI direction in ECI frame
        const Vector3d velocityECIDirection = state.getVelocity().getCoordinates().normalized();

        // Compute the angle between the clocking axis and the VelocityECI direction
        const Angle angleBetween = Angle::Between(clockingAxisInECI, velocityECIDirection);

        // Verify that the angle is 90 degrees (within tolerance)
        EXPECT_NEAR(angleBetween.inRadians(), angularClockingOffset.inRadians(), 1e-6);
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile, CustomPointing)
{
    const Instant epoch = Instant::J2000();

    const Shared<Earth> earthSPtr = std::make_shared<Earth>(Earth::Default());

    const Orbit orbit = Orbit::SunSynchronous(epoch, Length::Kilometers(500.0), Time(6, 0, 0), earthSPtr);

    const Shared<const Profile::PointingTarget> alignmentPointingTargetSPtr =
        std::make_shared<Profile::PointingTarget>(Profile::PointingTarget::Type::VelocityECI, Vector3d::X());

    const Shared<const Profile::PointingTarget> clockingPointingTargetSPtr =
        std::make_shared<Profile::PointingTarget>(Profile::PointingTarget::Type::OrbitalMomentum, Vector3d::Y());

    {
        // VNC frame

        const auto orientation =
            Profile::AlignAndConstrainGenerator(earthSPtr, alignmentPointingTargetSPtr, clockingPointingTargetSPtr);

        const Profile calculatedProfile = Profile::CustomPointing(orbit, orientation);

        // Compare against Orbit VNC frame which has been validated

        const Profile expectedProfile = Profile::ConstantLocalOrbitalFramePointing(orbit, Orbit::FrameType::VNC);

        for (const auto instant :
             Interval::Closed(epoch, epoch + Duration::Hours(1.0)).generateGrid(Duration::Minutes(5.0)))
        {
            const State calculatedState = calculatedProfile.getStateAt(instant);
            const State expectedState = expectedProfile.getStateAt(instant);

            EXPECT_VECTORS_ALMOST_EQUAL(
                calculatedState.getPosition().getCoordinates(), expectedState.getPosition().getCoordinates(), 1e-6
            );
            EXPECT_VECTORS_ALMOST_EQUAL(
                calculatedState.getVelocity().getCoordinates(), expectedState.getVelocity().getCoordinates(), 1e-6
            );
            EXPECT_TRUE(calculatedState.getAttitude().isNear(expectedState.getAttitude(), Angle::Arcseconds(1e-12)));
            EXPECT_VECTORS_ALMOST_EQUAL(
                calculatedState.getAngularVelocity(), expectedState.getAngularVelocity(), 1e-10
            );
        }
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile, AlignedAndConstrainedPointing)
{
    const Instant epoch = Instant::J2000();

    const Shared<Earth> earthSPtr = std::make_shared<Earth>(Earth::Default());

    const Orbit orbit = Orbit::SunSynchronous(epoch, Length::Kilometers(500.0), Time(6, 0, 0), earthSPtr);

    const Shared<const Profile::PointingTarget> alignmentPointingTargetSPtr =
        std::make_shared<Profile::PointingTarget>(Profile::PointingTarget::Type::VelocityECI, Vector3d::X());

    const Shared<const Profile::PointingTarget> clockingPointingTargetSPtr =
        std::make_shared<Profile::PointingTarget>(Profile::PointingTarget::Type::OrbitalMomentum, Vector3d::Y());

    // Self consistent test for the interface function
    {
        const auto orientation =
            Profile::AlignAndConstrainGenerator(earthSPtr, alignmentPointingTargetSPtr, clockingPointingTargetSPtr);

        const Profile expectedProfile = Profile::CustomPointing(orbit, orientation);

        const Profile calculatedProfile =
            Profile::AlignedAndConstrainedPointing(orbit, alignmentPointingTargetSPtr, clockingPointingTargetSPtr);

        for (const auto instant :
             Interval::Closed(epoch, epoch + Duration::Hours(1.0)).generateGrid(Duration::Minutes(5.0)))
        {
            const State calculatedState = calculatedProfile.getStateAt(instant);
            const State expectedState = expectedProfile.getStateAt(instant);

            EXPECT_VECTORS_ALMOST_EQUAL(
                calculatedState.getPosition().getCoordinates(), expectedState.getPosition().getCoordinates(), 1e-15
            );
            EXPECT_VECTORS_ALMOST_EQUAL(
                calculatedState.getVelocity().getCoordinates(), expectedState.getVelocity().getCoordinates(), 1e-15
            );
            EXPECT_TRUE(calculatedState.getAttitude().isNear(expectedState.getAttitude(), Angle::Arcseconds(1e-15)));
        }
    }

    // Regression test for dangling orbit reference when a constrained pointing profile
    {
        std::optional<Profile> profile = std::nullopt;
        {
            const Orbit anotherOrbit =
                Orbit::SunSynchronous(epoch, Length::Kilometers(500.0), Time(6, 0, 0), earthSPtr);

            profile = Profile::AlignedAndConstrainedPointing(
                anotherOrbit, alignmentPointingTargetSPtr, clockingPointingTargetSPtr
            );
        }

        ASSERT_TRUE(profile.has_value());
        EXPECT_NO_THROW(profile->getStateAt(epoch));
    }

    {
        const Angle angularClockingOffset = Angle::Degrees(90.0);

        const Shared<const Profile::PointingTarget> anotherAlignmentPointingTargetSPtr =
            std::make_shared<Profile::PointingTarget>(Profile::PointingTarget::Type::GeocentricNadir, Vector3d::Z());

        const Shared<const Profile::PointingTarget> anotherClockingPointingTargetSPtr =
            std::make_shared<Profile::PointingTarget>(Profile::PointingTarget::Type::VelocityECI, Vector3d::Y());

        const Profile calculatedProfile = Profile::AlignedAndConstrainedPointing(
            orbit, anotherAlignmentPointingTargetSPtr, anotherClockingPointingTargetSPtr, angularClockingOffset
        );

        const State state = calculatedProfile.getStateAt(epoch);

        const Quaternion q_B_GCRF = state.getAttitude();

        // Get the clocking axis (Y axis) in body frame, transformed to ECI frame
        const Vector3d clockingAxisInECI = q_B_GCRF.toInverse() * Vector3d::Y();

        // Get the VelocityECI direction in ECI frame
        const Vector3d velocityECIDirection = state.getVelocity().getCoordinates().normalized();

        EXPECT_NEAR(
            Angle::Between(clockingAxisInECI, velocityECIDirection).inDegrees(), angularClockingOffset.inDegrees(), 1e-6
        );
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile, CustomPointing_AngularVelocity)
{
    const Instant epoch = Instant::J2000();

    const Shared<Earth> earthSPtr = std::make_shared<Earth>(Earth::Default());

    // Unperturbed circular orbit: the nadir-pointing body frame rotates uniformly at the mean motion, about the
    // orbital momentum direction.
    const Length altitude = Length::Kilometers(500.0);

    const Orbit orbit = Orbit::Circular(epoch, altitude, Angle::Degrees(45.0), earthSPtr);

    const double semiMajorAxis_m = (earthSPtr->getEquatorialRadius() + altitude).inMeters();
    const double gravitationalParameter_SI = earthSPtr->getGravitationalParameter().in(
        Derived::Unit::GravitationalParameter(Length::Unit::Meter, ostk::physics::unit::Time::Unit::Second)
    );
    const double meanMotion_radps = std::sqrt(gravitationalParameter_SI / std::pow(semiMajorAxis_m, 3));

    // +Z towards nadir, +X along the velocity: +Y is then opposite to the orbital momentum
    const Shared<const Profile::PointingTarget> nadirTargetSPtr =
        std::make_shared<Profile::PointingTarget>(Profile::PointingTarget::Type::GeocentricNadir, Vector3d::Z());
    const Shared<const Profile::PointingTarget> velocityTargetSPtr =
        std::make_shared<Profile::PointingTarget>(Profile::PointingTarget::Type::VelocityECI, Vector3d::X());

    const Vector3d w_B_GCRF_in_B_expected = {0.0, -meanMotion_radps, 0.0};

    const Array<Instant> instants =
        Interval::Closed(epoch, epoch + Duration::Hours(1.0)).generateGrid(Duration::Minutes(5.0));

    // Nadir pointing on an analytical orbit: central difference against the analytical angular velocity
    {
        const Profile profile = Profile::AlignedAndConstrainedPointing(orbit, nadirTargetSPtr, velocityTargetSPtr);

        EXPECT_EQ(profile.getModel().getContinuousIntervalAt(epoch), std::nullopt);

        for (const auto& instant : instants)
        {
            const State state = profile.getStateAt(instant);

            EXPECT_VECTORS_ALMOST_EQUAL(state.getAngularVelocity(), w_B_GCRF_in_B_expected, 1e-13);
        }
    }

    // Custom orientation generator spinning at a constant rate about a fixed body axis
    {
        const Vector3d spinAxis = Vector3d(1.0, 2.0, 3.0).normalized();
        const double spinRate_radps = 0.01;

        const Quaternion q_B0_GCRF = Quaternion::RotationVector(RotationVector::X(Angle::Degrees(30.0)));

        const auto orientationGenerator = [epoch, spinAxis, spinRate_radps, q_B0_GCRF](const State& aState
                                          ) -> Quaternion
        {
            const double elapsedTime_s = (aState.getInstant() - epoch).inSeconds();

            return Quaternion::RotationVector(RotationVector(spinAxis, Angle::Radians(spinRate_radps * elapsedTime_s))
                   ) *
                   q_B0_GCRF;
        };

        const Profile profile = Profile::CustomPointing(orbit, orientationGenerator);

        for (const auto& instant : instants)
        {
            const State state = profile.getStateAt(instant);

            EXPECT_VECTORS_ALMOST_EQUAL(state.getAngularVelocity(), spinAxis * spinRate_radps, 1e-12);
        }
    }

    // Constant orientation: zero angular velocity
    {
        const Quaternion q_B_GCRF = Quaternion::RotationVector(RotationVector::Z(Angle::Degrees(45.0)));

        const Profile profile = Profile::CustomPointing(
            orbit,
            [q_B_GCRF](const State&) -> Quaternion
            {
                return q_B_GCRF;
            }
        );

        for (const auto& instant : instants)
        {
            const State state = profile.getStateAt(instant);

            EXPECT_VECTORS_ALMOST_EQUAL(state.getAngularVelocity(), Vector3d::Zero(), 1e-15);
        }
    }

    // Tabulated orbit: one-sided differences at the bounds, central difference elsewhere
    {
        const Interval tabulatedInterval = Interval::Closed(epoch, epoch + Duration::Minutes(10.0));

        const Array<State> tabulatedStates = orbit.getStatesAt(tabulatedInterval.generateGrid(Duration::Seconds(10.0)));

        const Orbit tabulatedOrbit = {
            TabulatedOrbitModel(tabulatedStates, Interpolator::Type::BarycentricRational), earthSPtr
        };

        const Profile profile =
            Profile::AlignedAndConstrainedPointing(tabulatedOrbit, nadirTargetSPtr, velocityTargetSPtr);

        EXPECT_EQ(profile.getModel().getContinuousIntervalAt(tabulatedInterval.getCenter()), tabulatedInterval);

        const Array<Instant> tabulatedInstants = {
            tabulatedInterval.getStart(),                            // Forward difference
            tabulatedInterval.getStart() + Duration::Seconds(0.05),  // Forward difference (within one step)
            tabulatedInterval.getStart() + Duration::Minutes(5.0),   // Central difference
            tabulatedInterval.getEnd() - Duration::Seconds(0.05),    // Backward difference (within one step)
            tabulatedInterval.getEnd(),                              // Backward difference
        };

        for (const auto& instant : tabulatedInstants)
        {
            const State state = profile.getStateAt(instant);

            EXPECT_VECTORS_ALMOST_EQUAL(state.getAngularVelocity(), w_B_GCRF_in_B_expected, 1e-9);
        }

        // Outside of the tabulated interval, the profile itself is undefined

        EXPECT_THROW(
            profile.getStateAt(tabulatedInterval.getStart() - Duration::Seconds(1.0)), ostk::core::error::RuntimeError
        );
        EXPECT_THROW(
            profile.getStateAt(tabulatedInterval.getEnd() + Duration::Seconds(1.0)), ostk::core::error::RuntimeError
        );
    }

    // Tabulated target trajectory, defined over a narrower interval than the orbit: the one-sided differences are
    // taken at the bounds of the target trajectory
    {
        const Interval targetInterval =
            Interval::Closed(epoch + Duration::Minutes(2.0), epoch + Duration::Minutes(8.0));

        // Pointing at the center of the Earth is equivalent to geocentric nadir pointing
        const Trajectory earthCenterTrajectory = Trajectory::Position(Position::Meters({0.0, 0.0, 0.0}, Frame::ITRF()));

        const Trajectory tabulatedEarthCenterTrajectory = {TabulatedTrajectoryModel(
            earthCenterTrajectory.getStatesAt(targetInterval.generateGrid(Duration::Minutes(1.0))),
            Interpolator::Type::Linear
        )};

        const Shared<const Profile::PointingTarget> earthCenterTargetSPtr =
            std::make_shared<Profile::TrajectoryPointingTarget>(
                Profile::TrajectoryPointingTarget::TargetPosition(tabulatedEarthCenterTrajectory, Vector3d::Z())
            );

        const Profile profile =
            Profile::AlignedAndConstrainedPointing(orbit, earthCenterTargetSPtr, velocityTargetSPtr);

        EXPECT_EQ(profile.getModel().getContinuousIntervalAt(targetInterval.getCenter()), targetInterval);

        const Array<Instant> targetInstants = {
            targetInterval.getStart(),                            // Forward difference
            targetInterval.getStart() + Duration::Seconds(0.05),  // Forward difference (within one step)
            targetInterval.getStart() + Duration::Minutes(3.0),   // Central difference
            targetInterval.getEnd() - Duration::Seconds(0.05),    // Backward difference (within one step)
            targetInterval.getEnd(),                              // Backward difference
        };

        for (const auto& instant : targetInstants)
        {
            const State state = profile.getStateAt(instant);

            EXPECT_VECTORS_ALMOST_EQUAL(state.getAngularVelocity(), w_B_GCRF_in_B_expected, 1e-12);
        }

        // Outside of the target interval, the profile is undefined even though the orbit is defined

        EXPECT_THROW(
            profile.getStateAt(targetInterval.getStart() - Duration::Seconds(1.0)), ostk::core::error::RuntimeError
        );
        EXPECT_THROW(
            profile.getStateAt(targetInterval.getEnd() + Duration::Seconds(1.0)), ostk::core::error::RuntimeError
        );

        // The profile can be constructed even if the orbit and the target trajectory are not defined over a common
        // interval: their own errors are raised when it is evaluated

        const Orbit disjointTabulatedOrbit = {
            TabulatedOrbitModel(
                orbit.getStatesAt(Interval::Closed(epoch + Duration::Minutes(10.0), epoch + Duration::Minutes(20.0))
                                      .generateGrid(Duration::Seconds(10.0))),
                Interpolator::Type::BarycentricRational
            ),
            earthSPtr
        };

        const Profile disjointProfile =
            Profile::AlignedAndConstrainedPointing(disjointTabulatedOrbit, earthCenterTargetSPtr, velocityTargetSPtr);

        for (const Instant& instant :
             {epoch + Duration::Minutes(5.0), epoch + Duration::Minutes(9.0), epoch + Duration::Minutes(15.0)})
        {
            EXPECT_THROW(disjointProfile.getStateAt(instant), ostk::core::error::RuntimeError);
            EXPECT_THROW(disjointProfile.getAngularAccelerationAt(instant), ostk::core::error::RuntimeError);
        }
    }

    // Nadir target trajectory of a tabulated orbit: defined up to the bounds of the orbit
    {
        const Interval tabulatedInterval = Interval::Closed(epoch, epoch + Duration::Minutes(10.0));

        const Orbit tabulatedOrbit = {
            TabulatedOrbitModel(
                orbit.getStatesAt(tabulatedInterval.generateGrid(Duration::Seconds(10.0))),
                Interpolator::Type::BarycentricRational
            ),
            earthSPtr
        };

        const Trajectory tabulatedNadirTrajectory = {Nadir(tabulatedOrbit)};
        const Trajectory nadirTrajectory = {Nadir(orbit)};

        const Profile tabulatedProfile = Profile::AlignedAndConstrainedPointing(
            tabulatedOrbit,
            std::make_shared<Profile::TrajectoryPointingTarget>(
                Profile::TrajectoryPointingTarget::TargetPosition(tabulatedNadirTrajectory, Vector3d::Z())
            ),
            velocityTargetSPtr
        );
        const Profile profile = Profile::AlignedAndConstrainedPointing(
            orbit,
            std::make_shared<Profile::TrajectoryPointingTarget>(
                Profile::TrajectoryPointingTarget::TargetPosition(nadirTrajectory, Vector3d::Z())
            ),
            velocityTargetSPtr
        );

        EXPECT_EQ(
            tabulatedProfile.getModel().getContinuousIntervalAt(tabulatedInterval.getCenter()), tabulatedInterval
        );

        const Array<Instant> tabulatedInstants = {
            tabulatedInterval.getStart(),                           // Forward difference
            tabulatedInterval.getStart() + Duration::Minutes(5.0),  // Central difference
            tabulatedInterval.getEnd(),                             // Backward difference
        };

        for (const auto& instant : tabulatedInstants)
        {
            const State state = tabulatedProfile.getStateAt(instant);

            EXPECT_VECTORS_ALMOST_EQUAL(
                state.getAngularVelocity(), profile.getStateAt(instant).getAngularVelocity(), 1e-9
            );
        }
    }

    // Errors raised when evaluating the orientation are propagated, rather than marking a bound of the finite
    // difference
    {
        const Instant failureInstant = epoch + Duration::Minutes(5.0);

        const Quaternion q_B_GCRF = Quaternion::RotationVector(RotationVector::Z(Angle::Degrees(45.0)));

        const Profile profile = Profile::CustomPointing(
            orbit,
            [failureInstant, q_B_GCRF](const State& aState) -> Quaternion
            {
                if (aState.getInstant() > failureInstant)
                {
                    throw ostk::core::error::runtime::Wrong("Instant");
                }

                return q_B_GCRF;
            }
        );

        EXPECT_NO_THROW(profile.getStateAt(failureInstant - Duration::Seconds(1.0)));

        // The forward probe lies beyond the failure instant
        EXPECT_THROW(profile.getStateAt(failureInstant), ostk::core::error::runtime::Wrong);
    }
}

/// Tracking of a ground target, from a low Earth orbit that passes next to it 5 minutes after the epoch: unlike nadir
/// pointing on a circular orbit, neither its angular velocity (up to 1.5e-2 rad/s) nor its angular acceleration (up to
/// 1.3e-4 rad/s^2) are constant.
class OpenSpaceToolkit_Astrodynamics_Flight_Profile_AngularRates : public ::testing::Test
{
   protected:
    struct Rates
    {
        Vector3d angularVelocity;
        Vector3d angularAcceleration;
    };

    using Arcs = Array<Pair<Shared<const OrbitModel>, Interval>>;

    static Shared<const Kepler> GenerateKeplerModel(
        const Instant& anEpoch,
        const Angle& aTrueAnomaly = Angle::Zero(),
        const Length& aSemiMajorAxis = Length::Kilometers(6878.137),
        const double& anEccentricity = 0.001
    )
    {
        return std::make_shared<const Kepler>(Kepler(
            COE(aSemiMajorAxis,
                anEccentricity,
                Angle::Degrees(97.4),
                Angle::Degrees(10.0),
                Angle::Degrees(30.0),
                aTrueAnomaly),
            anEpoch,
            EarthGravitationalModel::EGM2008.gravitationalParameter_,
            EarthGravitationalModel::EGM2008.equatorialRadius_,
            EarthGravitationalModel::EGM2008.J2_,
            EarthGravitationalModel::EGM2008.J4_,
            Kepler::PerturbationType::None
        ));
    }

    /// Ground target that is next to the ground track of an orbit at a given instant
    static Shared<const Profile::PointingTarget> GenerateGroundTarget(
        const Orbit& anOrbit, const Instant& anInstant, const Shared<const Earth>& anEarthSPtr
    )
    {
        const LLA subsatelliteLLA = LLA::FromPosition(
            anOrbit.getStateAt(anInstant).getPosition().inFrame(Frame::ITRF(), anInstant), anEarthSPtr
        );

        const LLA targetLLA = {
            subsatelliteLLA.getLatitude(),
            subsatelliteLLA.getLongitude() + Angle::Degrees(2.0),
            Length::Meters(0.0),
        };

        const Trajectory targetTrajectory = Trajectory::Position(Position::Meters(
            targetLLA.toCartesian(anEarthSPtr->getEquatorialRadius(), anEarthSPtr->getFlattening()), Frame::ITRF()
        ));

        return std::make_shared<Profile::TrajectoryPointingTarget>(
            Profile::TrajectoryPointingTarget::TargetPosition(targetTrajectory, Vector3d::Z())
        );
    }

    Instant instantAt(const double& aDuration_s) const
    {
        return epoch_ + Duration::Seconds(aDuration_s);
    }

    Orbit generateCompositeOrbit(const Arcs& anArcArray, const bool& allowExtrapolation = false) const
    {
        return {
            Composite(anArcArray, {CartesianPosition::Default(), CartesianVelocity::Default()}, allowExtrapolation),
            earthSPtr_,
        };
    }

    Profile generateTrackingProfile(const Orbit& anOrbit) const
    {
        return Profile::AlignedAndConstrainedPointing(anOrbit, targetSPtr_, velocityTargetSPtr_);
    }

    /// Eighth-order central differences of the attitude, on an orbit without bounds. Changing their step from 1 to 2
    /// seconds changes them by less than 4e-10 rad/s and 7e-10 rad/s^2.
    Rates calculateReferenceRatesAt(
        const Orbit& anOrbit, const Instant& anInstant, const Shared<const Profile::PointingTarget>& aTargetSPtr
    ) const
    {
        const auto orientationGenerator =
            Profile::AlignAndConstrainGenerator(earthSPtr_, aTargetSPtr, velocityTargetSPtr_);

        const auto orientationAt = [&](const int& aStepCount) -> Quaternion
        {
            return orientationGenerator(
                anOrbit.getStateAt(anInstant + Duration::Seconds(1.0) * double(aStepCount)).inFrame(Frame::GCRF())
            );
        };

        const Array<double> firstDerivativeCoefficients = {4.0 / 5.0, -1.0 / 5.0, 4.0 / 105.0, -1.0 / 280.0};
        const Array<double> secondDerivativeCoefficients = {8.0 / 5.0, -1.0 / 5.0, 8.0 / 315.0, -1.0 / 560.0};

        const Quaternion orientation = orientationAt(0);

        Rates rates = {Vector3d::Zero(), Vector3d::Zero()};

        for (int stepCount = 1; stepCount <= 4; ++stepCount)
        {
            const Vector3d nextRotation = ComputeRotationVector(orientationAt(stepCount), orientation);
            const Vector3d previousRotation = ComputeRotationVector(orientationAt(-stepCount), orientation);

            rates.angularVelocity += firstDerivativeCoefficients[stepCount - 1] * (nextRotation - previousRotation);
            rates.angularAcceleration +=
                secondDerivativeCoefficients[stepCount - 1] * (nextRotation + previousRotation);
        }

        return rates;
    }

    Rates calculateReferenceRatesAt(const Orbit& anOrbit, const Instant& anInstant) const
    {
        return this->calculateReferenceRatesAt(anOrbit, anInstant, targetSPtr_);
    }

    static void ExpectRates(
        const Profile& aProfile,
        const Instant& anInstant,
        const Rates& aReferenceRates,
        const double& anAngularVelocityTolerance,
        const double& anAngularAccelerationTolerance
    )
    {
        SCOPED_TRACE(anInstant.toString());

        EXPECT_LT(
            (aProfile.getStateAt(anInstant).getAngularVelocity() - aReferenceRates.angularVelocity).norm(),
            anAngularVelocityTolerance
        );
        EXPECT_LT(
            (aProfile.getAngularAccelerationAt(anInstant) - aReferenceRates.angularAcceleration).norm(),
            anAngularAccelerationTolerance
        );
    }

    const Instant epoch_ = Instant::DateTime(DateTime(2024, 1, 1, 0, 0, 0), Scale::UTC);

    const Shared<const Earth> earthSPtr_ = std::make_shared<Earth>(Earth::Default());

    const Shared<const Kepler> keplerModelSPtr_ = GenerateKeplerModel(epoch_);
    const Orbit orbit_ = {*keplerModelSPtr_, earthSPtr_};

    // Same orbit, 1 km ahead: the angular velocity differs by 3.3e-6 rad/s at the closest approach to the target
    const Shared<const Kepler> aheadKeplerModelSPtr_ = GenerateKeplerModel(epoch_, Angle::Radians(1000.0 / 6878137.0));
    const Orbit aheadOrbit_ = {*aheadKeplerModelSPtr_, earthSPtr_};

    const Shared<const Profile::PointingTarget> velocityTargetSPtr_ =
        std::make_shared<Profile::PointingTarget>(Profile::PointingTarget::Type::VelocityECI, Vector3d::X());

    const Shared<const Profile::PointingTarget> targetSPtr_ =
        GenerateGroundTarget(orbit_, epoch_ + Duration::Seconds(300.0), earthSPtr_);
};

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile_AngularRates, BoundedOrbit)
{
    // Measured maximum errors over the pass: 9.4e-9 rad/s and 8.7e-9 rad/s^2 inside, 1.1e-8 rad/s and 1.9e-7 rad/s^2 at
    // the bounds, 6.6e-8 rad/s^2 between one and two steps away from them

    const double angularVelocityTolerance = 1.5e-8;
    const double angularAccelerationTolerance = 1.2e-8;
    const double boundAngularAccelerationTolerance = 2.5e-7;

    double maximumAngularVelocity = 0.0;
    double maximumAngularAcceleration = 0.0;

    for (const Interval::Type& intervalType : {Interval::Type::Closed, Interval::Type::Open})
    {
        // Closest instants to the bounds
        const Duration margin = (intervalType == Interval::Type::Open) ? Duration::Nanoseconds(1.0) : Duration::Zero();

        for (double start_s = 200.0; start_s < 400.0; start_s += 20.0)
        {
            const Instant start = instantAt(start_s);
            const Instant end = instantAt(start_s + 20.0);

            const Orbit boundedOrbit = generateCompositeOrbit({{keplerModelSPtr_, Interval(start, end, intervalType)}});

            const Profile profile = generateTrackingProfile(boundedOrbit);

            // Inside: central differences
            for (const Instant& instant : {
                     start + Duration::Seconds(0.25),
                     start + Duration::Seconds(10.0),
                     end - Duration::Seconds(0.25),
                 })
            {
                const Rates referenceRates = calculateReferenceRatesAt(orbit_, instant);

                ExpectRates(profile, instant, referenceRates, angularVelocityTolerance, angularAccelerationTolerance);

                maximumAngularVelocity = std::max(maximumAngularVelocity, referenceRates.angularVelocity.norm());
                maximumAngularAcceleration =
                    std::max(maximumAngularAcceleration, referenceRates.angularAcceleration.norm());
            }

            // At both bounds, and part-way into the stencil
            for (const Duration& offset :
                 {margin,
                  Duration::Seconds(0.05),
                  Duration::Seconds(0.1),
                  Duration::Seconds(0.15),
                  Duration::Seconds(0.2)})
            {
                for (const Instant& instant : {start + offset, end - offset})
                {
                    ExpectRates(
                        profile,
                        instant,
                        calculateReferenceRatesAt(orbit_, instant),
                        angularVelocityTolerance,
                        boundAngularAccelerationTolerance
                    );
                }
            }

            // Outside, the error is that of the orbit

            for (const Instant& instant : {start - Duration::Nanoseconds(1.0), end + Duration::Nanoseconds(1.0)})
            {
                EXPECT_THROW(profile.getStateAt(instant), ostk::core::error::RuntimeError);
                EXPECT_THROW(profile.getAngularAccelerationAt(instant), ostk::core::error::RuntimeError);
            }
        }
    }

    EXPECT_GT(maximumAngularVelocity, 1e-2);
    EXPECT_GT(maximumAngularAcceleration, 1e-4);
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile_AngularRates, CompositeOrbit)
{
    // Same tolerances as for a bounded orbit (measured: 1.2e-8 rad/s and 1.9e-7 rad/s^2). Reaching across a seam would
    // be at least 1e-3 rad/s off, as the position jumps by 1 km.

    const double angularVelocityTolerance = 1.5e-8;
    const double angularAccelerationTolerance = 2.5e-7;

    const Instant start = instantAt(200.0);
    const Instant seam = instantAt(300.0);
    const Instant end = instantAt(400.0);

    const auto expectRates = [&](const Profile& aProfile, const Orbit& aReferenceOrbit, const Array<Instant>& instants)
    {
        for (const Instant& instant : instants)
        {
            ExpectRates(
                aProfile,
                instant,
                calculateReferenceRatesAt(aReferenceOrbit, instant),
                angularVelocityTolerance,
                angularAccelerationTolerance
            );
        }
    };

    const Array<Instant> instantsBeforeSeam = {
        start,
        start + Duration::Seconds(0.05),
        instantAt(250.0),
        seam - Duration::Seconds(0.15),
        seam - Duration::Seconds(0.05),
        seam - Duration::Nanoseconds(1.0),
    };
    const Array<Instant> instantsAfterSeam = {
        seam + Duration::Nanoseconds(1.0),
        seam + Duration::Seconds(0.05),
        seam + Duration::Seconds(0.15),
        instantAt(350.0),
        end - Duration::Seconds(0.05),
        end,
    };

    // The seam belongs to the second arc
    {
        const Profile profile = generateTrackingProfile(generateCompositeOrbit({
            {keplerModelSPtr_, Interval::HalfOpenRight(start, seam)},
            {aheadKeplerModelSPtr_, Interval::Closed(seam, end)},
        }));

        expectRates(profile, orbit_, instantsBeforeSeam);
        expectRates(profile, aheadOrbit_, instantsAfterSeam);
        expectRates(profile, aheadOrbit_, {seam});
    }

    // The seam belongs to both arcs, whose states are averaged there and only there: the rates are those of the second
    // arc
    {
        const Profile profile = generateTrackingProfile(generateCompositeOrbit({
            {keplerModelSPtr_, Interval::Closed(start, seam)},
            {aheadKeplerModelSPtr_, Interval::Closed(seam, end)},
        }));

        expectRates(profile, orbit_, instantsBeforeSeam);
        expectRates(profile, aheadOrbit_, instantsAfterSeam);
        expectRates(profile, aheadOrbit_, {seam});
    }

    // Overlapping arcs, whose states are averaged: the rates are in between
    {
        const Profile profile = generateTrackingProfile(generateCompositeOrbit({
            {keplerModelSPtr_, Interval::Closed(start, seam + Duration::Seconds(1.0))},
            {aheadKeplerModelSPtr_, Interval::Closed(seam - Duration::Seconds(1.0), end)},
        }));

        expectRates(profile, orbit_, {start, seam - Duration::Seconds(1.0) - Duration::Nanoseconds(1.0)});
        expectRates(profile, aheadOrbit_, {seam + Duration::Seconds(1.0) + Duration::Nanoseconds(1.0), end});

        for (const Instant& instant : {seam - Duration::Seconds(1.0), seam, seam + Duration::Seconds(1.0)})
        {
            const Rates rates = calculateReferenceRatesAt(orbit_, instant);
            const Rates aheadRates = calculateReferenceRatesAt(aheadOrbit_, instant);

            const Rates averageRates = {
                (rates.angularVelocity + aheadRates.angularVelocity) / 2.0,
                (rates.angularAcceleration + aheadRates.angularAcceleration) / 2.0,
            };

            ExpectRates(profile, instant, averageRates, angularVelocityTolerance, angularAccelerationTolerance);
        }
    }

    // Extrapolation: the bounds of the arcs are not those of the orbit
    {
        const Profile profile = generateTrackingProfile(
            generateCompositeOrbit({{keplerModelSPtr_, Interval::Closed(instantAt(280.0), instantAt(320.0))}}, true)
        );

        expectRates(profile, orbit_, {start, instantAt(280.0), seam, instantAt(320.0), end});
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile_AngularRates, SGP4Orbit)
{
    const TLE tle = {
        "1 25544U 98067A   18231.17878740  .00000187  00000-0  10196-4 0  9994",
        "2 25544  51.6447  64.7824 0005971  73.1467  36.4366 15.53848234128316",
    };
    TLE nextTle = tle;
    nextTle.setEpoch(tle.getEpoch() + Duration::Days(1.0));

    const Orbit orbit = {SGP4(tle, Frame::GCRF()), earthSPtr_};
    const Orbit nextOrbit = {SGP4(nextTle, Frame::GCRF()), earthSPtr_};

    // The TLE is the same half a day later: there is a jump of thousands of kilometers at the seam
    const Instant start = tle.getEpoch() - Duration::Seconds(1.0);
    const Instant seam = tle.getEpoch() + Duration::Hours(12.0);
    const Instant end = nextTle.getEpoch() + Duration::Seconds(1.0);

    const auto expectRates = [&](const Array<Pair<TLE, Interval>>& aTleIntervalArray,
                                 const Orbit& aReferenceOrbit,
                                 const Array<Instant>& instants)
    {
        for (const Instant& instant : instants)
        {
            // Target next to the ground track, for the rates to be significant wherever they are evaluated
            const Shared<const Profile::PointingTarget> targetSPtr =
                GenerateGroundTarget(aReferenceOrbit, instant + Duration::Seconds(20.0), earthSPtr_);

            const Rates referenceRates = calculateReferenceRatesAt(aReferenceOrbit, instant, targetSPtr);

            EXPECT_GT(referenceRates.angularVelocity.norm(), 1e-2);

            const Profile profile = Profile::AlignedAndConstrainedPointing(
                {SGP4(aTleIntervalArray, Frame::GCRF()), earthSPtr_}, targetSPtr, velocityTargetSPtr_
            );

            // Measured maximum errors: 1.9e-9 rad/s and 4.8e-8 rad/s^2
            ExpectRates(profile, instant, referenceRates, 3e-9, 7e-8);
        }
    };

    // The seam belongs to the second TLE
    {
        const Array<Pair<TLE, Interval>> tleIntervals = {
            {tle, Interval::HalfOpenRight(start, seam)},
            {nextTle, Interval::Closed(seam, end)},
        };

        expectRates(
            tleIntervals,
            orbit,
            {start, start + Duration::Seconds(0.05), seam - Duration::Seconds(0.05), seam - Duration::Nanoseconds(1.0)}
        );
        expectRates(
            tleIntervals, nextOrbit, {seam, seam + Duration::Seconds(0.05), end - Duration::Seconds(0.05), end}
        );
    }

    // The seam belongs to both TLEs: the first one is used
    {
        const Array<Pair<TLE, Interval>> tleIntervals = {
            {tle, Interval::Closed(start, seam)},
            {nextTle, Interval::Closed(seam, end)},
        };

        expectRates(tleIntervals, orbit, {start, seam - Duration::Seconds(0.05), seam});
        expectRates(tleIntervals, nextOrbit, {seam + Duration::Nanoseconds(1.0), seam + Duration::Seconds(0.05), end});
    }

    // The TLE that is used at an instant that belongs to both depends on the previous evaluation, but the samples are
    // all from the same one
    for (const Duration& halfOverlap : {Duration::Zero(), Duration::Seconds(30.0)})
    {
        const Orbit overlappingOrbit = {
            SGP4(
                Array<Pair<TLE, Interval>> {
                    {tle, Interval::Closed(start, seam + halfOverlap)},
                    {nextTle, Interval::Closed(seam - halfOverlap, end)},
                },
                Frame::GCRF()
            ),
            earthSPtr_,
        };

        const Array<Profile> profiles = {
            Profile::AlignedAndConstrainedPointing(
                overlappingOrbit,
                std::make_shared<Profile::PointingTarget>(
                    Profile::PointingTarget::Type::GeocentricNadir, Vector3d::Z()
                ),
                velocityTargetSPtr_
            ),
            Profile::ConstantLocalOrbitalFramePointing(overlappingOrbit, Orbit::FrameType::VVLH),
        };

        for (const Profile& profile : profiles)
        {
            for (const Instant& previousInstant : {start, end})
            {
                for (const Duration& offset : {
                         -halfOverlap - Duration::Seconds(0.05),
                         -halfOverlap,
                         -halfOverlap + Duration::Seconds(0.05),
                         halfOverlap - Duration::Seconds(0.05),
                         halfOverlap,
                         halfOverlap + Duration::Seconds(0.05),
                     })
                {
                    profile.getStateAt(previousInstant);

                    // Near-circular orbit: 1.1e-3 rad/s, and less than 1e-8 rad/s^2. Reaching across the seam would be
                    // 1e-4 rad/s^2 off.
                    EXPECT_LT(profile.getAngularAccelerationAt(seam + offset).norm(), 1.5e-8);

                    profile.getStateAt(previousInstant);

                    EXPECT_NEAR(profile.getStateAt(seam + offset).getAngularVelocity().norm(), 1.13e-3, 1e-5);
                }
            }
        }
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile_AngularRates, TabulatedOrbitAndTarget)
{
    const Interval interval = Interval::Closed(instantAt(280.0), instantAt(340.0));
    const Array<Instant> grid = interval.generateGrid(Duration::Seconds(1.0));

    const Shared<const Profile::TrajectoryPointingTarget> trajectoryTargetSPtr =
        std::static_pointer_cast<const Profile::TrajectoryPointingTarget>(targetSPtr_);

    for (const Interpolator::Type& interpolationType : {
             Interpolator::Type::BarycentricRational,
             Interpolator::Type::CubicSpline,
             Interpolator::Type::QuinticSpline,
         })
    {
        const Orbit tabulatedOrbit = {TabulatedOrbitModel(orbit_.getStatesAt(grid), interpolationType), earthSPtr_};

        const Trajectory tabulatedTargetTrajectory = {
            TabulatedTrajectoryModel(trajectoryTargetSPtr->trajectory.getStatesAt(grid), interpolationType)
        };

        const Array<Profile> profiles = {
            generateTrackingProfile(tabulatedOrbit),
            Profile::AlignedAndConstrainedPointing(
                orbit_,
                std::make_shared<Profile::TrajectoryPointingTarget>(
                    Profile::TrajectoryPointingTarget::TargetPosition(tabulatedTargetTrajectory, Vector3d::Z())
                ),
                velocityTargetSPtr_
            ),
        };

        for (const Profile& profile : profiles)
        {
            for (const Instant& instant :
                 {interval.getStart(),
                  interval.getStart() + Duration::Seconds(0.05),
                  interval.getCenter(),
                  interval.getEnd() - Duration::Seconds(0.05),
                  interval.getEnd()})
            {
                // Measured maximum errors: 7.2e-9 rad/s and 1.1e-7 rad/s^2
                ExpectRates(profile, instant, calculateReferenceRatesAt(orbit_, instant), 1e-8, 1.5e-7);
            }
        }
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile_AngularRates, TabulatedPointingTarget)
{
    // Direction that rotates at a constant rate about Z, tabulated every 10 seconds
    const double rate_radps = 5e-3;
    const Vector3d w_B_GCRF_in_B_expected = {rate_radps, 0.0, 0.0};

    Array<Pair<Instant, Vector3d>> pointingProfile = Array<Pair<Instant, Vector3d>>::Empty();

    for (double time_s = 0.0; time_s <= 200.0; time_s += 10.0)
    {
        const double angle_rad = rate_radps * time_s;

        pointingProfile.add({instantAt(time_s), {std::cos(angle_rad), std::sin(angle_rad), 0.0}});
    }

    const Instant start = pointingProfile.getFirst().first;
    const Instant end = pointingProfile.getLast().first;

    const Shared<const Profile::PointingTarget> fixedTargetSPtr = std::make_shared<Profile::PointingTargetGenerator>(
        [](const State&) -> Vector3d
        {
            return Vector3d::Z();
        },
        Vector3d::X()
    );

    const auto generateTarget = [&](const Interpolator::Type& anInterpolationType)
    {
        return std::make_shared<const Profile::TabulatedPointingTarget>(
            pointingProfile, Vector3d::Z(), anInterpolationType
        );
    };

    const auto expectRates = [&](const Interpolator::Type& anInterpolationType,
                                 const double& anAngularVelocityTolerance,
                                 const double& anAngularAccelerationTolerance)
    {
        const Profile profile =
            Profile::AlignedAndConstrainedPointing(orbit_, generateTarget(anInterpolationType), fixedTargetSPtr);

        EXPECT_EQ(profile.getModel().getContinuousIntervalAt(start), Interval::Closed(start, end));

        for (const Instant& instant :
             {start, start + Duration::Seconds(0.05), instantAt(105.0), end - Duration::Seconds(0.05), end})
        {
            // +Z towards the target and +X along the rotation axis
            ExpectRates(
                profile,
                instant,
                {w_B_GCRF_in_B_expected, Vector3d::Zero()},
                anAngularVelocityTolerance,
                anAngularAccelerationTolerance
            );
        }
    };

    // Measured maximum errors: 2.1e-6 rad/s and 1.2e-6 rad/s^2, those of the linear interpolation of the direction
    expectRates(Interpolator::Type::Linear, 3e-6, 2e-6);

    // Measured maximum errors: 5.0e-8 rad/s and 2.0e-8 rad/s^2
    expectRates(Interpolator::Type::BarycentricRational, 7e-8, 3e-8);

    // Measured maximum errors: 1.1e-11 rad/s and 2.0e-13 rad/s^2
    expectRates(Interpolator::Type::QuinticSpline, 2e-11, 1e-12);

    // Beyond the table, the target behaves as its interpolator does. The samples do not reach into the table: the
    // angular velocity of a direction that is held constant is zero right after its last instant.
    {
        const Shared<const Profile::PointingTarget> linearTargetSPtr = generateTarget(Interpolator::Type::Linear);

        const Profile profile = Profile::AlignedAndConstrainedPointing(orbit_, linearTargetSPtr, fixedTargetSPtr);
        const auto orientationGenerator =
            Profile::AlignAndConstrainGenerator(earthSPtr_, linearTargetSPtr, fixedTargetSPtr);

        for (const Instant& instant :
             {start - Duration::Seconds(5.0),
              start - Duration::Nanoseconds(1.0),
              end + Duration::Nanoseconds(1.0),
              end + Duration::Seconds(0.05),
              end + Duration::Seconds(5.0)})
        {
            const State state = profile.getStateAt(instant);

            EXPECT_VECTORS_ALMOST_EQUAL(
                state.getAttitude().toVector(Quaternion::Format::XYZS),
                orientationGenerator(orbit_.getStateAt(instant)).toVector(Quaternion::Format::XYZS),
                1e-15
            );
            EXPECT_VECTORS_ALMOST_EQUAL(state.getAngularVelocity(), Vector3d::Zero(), 1e-12);
            EXPECT_VECTORS_ALMOST_EQUAL(profile.getAngularAccelerationAt(instant), Vector3d::Zero(), 1e-11);
        }
    }

    {
        const Profile profile = Profile::AlignedAndConstrainedPointing(
            orbit_, generateTarget(Interpolator::Type::BarycentricRational), fixedTargetSPtr
        );

        // Measured maximum error: 2.1e-7 rad/s
        for (const Instant& instant : {start - Duration::Seconds(5.0), end + Duration::Seconds(5.0)})
        {
            EXPECT_VECTORS_ALMOST_EQUAL(profile.getStateAt(instant).getAngularVelocity(), w_B_GCRF_in_B_expected, 3e-7);
        }
    }

    {
        const Profile profile = Profile::AlignedAndConstrainedPointing(
            orbit_, generateTarget(Interpolator::Type::QuinticSpline), fixedTargetSPtr
        );

        EXPECT_ANY_THROW(profile.getStateAt(start - Duration::Seconds(0.05)));
        EXPECT_ANY_THROW(profile.getStateAt(end + Duration::Seconds(0.05)));
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile_AngularRates, ShortIntervals)
{
    const Instant start = instantAt(300.0);

    // The step is shortened to fit in the interval, down to where rounding errors prevail

    const auto expectRates = [&](const Duration& aDuration,
                                 const double& anAngularVelocityTolerance,
                                 const double& anAngularAccelerationTolerance)
    {
        const Interval interval = Interval::Closed(start, start + aDuration);

        const Profile profile = generateTrackingProfile(generateCompositeOrbit({{keplerModelSPtr_, interval}}));

        for (const Instant& instant : {interval.getStart(), interval.getCenter(), interval.getEnd()})
        {
            ExpectRates(
                profile,
                instant,
                calculateReferenceRatesAt(orbit_, instant),
                anAngularVelocityTolerance,
                anAngularAccelerationTolerance
            );
        }
    };

    expectRates(Duration::Seconds(0.25), 1.5e-8, 2.5e-7);   // Measured: 9.2e-9 rad/s, 1.8e-7 rad/s^2
    expectRates(Duration::Seconds(0.1), 3e-8, 3e-6);        // Measured: 1.6e-8 rad/s, 6.1e-7 rad/s^2
    expectRates(Duration::Milliseconds(10.0), 1e-6, 3e-4);  // Measured: 1.8e-7 rad/s, 6.3e-5 rad/s^2
    expectRates(Duration::Milliseconds(1.0), 1e-5, 3e-2);   // Measured: 1.7e-6 rad/s, 6.1e-3 rad/s^2

    // Isolated instant: the attitude is defined, but not its derivatives
    {
        const Profile profile =
            generateTrackingProfile(generateCompositeOrbit({{keplerModelSPtr_, Interval::Closed(start, start)}}));

        const State state = profile.getStateAt(start);

        EXPECT_TRUE(state.getAttitude().isNear(
            generateTrackingProfile(orbit_).getStateAt(start).getAttitude(), Angle::Radians(1e-12)
        ));
        EXPECT_EQ(state.getAngularVelocity(), Vector3d::Zero());

        EXPECT_THROW(
            {
                try
                {
                    profile.getAngularAccelerationAt(start);
                }
                catch (const ostk::core::error::RuntimeError& anError)
                {
                    EXPECT_NE(anError.getMessage().find("Angular acceleration is not defined"), std::string::npos);
                    throw;
                }
            },
            ostk::core::error::RuntimeError
        );
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile_AngularRates, StepSize)
{
    const auto orientationGenerator = Profile::AlignAndConstrainGenerator(earthSPtr_, targetSPtr_, velocityTargetSPtr_);

    const Orbit boundedOrbit =
        generateCompositeOrbit({{keplerModelSPtr_, Interval::Closed(instantAt(200.0), instantAt(400.0))}});

    const auto generateProfiles = [&](const Duration& aStepSize) -> Array<Profile>
    {
        return {
            Profile::CustomPointing(boundedOrbit, orientationGenerator, aStepSize),
            Profile::AlignedAndConstrainedPointing(
                boundedOrbit, targetSPtr_, velocityTargetSPtr_, Angle::Zero(), aStepSize
            ),
        };
    };

    const auto calculateErrorAt = [&](const Profile& aProfile, const Instant& anInstant) -> double
    {
        return (aProfile.getStateAt(anInstant).getAngularVelocity() -
                calculateReferenceRatesAt(orbit_, anInstant).angularVelocity)
            .norm();
    };

    const Array<Profile> defaultProfiles = {
        Profile::CustomPointing(boundedOrbit, orientationGenerator),
        Profile::AlignedAndConstrainedPointing(boundedOrbit, targetSPtr_, velocityTargetSPtr_),
    };
    const Array<Profile> explicitProfiles = generateProfiles(Duration::Seconds(0.1));
    const Array<Profile> coarseProfiles = generateProfiles(Duration::Seconds(1.0));

    for (Index i = 0; i < defaultProfiles.getSize(); ++i)
    {
        for (const Instant& instant : {instantAt(200.0), instantAt(290.0), instantAt(400.0)})
        {
            EXPECT_EQ(defaultProfiles[i].getStateAt(instant), explicitProfiles[i].getStateAt(instant));
            EXPECT_EQ(
                defaultProfiles[i].getStateAt(instant).getAttitude(),
                coarseProfiles[i].getStateAt(instant).getAttitude()
            );
        }

        // Second-order central difference
        const Instant instant = instantAt(290.0);

        EXPECT_NEAR(
            calculateErrorAt(coarseProfiles[i], instant) / calculateErrorAt(defaultProfiles[i], instant), 100.0, 5.0
        );
    }

    for (const Duration& stepSize : {Duration::Zero(), Duration::Seconds(-0.1)})
    {
        EXPECT_THROW(
            Profile::CustomPointing(boundedOrbit, orientationGenerator, stepSize), ostk::core::error::RuntimeError
        );
        EXPECT_THROW(
            Profile::AlignedAndConstrainedPointing(
                boundedOrbit, targetSPtr_, velocityTargetSPtr_, Angle::Zero(), stepSize
            ),
            ostk::core::error::RuntimeError
        );
    }
}

TEST_F(OpenSpaceToolkit_Astrodynamics_Flight_Profile_AngularRates, GetAngularAccelerationAt)
{
    const Interval interval = Interval::Closed(instantAt(200.0), instantAt(400.0));

    const Array<Instant> instants = {
        interval.getStart(),
        interval.getStart() + Duration::Seconds(0.05),
        interval.getCenter(),
        interval.getEnd() - Duration::Seconds(0.05),
        interval.getEnd(),
    };

    // Inertial pointing
    {
        const Profile profile = Profile::ConstantInertialPointing(
            generateCompositeOrbit({{keplerModelSPtr_, interval}}),
            Quaternion::RotationVector(RotationVector::Z(Angle::Degrees(45.0)))
        );

        for (const Instant& instant : instants)
        {
            EXPECT_EQ(profile.getAngularAccelerationAt(instant), Vector3d::Zero());
        }
    }

    // Local orbital frame pointing on an eccentric orbit: the body frame rotates about the opposite of the orbital
    // momentum, at the rate of the true anomaly h / r^2, whose derivative is -2 h v_r / r^3
    {
        const Shared<const Kepler> eccentricKeplerModelSPtr =
            GenerateKeplerModel(epoch_, Angle::Degrees(40.0), Length::Kilometers(9500.0), 0.3);

        // The body frame of the profile references the orbits
        const Orbit eccentricOrbit = {*eccentricKeplerModelSPtr, earthSPtr_};
        const Orbit boundedEccentricOrbit = generateCompositeOrbit({{eccentricKeplerModelSPtr, interval}});

        for (const Orbit* orbitPtr : {&eccentricOrbit, &boundedEccentricOrbit})
        {
            const Profile profile = Profile::ConstantLocalOrbitalFramePointing(*orbitPtr, Orbit::FrameType::VVLH);

            for (const Instant& instant : instants)
            {
                const State state = eccentricOrbit.getStateAt(instant);

                const Vector3d position = state.getPosition().getCoordinates();
                const Vector3d velocity = state.getVelocity().getCoordinates();

                const double angularAcceleration =
                    -2.0 * position.cross(velocity).norm() * position.dot(velocity) / std::pow(position.norm(), 4);

                EXPECT_LT(angularAcceleration, -4e-7);

                // Measured maximum error: 1.2e-9 rad/s^2
                EXPECT_VECTORS_ALMOST_EQUAL(
                    profile.getAngularAccelerationAt(instant), Vector3d(0.0, -angularAcceleration, 0.0), 2e-9
                );
            }
        }
    }

    // Tabulated profile, spinning up at a constant rate
    {
        const Vector3d angularAcceleration = {0.0, 0.0, 1e-4};

        Array<State> states = Array<State>::Empty();

        for (const Instant& instant : interval.generateGrid(Duration::Seconds(10.0)))
        {
            const State orbitState = orbit_.getStateAt(instant);
            const double time_s = (instant - interval.getStart()).inSeconds();

            states.add(State(
                instant,
                orbitState.getPosition(),
                orbitState.getVelocity(),
                Quaternion::RotationVector(
                    RotationVector::Z(Angle::Radians(angularAcceleration.z() * time_s * time_s / 2.0))
                ),
                angularAcceleration * time_s,
                Frame::GCRF()
            ));
        }

        for (const Interpolator::Type& interpolationType :
             {Interpolator::Type::Linear, Interpolator::Type::BarycentricRational})
        {
            const Profile profile = {Tabulated(states, interpolationType)};

            for (const Instant& instant : instants)
            {
                EXPECT_VECTORS_ALMOST_EQUAL(profile.getAngularAccelerationAt(instant), angularAcceleration, 1e-12);
            }

            EXPECT_THROW(
                profile.getAngularAccelerationAt(interval.getEnd() + Duration::Seconds(1.0)),
                ostk::core::error::RuntimeError
            );
        }
    }

    // Errors raised by the orientation generator are propagated
    {
        const Profile profile = Profile::CustomPointing(
            orbit_,
            [failureInstant = interval.getCenter()](const State& aState) -> Quaternion
            {
                if (aState.getInstant() > failureInstant)
                {
                    throw ostk::core::error::runtime::Wrong("Instant");
                }

                return Quaternion::Unit();
            }
        );

        // The samples of the angular velocities lie two steps away
        EXPECT_NO_THROW(profile.getAngularAccelerationAt(interval.getCenter() - Duration::Seconds(0.2)));
        EXPECT_THROW(
            profile.getAngularAccelerationAt(interval.getCenter() - Duration::Seconds(0.15)),
            ostk::core::error::runtime::Wrong
        );
    }
}

class OpenSpaceToolkit_Astrodynamics_Flight_Profile_Parametrized_SimplePointingTargetTypes
    : public ::testing::TestWithParam<
          std::tuple<Vector3d, Vector3d, Profile::PointingTarget::Type, Profile::PointingTarget::Type>>
{
   protected:
    const Instant epoch_ = Instant::J2000();

    const Shared<Earth> earthSPtr_ = std::make_shared<Earth>(Earth::Default());

    const Orbit orbit_ = Orbit::SunSynchronous(epoch_, Length::Kilometers(500.0), Time(6, 0, 0), earthSPtr_);

    const State state_ = orbit_.getStateAt(epoch_);

    const std::function<Vector3d(const Profile::PointingTarget::Type&, const State&)> getExpectedDirectionVector_ =
        [this](const Profile::PointingTarget::Type& aTargetType, const State& aState) -> Vector3d
    {
        switch (aTargetType)
        {
            case Profile::PointingTarget::Type::GeocentricNadir:
                return -aState.getPosition().getCoordinates().normalized();
                break;

            case Profile::PointingTarget::Type::GeodeticNadir:
            {
                const LLA lla = LLA::Cartesian(
                    aState.inFrame(Frame::ITRF()).getPosition().getCoordinates(),
                    earthSPtr_->getEquatorialRadius(),
                    earthSPtr_->getFlattening()
                );
                const LLA llaOnSurface = LLA(lla.getLatitude(), lla.getLongitude(), Length::Meters(0.0));
                Vector3d positionOnSurface =
                    Position::Meters(
                        llaOnSurface.toCartesian(earthSPtr_->getEquatorialRadius(), earthSPtr_->getFlattening()),
                        Frame::ITRF()
                    )
                        .inFrame(Frame::GCRF(), aState.getInstant())
                        .getCoordinates();
                return (positionOnSurface - aState.getPosition().getCoordinates()).normalized();
            }
            break;

            case Profile::PointingTarget::Type::VelocityECI:
                return aState.getVelocity().getCoordinates().normalized();
                break;

            case Profile::PointingTarget::Type::Sun:
            {
                const Sun sun = Sun::Default();
                return (sun.getPositionIn(Frame::GCRF(), aState.getInstant()).getCoordinates() -
                        aState.getPosition().getCoordinates())
                    .normalized();
            }
            break;

            case Profile::PointingTarget::Type::Moon:
            {
                const Moon moon = Moon::Default();
                return (moon.getPositionIn(Frame::GCRF(), aState.getInstant()).getCoordinates() -
                        aState.getPosition().getCoordinates())
                    .normalized();
            }
            break;

            default:
                return Vector3d::Zero();
                break;
        }
    };
};

TEST_P(OpenSpaceToolkit_Astrodynamics_Flight_Profile_Parametrized_SimplePointingTargetTypes, AlignAndConstrainGenerator)
{
    const Shared<Earth> earthSPtr = std::make_shared<Earth>(Earth::Default());

    const auto& [alignmentDirection, clockingDirection, alignmentTargetType, clockingTargetType] = GetParam();

    const Shared<const Profile::PointingTarget> alignmentPointingTargetSPtr =
        std::make_shared<Profile::PointingTarget>(alignmentTargetType, alignmentDirection);

    const Shared<const Profile::PointingTarget> clockingPointingTargetSPtr =
        std::make_shared<Profile::PointingTarget>(clockingTargetType, clockingDirection);

    // check failure conditions

    if (alignmentDirection == clockingDirection)
    {
        EXPECT_THROW(
            Profile::AlignAndConstrainGenerator(earthSPtr, alignmentPointingTargetSPtr, clockingPointingTargetSPtr),
            ostk::core::error::RuntimeError
        );
        return;
    }

    if (alignmentTargetType == clockingTargetType)
    {
        EXPECT_THROW(
            Profile::AlignAndConstrainGenerator(earthSPtr, alignmentPointingTargetSPtr, clockingPointingTargetSPtr),
            ostk::core::error::RuntimeError
        );
        return;
    }

    if (((alignmentTargetType == Profile::PointingTarget::Type::GeocentricNadir) &&
         (clockingTargetType == Profile::PointingTarget::Type::GeodeticNadir)) ||
        ((clockingTargetType == Profile::PointingTarget::Type::GeocentricNadir) &&
         (alignmentTargetType == Profile::PointingTarget::Type::GeodeticNadir)))
    {
        EXPECT_THROW(
            Profile::AlignAndConstrainGenerator(earthSPtr, alignmentPointingTargetSPtr, clockingPointingTargetSPtr),
            ostk::core::error::RuntimeError
        );
        return;
    }

    const std::function<Quaternion(const State&)> orientation =
        Profile::AlignAndConstrainGenerator(earthSPtr, alignmentPointingTargetSPtr, clockingPointingTargetSPtr);

    const Quaternion q_B_GCRF = orientation(state_);

    // check alignment direction

    const Vector3d estimatedAlignmentDirection = (q_B_GCRF.toConjugate() * alignmentDirection);

    const Vector3d expectedAlignmentDirection = getExpectedDirectionVector_(alignmentTargetType, state_);

    EXPECT_VECTORS_ALMOST_EQUAL(expectedAlignmentDirection, estimatedAlignmentDirection, 1e-12);

    // check clocking direction

    const Vector3d estimatedClockingDirection = (q_B_GCRF.toConjugate() * clockingDirection);

    const Vector3d expectedClockingDirection = getExpectedDirectionVector_(clockingTargetType, state_);

    // TBI: These tests can be improved in the future
    if (alignmentTargetType == Profile::PointingTarget::Type::VelocityECI &&
        clockingTargetType == Profile::PointingTarget::Type::Sun)
    {
        EXPECT_LT(Angle::Between(expectedClockingDirection, estimatedClockingDirection).inDegrees(), 16.0);
    }
    else if (clockingTargetType == Profile::PointingTarget::Type::Sun)
    {
        EXPECT_LT(Angle::Between(expectedClockingDirection, estimatedClockingDirection).inDegrees(), 1.0);
    }
    else
    {
        EXPECT_LT(Angle::Between(expectedClockingDirection, estimatedClockingDirection).inDegrees(), 1e-3);
    }
}

INSTANTIATE_TEST_SUITE_P(
    OpenSpaceToolkit_Astrodynamics_Flight_Profile_Parametrized_SimplePointingTargetTypes_Values,
    OpenSpaceToolkit_Astrodynamics_Flight_Profile_Parametrized_SimplePointingTargetTypes,
    ::testing::Combine(
        // alignmentDirection
        ::testing::Values(Vector3d::X()),
        // clockingDirection
        ::testing::Values(Vector3d::Y()),
        // alignmentTargetType
        ::testing::Values(
            Profile::PointingTarget::Type::GeocentricNadir,
            Profile::PointingTarget::Type::GeodeticNadir,
            Profile::PointingTarget::Type::VelocityECI
        ),
        // clockingTargetType
        ::testing::Values(
            Profile::PointingTarget::Type::GeocentricNadir,
            Profile::PointingTarget::Type::GeodeticNadir,
            Profile::PointingTarget::Type::VelocityECI,
            Profile::PointingTarget::Type::Sun
        )
    ),
    [](const ::testing::TestParamInfo<
        std::tuple<Vector3d, Vector3d, Profile::PointingTarget::Type, Profile::PointingTarget::Type>>& paramInfo)
    {
        // For Vector3d, print as string; for enums, print as int
        const auto& alignmentDirection = std::get<0>(paramInfo.param);
        const auto& clockingDirection = std::get<1>(paramInfo.param);
        const auto& alignmentTargetType = std::get<2>(paramInfo.param);
        const auto& clockingTargetType = std::get<3>(paramInfo.param);

        auto vecToStr = [](const Vector3d& v)
        {
            std::ostringstream oss;
            oss << (v.x() < 0 ? "m" : "") << std::abs(v.x()) << (v.y() < 0 ? "m" : "") << std::abs(v.y())
                << (v.z() < 0 ? "m" : "") << std::abs(v.z());
            return oss.str();
        };

        // Patch: GTest requires test name to match: ^[A-Za-z_][A-Za-z0-9_]*$
        // So, make a string that only uses alphanumerics and '_'
        return "Align_" + vecToStr(alignmentDirection) + "_Clock_" + vecToStr(clockingDirection) + "_AlignTarget" +
               std::to_string(static_cast<int>(alignmentTargetType)) + "_ClockTarget" +
               std::to_string(static_cast<int>(clockingTargetType));
    }
);

class OpenSpaceToolkit_Astrodynamics_Flight_Profile_Parametrized_TrajectoryTargetTypes
    : public ::testing::TestWithParam<std::tuple<Angle, Angle, Vector3d, Vector3d, Vector3d>>
{
   protected:
    const Instant instant_ = Instant::J2000();
    const Shared<const Earth> earthSPtr_ = std::make_shared<Earth>(Earth::WGS84());

    // Simple perfectly polar keplerian orbit with epoch at the ascending node
    const Length semiMajorAxis_ = Length::Kilometers(7000.0);
    const double eccentricity_ = 0.0;
    const Angle raan_ = Angle::Degrees(0.0);
    const Angle aop_ = Angle::Degrees(0.0);
};

TEST_P(OpenSpaceToolkit_Astrodynamics_Flight_Profile_Parametrized_TrajectoryTargetTypes, AlignAndConstrainGenerator)
{
    const auto& [inclination, trueAnomaly, expectedTargetPositionDirection, expectedTargetVelocityDirection, expectedTargetSlidingGroundVelocityDirection] =
        GetParam();

    const COE coe = {semiMajorAxis_, eccentricity_, inclination, raan_, aop_, trueAnomaly};
    const Kepler keplerianModel = {coe, instant_, *earthSPtr_, Kepler::PerturbationType::None};
    const Orbit orbit = {keplerianModel, earthSPtr_};
    const State state = orbit.getStateAt(instant_);
    const Trajectory targetTrajectory = Trajectory(Nadir(orbit));

    const Shared<const Profile::TrajectoryPointingTarget> targetPositionSPtr =
        std::make_shared<const Profile::TrajectoryPointingTarget>(
            Profile::TrajectoryPointingTarget::TargetPosition(targetTrajectory, Vector3d::X())
        );

    const Shared<const Profile::TrajectoryPointingTarget> targetVelocitySPtr =
        std::make_shared<const Profile::TrajectoryPointingTarget>(
            Profile::TrajectoryPointingTarget::TargetVelocity(targetTrajectory, Vector3d::X())
        );
    const Shared<const Profile::TrajectoryPointingTarget> targetSlidingGroundVelocitySPtr =
        std::make_shared<const Profile::TrajectoryPointingTarget>(
            Profile::TrajectoryPointingTarget::TargetSlidingGroundVelocity(targetTrajectory, Vector3d::X())
        );

    const Shared<const Profile::PointingTarget> clockingPointingTargetSPtr =
        std::make_shared<Profile::PointingTarget>(Profile::PointingTarget::Type::VelocityECI, Vector3d::Y());

    const std::function<Quaternion(const State&)> orientationTargetPositionAlignement =
        Profile::AlignAndConstrainGenerator(earthSPtr_, targetPositionSPtr, clockingPointingTargetSPtr);
    const std::function<Quaternion(const State&)> orientationTargetVelocityAlignement =
        Profile::AlignAndConstrainGenerator(earthSPtr_, targetVelocitySPtr, clockingPointingTargetSPtr);
    const std::function<Quaternion(const State&)> orientationTargetSlidingGroundVelocityAlignement =
        Profile::AlignAndConstrainGenerator(earthSPtr_, targetSlidingGroundVelocitySPtr, clockingPointingTargetSPtr);

    const Vector3d targetPositionDirection =
        orientationTargetPositionAlignement(state).toInverse() * Vector3d(1.0, 0.0, 0.0);
    const Vector3d targetVelocityDirection =
        orientationTargetVelocityAlignement(state).toInverse() * Vector3d(1.0, 0.0, 0.0);
    const Vector3d targetSlidingGroundVelocityDirection =
        orientationTargetSlidingGroundVelocityAlignement(state).toInverse() * Vector3d(1.0, 0.0, 0.0);

    EXPECT_VECTORS_ALMOST_EQUAL(targetPositionDirection, expectedTargetPositionDirection, 1e-3);
    EXPECT_VECTORS_ALMOST_EQUAL(targetVelocityDirection, expectedTargetVelocityDirection, 1e-3);
    EXPECT_VECTORS_ALMOST_EQUAL(
        targetSlidingGroundVelocityDirection, expectedTargetSlidingGroundVelocityDirection, 1e-3
    );
}

INSTANTIATE_TEST_SUITE_P(
    OpenSpaceToolkit_Astrodynamics_Flight_Profile_Parametrized_TrajectoryTargetTypes_Values,
    OpenSpaceToolkit_Astrodynamics_Flight_Profile_Parametrized_TrajectoryTargetTypes,
    ::testing::Values(
        // Ascending node
        std::make_tuple(
            Angle::Degrees(90.0),       // Inclination
            Angle::Degrees(0.0),        // TrueAnomaly
            Vector3d {-1.0, 0.0, 0.0},  // ExpectedTargetPositionDirection
            Vector3d {0.0, 0.0, 1.0},   // ExpectedTargetVelocityDirection
            Vector3d {0.0, -0.0675, 0.9977}
            // ExpectedTargetSlidingGroundVelocityDirection - pointing westwards to compensate for Earth rotation
        ),
        // North point
        std::make_tuple(
            Angle::Degrees(90.0),       // Inclination
            Angle::Degrees(90.0),       // TrueAnomaly
            Vector3d {0.0, 0.0, -1.0},  // ExpectedTargetPositionDirection
            Vector3d {-1.0, 0.0, 0.0},  // ExpectedTargetVelocityDirection
            Vector3d {-1.0, 0.0, 0.0}
            // ExpectedTargetSlidingGroundVelocityDirection - same as velocity direction because no rotation at pole
        ),
        // Descending node
        std::make_tuple(
            Angle::Degrees(90.0),       // Inclination
            Angle::Degrees(180.0),      // TrueAnomaly
            Vector3d {1.0, 0.0, 0.0},   // ExpectedTargetPositionDirection
            Vector3d {0.0, 0.0, -1.0},  // ExpectedTargetVelocityDirection
            Vector3d {0.0, 0.0675, -0.9977}
            // ExpectedTargetSlidingGroundVelocityDirection - pointing westwards to compensate for Earth rotation
        ),
        // South point
        std::make_tuple(
            Angle::Degrees(90.0),      // Inclination
            Angle::Degrees(270.0),     // TrueAnomaly
            Vector3d {0.0, 0.0, 1.0},  // ExpectedTargetPositionDirection
            Vector3d {1.0, 0.0, 0.0},  // ExpectedTargetVelocityDirection
            Vector3d {1.0, 0.0, 0.0}
            // ExpectedTargetSlidingGroundVelocityDirection - same as velocity direction because no rotation at pole
        )
    )
);
