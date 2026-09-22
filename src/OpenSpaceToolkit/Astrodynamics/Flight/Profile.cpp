/// Apache License 2.0

#include <cmath>
#include <optional>

#include <OpenSpaceToolkit/Physics/Coordinate/Frame/Manager.hpp>
#include <OpenSpaceToolkit/Physics/Coordinate/Spherical/LLA.hpp>
#include <OpenSpaceToolkit/Physics/Coordinate/Transform.hpp>
#include <OpenSpaceToolkit/Physics/Environment/Gravitational/Earth.hpp>
#include <OpenSpaceToolkit/Physics/Environment/Object/Celestial/Earth.hpp>
#include <OpenSpaceToolkit/Physics/Environment/Object/Celestial/Moon.hpp>
#include <OpenSpaceToolkit/Physics/Environment/Object/Celestial/Sun.hpp>

#include <OpenSpaceToolkit/Astrodynamics/Flight/Profile.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Flight/Profile/Model/Transform.hpp>

namespace ostk
{
namespace astrodynamics
{
namespace flight
{

using ostk::physics::environment::object::celestial::Earth;
using ostk::physics::environment::object::celestial::Moon;
using ostk::physics::environment::object::celestial::Sun;
using EarthGravitationalModel = ostk::physics::environment::gravitational::Earth;
using ostk::physics::coordinate::frame::Manager;
using ostk::physics::coordinate::Position;
using ostk::physics::coordinate::spherical::LLA;
using ostk::physics::coordinate::Transform;
using ostk::physics::coordinate::Velocity;
using DynamicProvider = ostk::physics::coordinate::frame::provider::Dynamic;

using TransformModel = ostk::astrodynamics::flight::profile::model::Transform;

static const Shared<const Frame> DEFAULT_PROFILE_FRAME = Frame::GCRF();

/// Time step used to compute the angular velocity of custom pointing profiles by finite difference of the orientation.
static const Duration ANGULAR_VELOCITY_FINITE_DIFFERENCE_STEP = Duration::Seconds(0.1);

Profile::PointingTarget::PointingTarget(const Type& aType, const Vector3d& aDirectionInBodyFrame)
    : type(aType),
      directionInBodyFrame(aDirectionInBodyFrame)
{
    if (std::abs(aDirectionInBodyFrame.norm() - 1.0) > 1e-15)
    {
        throw ostk::core::error::RuntimeError("Direction is not a unit vector.");
    }
}

Profile::TrajectoryPointingTarget Profile::TrajectoryPointingTarget::TargetPosition(
    const ostk::astrodynamics::Trajectory& aTrajectory, const Vector3d& aDirectionInBodyFrame
)
{
    return TrajectoryPointingTarget(PointingTarget::Type::TrajectoryPosition, aTrajectory, aDirectionInBodyFrame);
}

Profile::TrajectoryPointingTarget Profile::TrajectoryPointingTarget::TargetVelocity(
    const ostk::astrodynamics::Trajectory& aTrajectory, const Vector3d& aDirectionInBodyFrame
)
{
    return TrajectoryPointingTarget(PointingTarget::Type::TrajectoryVelocity, aTrajectory, aDirectionInBodyFrame);
}

Profile::TrajectoryPointingTarget Profile::TrajectoryPointingTarget::TargetSlidingGroundVelocity(
    const ostk::astrodynamics::Trajectory& aTrajectory, const Vector3d& aDirectionInBodyFrame
)
{
    return TrajectoryPointingTarget(
        PointingTarget::Type::TrajectorySlidingGroundVelocity, aTrajectory, aDirectionInBodyFrame
    );
}

Profile::TrajectoryPointingTarget::TrajectoryPointingTarget(
    const Type& aType, const ostk::astrodynamics::Trajectory& aTrajectory, const Vector3d& aDirectionInBodyFrame
)
    : PointingTarget(aType, aDirectionInBodyFrame),
      trajectory(aTrajectory)
{
    if (aType != PointingTarget::Type::TrajectoryPosition && aType != PointingTarget::Type::TrajectoryVelocity &&
        aType != PointingTarget::Type::TrajectorySlidingGroundVelocity)
    {
        throw ostk::core::error::runtime::Wrong("Target type");
    }
}

Profile::TabulatedPointingTarget::TabulatedPointingTarget(
    const Array<Pair<Instant, Vector3d>>& aPointingProfileInECI,
    const Vector3d& aDirectionInBodyFrame,
    const Interpolator::Type& anInterpolationType
)
    : PointingTarget(PointingTarget::Type::Tabulated, aDirectionInBodyFrame),
      pointingProfileInECI(aPointingProfileInECI)
{
    if (pointingProfileInECI.isEmpty())
    {
        throw ostk::core::error::runtime::Undefined("Pointing Profile");
    }

    VectorXd timestamps(aPointingProfileInECI.getSize());
    MatrixXd coordinates(aPointingProfileInECI.getSize(), 3);

    for (Index i = 0; i < aPointingProfileInECI.getSize(); ++i)
    {
        timestamps(i) = (aPointingProfileInECI[i].first - aPointingProfileInECI.getFirst().first).inSeconds();

        coordinates.row(i) = aPointingProfileInECI[i].second;
    }

    interpolators_.reserve(coordinates.cols());

    for (Index i = 0; i < Size(coordinates.cols()); ++i)
    {
        interpolators_.add(Interpolator::GenerateInterpolator(anInterpolationType, timestamps, coordinates.col(i)));
    }
}

Vector3d Profile::TabulatedPointingTarget::interpolatePointingVectorAt(const Instant& anInstant) const
{
    Vector3d interpolatedCoordinates = Vector3d::Zero();

    const double duration = (anInstant - pointingProfileInECI.getFirst().first).inSeconds();

    for (Index i = 0; i < interpolators_.getSize(); ++i)
    {
        interpolatedCoordinates(i) = interpolators_[i]->evaluate(duration);
    }

    return interpolatedCoordinates;
}

Profile::PointingTargetGenerator::PointingTargetGenerator(
    std::function<Vector3d(const State&)> aPointingProfileGeneratorInECI, const Vector3d& aDirectionInBodyFrame
)
    : PointingTarget(PointingTarget::Type::Generator, aDirectionInBodyFrame),
      pointingProfileGeneratorInECI(aPointingProfileGeneratorInECI)
{
}

Profile::Profile(const Model& aModel)
    : modelUPtr_(aModel.clone())
{
}

Profile::Profile(const Profile& aProfile)
    : modelUPtr_(aProfile.modelUPtr_->clone())
{
}

Profile& Profile::operator=(const Profile& aProfile)
{
    if (this != &aProfile)
    {
        this->modelUPtr_ = Unique<Model>(aProfile.modelUPtr_->clone());
    }

    return *this;
}

std::ostream& operator<<(std::ostream& anOutputStream, const Profile& aProfile)
{
    aProfile.print(anOutputStream, true);

    return anOutputStream;
}

const Model& Profile::getModel() const
{
    return *modelUPtr_;
}

State Profile::getStateAt(const Instant& anInstant) const
{
    return this->modelUPtr_->calculateStateAt(anInstant);
}

Array<State> Profile::getStatesAt(const Array<Instant>& anInstantArray) const
{
    return this->modelUPtr_->calculateStatesAt(anInstantArray);
}

Axes Profile::getAxesAt(const Instant& anInstant) const
{
    return modelUPtr_->getAxesAt(anInstant);
}

Shared<const Frame> Profile::constructBodyFrame(const String& aFrameName, const bool& overwrite) const
{
    if (Manager::Get().hasFrameWithName(aFrameName))
    {
        if (overwrite)
        {
            Manager::Get().removeFrameWithName(aFrameName);
        }
        else
        {
            throw ostk::core::error::RuntimeError("A frame with the same name already exists.");
        }
    }

    return modelUPtr_->constructBodyFrame(aFrameName);
}

void Profile::print(std::ostream& anOutputStream, bool displayDecorator) const
{
    displayDecorator ? ostk::core::utils::Print::Header(anOutputStream, "Flight Profile") : void();

    this->modelUPtr_->print(anOutputStream, false);

    displayDecorator ? ostk::core::utils::Print::Footer(anOutputStream) : void();
}

Profile Profile::ConstantInertialPointing(const Trajectory& aTrajectory, const Quaternion& aQuaternion)
{
    return {TransformModel::InertialPointing(aTrajectory, aQuaternion)};
}

Profile Profile::ConstantLocalOrbitalFramePointing(
    const trajectory::Orbit& anOrbit, const trajectory::Orbit::FrameType& anOrbitalFrameType
)
{
    return {TransformModel::LocalOrbitalFramePointing(anOrbit, anOrbitalFrameType)};
}

Profile Profile::AlignedAndConstrainedPointing(
    const trajectory::Orbit& anOrbit,
    const Shared<const PointingTarget>& anAlignmentPointingTargetSPtr,
    const Shared<const PointingTarget>& aClockingPointingTargetSPtr,
    const Angle& anAngularClockingOffset
)
{
    const auto orientationGenerator = Profile::AlignAndConstrainGenerator(
        anOrbit.getCelestialObject(),
        anAlignmentPointingTargetSPtr,
        aClockingPointingTargetSPtr,
        anAngularClockingOffset
    );

    return Profile::CustomPointing(anOrbit, orientationGenerator);
}

Profile Profile::CustomPointing(
    const trajectory::Orbit& anOrbit, const std::function<Quaternion(const State&)>& anOrientationGenerator
)
{
    // Copy the orbit and orientation generator to avoid dangling references.
    auto dynamicProviderGenerator = [anOrbit, anOrientationGenerator](const Instant& anInstant) -> Transform
    {
        const auto orientationAt = [&anOrbit, &anOrientationGenerator](const Instant& anEvaluationInstant) -> Quaternion
        {
            return anOrientationGenerator(anOrbit.getStateAt(anEvaluationInstant).inFrame(DEFAULT_PROFILE_FRAME));
        };

        // The orbit or the orientation generator may only be defined over a bounded time range (e.g. tabulated orbit
        // or tabulated target trajectory): a failing evaluation marks a boundary of that range.
        const auto tryOrientationAt = [&orientationAt](const Instant& anEvaluationInstant) -> std::optional<Quaternion>
        {
            try
            {
                return orientationAt(anEvaluationInstant);
            }
            catch (const std::exception&)
            {
                return std::nullopt;
            }
        };

        const Duration& step = ANGULAR_VELOCITY_FINITE_DIFFERENCE_STEP;

        const std::optional<Quaternion> q_B_GCRF_previous = tryOrientationAt(anInstant - step);

        const State state = anOrbit.getStateAt(anInstant).inFrame(DEFAULT_PROFILE_FRAME);
        const Quaternion q_B_GCRF = anOrientationGenerator(state);

        const std::optional<Quaternion> q_B_GCRF_next = tryOrientationAt(anInstant + step);

        const Vector3d w_B_GCRF_in_B = [&]() -> Vector3d
        {
            if (q_B_GCRF_previous.has_value() && q_B_GCRF_next.has_value())
            {
                // Central difference
                return Profile::ComputeAngularVelocity(*q_B_GCRF_previous, *q_B_GCRF_next, step * 2.0);
            }

            if (q_B_GCRF_next.has_value())
            {
                // Forward difference (start of the time range)
                return Profile::ComputeAngularVelocity(q_B_GCRF, *q_B_GCRF_next, step);
            }

            if (q_B_GCRF_previous.has_value())
            {
                // Backward difference (end of the time range)
                return Profile::ComputeAngularVelocity(*q_B_GCRF_previous, q_B_GCRF, step);
            }

            throw ostk::core::error::RuntimeError(
                "Cannot compute the angular velocity at [{}]: the orientation is undefined at both [{}] and [{}].",
                anInstant.toString(),
                (anInstant - step).toString(),
                (anInstant + step).toString()
            );
        }();

        const Position position = state.getPosition();
        const Velocity velocity = state.getVelocity();

        return Transform::Active(
            anInstant, -position.getCoordinates(), -velocity.getCoordinates(), q_B_GCRF, w_B_GCRF_in_B
        );
    };

    return Profile(TransformModel(DynamicProvider(dynamicProviderGenerator), DEFAULT_PROFILE_FRAME));
}

std::function<Quaternion(const State&)> Profile::AlignAndConstrainGenerator(
    const Shared<const Celestial>& aCelestialSPtr,
    const Shared<const PointingTarget>& anAlignmentPointingTargetSPtr,
    const Shared<const PointingTarget>& aClockingPointingTargetSPtr,
    const Angle& anAngularClockingOffset
)
{
    if ((anAlignmentPointingTargetSPtr->type == aClockingPointingTargetSPtr->type) &&
        (anAlignmentPointingTargetSPtr->type != PointingTarget::Type::TrajectoryPosition) &&
        (anAlignmentPointingTargetSPtr->type != PointingTarget::Type::TrajectoryVelocity))
    {
        throw ostk::core::error::RuntimeError("Alignment and clocking target cannot be the same.");
    }

    {
        const Vector3d& bodyFrameAlignment = anAlignmentPointingTargetSPtr->directionInBodyFrame;
        const Vector3d& bodyFrameClocking = aClockingPointingTargetSPtr->directionInBodyFrame;
        const double cosTheta = bodyFrameAlignment.normalized().dot(bodyFrameClocking.normalized());
        if (std::abs(cosTheta) >= 1.0 - 1e-15)
        {
            throw ostk::core::error::RuntimeError("Alignment and clocking direction cannot be colinear.");
        }
    }

    if (std::set<PointingTarget::Type>({anAlignmentPointingTargetSPtr->type, aClockingPointingTargetSPtr->type}) ==
        std::set<PointingTarget::Type>({
            PointingTarget::Type::GeocentricNadir,
            PointingTarget::Type::GeodeticNadir,
        }))
    {
        throw ostk::core::error::RuntimeError(
            "Alignment and clocking target cannot be both geocentric nadir and geodetic nadir."
        );
    }

    const Shared<const Frame> celestialFrameSPtr = aCelestialSPtr->getFrame();

    const auto targetVectorGenerator = [aCelestialSPtr,
                                        celestialFrameSPtr](const Shared<const PointingTarget>& aPointingTargetSPtr
                                       ) -> std::function<Vector3d(const State&)>
    {
        switch (aPointingTargetSPtr->type)
        {
            case PointingTarget::Type::GeocentricNadir:
                return Profile::ComputeGeocentricNadirDirectionVector;
            case PointingTarget::Type::GeodeticNadir:
                return [aCelestialSPtr](const State& aState) -> Vector3d
                {
                    return Profile::ComputeGeodeticNadirDirectionVector(aState, aCelestialSPtr);
                };
            case PointingTarget::Type::VelocityECI:
                return Profile::ComputeVelocityDirectionVector_ECI;
            case PointingTarget::Type::VelocityECEF:
                return [celestialFrameSPtr](const State& aState) -> Vector3d
                {
                    return Profile::ComputeVelocityDirectionVector_ECEF(aState, celestialFrameSPtr);
                };
            case PointingTarget::Type::OrbitalMomentum:
                return Profile::ComputeOrbitalMomentumDirectionVector;
            case PointingTarget::Type::Sun:
                return [](const State& aState)
                {
                    return Profile::ComputeCelestialDirectionVector(aState, Sun::Default());
                };
            case PointingTarget::Type::Moon:
                return [](const State& aState)
                {
                    return Profile::ComputeCelestialDirectionVector(aState, Moon::Default());
                };
            case PointingTarget::Type::TrajectoryPosition:
            {
                const Shared<const TrajectoryPointingTarget> trajectoryPointingTargetSPtr =
                    std::static_pointer_cast<const TrajectoryPointingTarget>(aPointingTargetSPtr);
                return [trajectoryPointingTargetSPtr](const State& aState) -> Vector3d
                {
                    return Profile::ComputeTargetDirectionVector(aState, trajectoryPointingTargetSPtr->trajectory);
                };
            }
            case PointingTarget::Type::TrajectoryVelocity:
            {
                const Shared<const TrajectoryPointingTarget> trajectoryPointingTargetSPtr =
                    std::static_pointer_cast<const TrajectoryPointingTarget>(aPointingTargetSPtr);
                return [trajectoryPointingTargetSPtr](const State& aState) -> Vector3d
                {
                    return Profile::ComputeTargetVelocityVector(aState, trajectoryPointingTargetSPtr->trajectory);
                };
            }
            case PointingTarget::Type::TrajectorySlidingGroundVelocity:
            {
                const Shared<const TrajectoryPointingTarget> trajectoryPointingTargetSPtr =
                    std::static_pointer_cast<const TrajectoryPointingTarget>(aPointingTargetSPtr);
                return [trajectoryPointingTargetSPtr, celestialFrameSPtr](const State& aState) -> Vector3d
                {
                    return Profile::ComputeTargetSlidingGroundVelocityVector(
                        aState, trajectoryPointingTargetSPtr->trajectory, celestialFrameSPtr
                    );
                };
            }
            case PointingTarget::Type::Tabulated:
            {
                const Shared<const TabulatedPointingTarget> tabulatedPointingTargetSPtr =
                    std::static_pointer_cast<const TabulatedPointingTarget>(aPointingTargetSPtr);
                return [tabulatedPointingTargetSPtr](const State& aState) -> Vector3d
                {
                    return tabulatedPointingTargetSPtr->interpolatePointingVectorAt(aState.getInstant());
                };
            }
            case PointingTarget::Type::Generator:
            {
                const Shared<const PointingTargetGenerator> pointingTargetGeneratorSPtr =
                    std::static_pointer_cast<const PointingTargetGenerator>(aPointingTargetSPtr);
                return [pointingTargetGeneratorSPtr](const State& aState) -> Vector3d
                {
                    return pointingTargetGeneratorSPtr->pointingProfileGeneratorInECI(aState);
                };
            }
            default:
                throw ostk::core::error::RuntimeError("Invalid alignment target type.");
        }
    };

    const Vector3d bodyFrameAlignment = anAlignmentPointingTargetSPtr->directionInBodyFrame;
    const Vector3d bodyFrameClocking =
        Profile::ComputeClockingVector(bodyFrameAlignment, aClockingPointingTargetSPtr->directionInBodyFrame);
    const auto inertialFrameAlignmentGenerator = targetVectorGenerator(anAlignmentPointingTargetSPtr);
    const auto inertialFrameClockingGenerator = targetVectorGenerator(aClockingPointingTargetSPtr);

    return [anAngularClockingOffset,
            inertialFrameAlignmentGenerator,
            inertialFrameClockingGenerator,
            bodyFrameAlignment,
            bodyFrameClocking](const State& aState) -> Quaternion
    {
        const Vector3d inertialFrameAlignment = inertialFrameAlignmentGenerator(aState);
        const Vector3d inertialFrameClocking =
            Profile::ComputeClockingVector(inertialFrameAlignment, inertialFrameClockingGenerator(aState));

        // Apply angular offset rotation around the alignment axis to the clocking target using Rodrigues' formula
        const double thetaOffsetRad = anAngularClockingOffset.inRadians();
        const Vector3d inertialFrameClockingRotated =
            (inertialFrameClocking * std::cos(thetaOffsetRad) +
             (inertialFrameAlignment.cross(inertialFrameClocking)) * std::sin(thetaOffsetRad) +
             inertialFrameAlignment * (inertialFrameAlignment.dot(inertialFrameClocking)) *
                 (1.0 - std::cos(thetaOffsetRad)));

        // Quaternion from inertial frame to body frame
        const RotationMatrix rotationMatrix = RotationMatrix::VectorBasis(
            {inertialFrameAlignment, inertialFrameClockingRotated}, {bodyFrameAlignment, bodyFrameClocking}
        );
        return Quaternion::RotationMatrix(rotationMatrix).toNormalized().toRectify();
    };
}

Vector3d Profile::ComputeGeocentricNadirDirectionVector(const State& aState)
{
    return -aState.inFrame(DEFAULT_PROFILE_FRAME).getPosition().getCoordinates().normalized();
}

Vector3d Profile::ComputeGeodeticNadirDirectionVector(
    const State& aState, const Shared<const Celestial>& aCelestialSPtr
)
{
    const Shared<const Frame> celestialFrameSPtr = aCelestialSPtr->getFrame();
    const Transform celestialFrame_GCRF_transform =
        celestialFrameSPtr->getTransformTo(DEFAULT_PROFILE_FRAME, aState.getInstant());

    const LLA lla = LLA::Cartesian(
        celestialFrame_GCRF_transform.getInverse().applyToPosition(
            aState.inFrame(DEFAULT_PROFILE_FRAME).getPosition().getCoordinates()
        ),
        aCelestialSPtr->getEquatorialRadius(),
        aCelestialSPtr->getFlattening()
    );

    const Vector3d nadir = {
        -std::cos(lla.getLatitude().inRadians()) * std::cos(lla.getLongitude().inRadians()),
        -std::cos(lla.getLatitude().inRadians()) * std::sin(lla.getLongitude().inRadians()),
        -std::sin(lla.getLatitude().inRadians()),
    };

    return celestialFrame_GCRF_transform.applyToVector(nadir).normalized();
}

Vector3d Profile::ComputeTargetDirectionVector(const State& aState, const ostk::astrodynamics::Trajectory& aTrajectory)
{
    const Vector3d targetPositionCoordinates =
        aTrajectory.getStateAt(aState.getInstant()).inFrame(DEFAULT_PROFILE_FRAME).getPosition().getCoordinates();
    const Vector3d satellitePositionCoordinates = aState.inFrame(DEFAULT_PROFILE_FRAME).getPosition().getCoordinates();

    return (targetPositionCoordinates - satellitePositionCoordinates).normalized();
}

Vector3d Profile::ComputeTargetVelocityVector(const State& aState, const ostk::astrodynamics::Trajectory& aTrajectory)
{
    const Vector3d targetVelocityCoordinates =
        aTrajectory.getStateAt(aState.getInstant()).inFrame(DEFAULT_PROFILE_FRAME).getVelocity().getCoordinates();

    if (targetVelocityCoordinates.isZero())
    {
        throw ostk::core::error::RuntimeError(
            "Cannot compute a Target Velocity Vector if the target's velocity is zero."
        );
    }
    return targetVelocityCoordinates.normalized();
}

Vector3d Profile::ComputeTargetSlidingGroundVelocityVector(
    const State& aState,
    const ostk::astrodynamics::Trajectory& aTrajectory,
    const Shared<const Frame>& aCelestialFrameSPtr
)
{
    const Instant& instant = aState.getInstant();

    const Vector3d targetSlidingGroundVelocityCoordinates =
        aTrajectory.getStateAt(instant).inFrame(aCelestialFrameSPtr).getVelocity().getCoordinates();

    if (targetSlidingGroundVelocityCoordinates.isZero())
    {
        throw ostk::core::error::RuntimeError(
            "Cannot compute a Target Sliding Ground Velocity Vector if the target's sliding velocity with respect to "
            "the ground is zero."
        );
    }

    const Transform celestialFrame_GCRF_transform = aCelestialFrameSPtr->getTransformTo(DEFAULT_PROFILE_FRAME, instant);

    const Vector3d slidingTargetGroundVelocityCoordinatesRotated =
        celestialFrame_GCRF_transform.applyToVector(targetSlidingGroundVelocityCoordinates);

    return slidingTargetGroundVelocityCoordinatesRotated.normalized();
}

Vector3d Profile::ComputeCelestialDirectionVector(const State& aState, const Celestial& aCelestial)
{
    const Vector3d celestialPositionCoordinates =
        aCelestial.getPositionIn(DEFAULT_PROFILE_FRAME, aState.getInstant()).getCoordinates();
    const Vector3d satellitePositionCoordinates = aState.inFrame(DEFAULT_PROFILE_FRAME).getPosition().getCoordinates();

    return (celestialPositionCoordinates - satellitePositionCoordinates).normalized();
}

Vector3d Profile::ComputeVelocityDirectionVector_ECI(const State& aState)
{
    return aState.inFrame(DEFAULT_PROFILE_FRAME).getVelocity().getCoordinates().normalized();
}

Vector3d Profile::ComputeVelocityDirectionVector_ECEF(
    const State& aState, const Shared<const Frame>& aCelestialFrameSPtr
)
{
    const Instant& instant = aState.getInstant();

    const Vector3d velocityCoordinates_ECEF = aState.inFrame(aCelestialFrameSPtr).getVelocity().getCoordinates();

    const Transform celestialFrame_GCRF_transform = aCelestialFrameSPtr->getTransformTo(DEFAULT_PROFILE_FRAME, instant);

    return celestialFrame_GCRF_transform.applyToVector(velocityCoordinates_ECEF).normalized();
}

Vector3d Profile::ComputeOrbitalMomentumDirectionVector(const State& aState)
{
    const State state = aState.inFrame(DEFAULT_PROFILE_FRAME);
    const Vector3d positionDirection = state.getPosition().getCoordinates().normalized();
    const Vector3d velocityDirection = state.getVelocity().getCoordinates().normalized();

    return positionDirection.cross(velocityDirection).normalized();
}

Vector3d Profile::ComputeClockingVector(const Vector3d& anAlignmentVector, const Vector3d& aDesiredClockingVector)
{
    return (anAlignmentVector.cross(aDesiredClockingVector)).cross(anAlignmentVector).normalized();
}

Vector3d Profile::ComputeAngularVelocity(
    const Quaternion& aStartOrientation, const Quaternion& anEndOrientation, const Duration& aTimeStep
)
{
    if (aTimeStep.isZero())
    {
        throw ostk::core::error::runtime::Wrong("Time step");
    }

    // Rotation from the body frame at the start of the time step (B1) to the body frame at its end (B2), i.e.
    // q_B2_B1 = q_B2_REF * q_REF_B1. Rectified so that the rotation angle lies in [0, π].
    const Quaternion q_B2_B1 = (anEndOrientation * aStartOrientation.toConjugate()).toNormalized().toRectify();

    const Vector3d vectorPart = q_B2_B1.getVectorPart();
    const double vectorPartNorm = vectorPart.norm();

    if (vectorPartNorm == 0.0)
    {
        return Vector3d::Zero();
    }

    // Rotation angle from atan2 rather than acos, as the latter is ill-conditioned for the small angles at play here.
    const double rotationAngle_rad = 2.0 * std::atan2(vectorPartNorm, q_B2_B1.getScalarPart());

    // The rotation vector is expressed in the body frame, hence so is the angular velocity.
    return vectorPart * (rotationAngle_rad / vectorPartNorm / aTimeStep.inSeconds());
}

}  // namespace flight
}  // namespace astrodynamics
}  // namespace ostk
