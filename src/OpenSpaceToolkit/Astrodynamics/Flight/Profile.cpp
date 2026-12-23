/// Apache License 2.0

#include <algorithm>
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
#include <OpenSpaceToolkit/Astrodynamics/Utility/FiniteDifference.hpp>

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
using ostk::astrodynamics::utility::ComputeRotationVector;
using ostk::astrodynamics::utility::ContinuousIntervalProvider;
using ostk::astrodynamics::utility::IntersectContinuousIntervals;
using ostk::astrodynamics::utility::PlaceStencil;
using ostk::astrodynamics::utility::Stencil;
using ostk::astrodynamics::utility::UnboundedExtent;

static const Shared<const Frame> DEFAULT_PROFILE_FRAME = Frame::GCRF();

namespace
{

/// @brief Get the function returning the continuous interval of a pointing target around an instant.
///
/// @param aPointingTargetSPtr A pointing target
/// @return The continuous interval provider, or nullptr if no bound is known for the target
ContinuousIntervalProvider GenerateContinuousIntervalProvider(
    const Shared<const Profile::PointingTarget>& aPointingTargetSPtr
)
{
    switch (aPointingTargetSPtr->type)
    {
        case Profile::PointingTarget::Type::TrajectoryPosition:
        case Profile::PointingTarget::Type::TrajectoryVelocity:
        case Profile::PointingTarget::Type::TrajectorySlidingGroundVelocity:
        {
            return [targetSPtr = std::static_pointer_cast<const Profile::TrajectoryPointingTarget>(aPointingTargetSPtr
                    )](const Instant& anInstant) -> std::optional<Interval>
            {
                return targetSPtr->trajectory.getModel().getContinuousIntervalAt(anInstant);
            };
        }

        case Profile::PointingTarget::Type::Tabulated:
        {
            const Array<Pair<Instant, Vector3d>>& pointingProfile =
                std::static_pointer_cast<const Profile::TabulatedPointingTarget>(aPointingTargetSPtr)
                    ->pointingProfileInECI;

            const auto [firstIt, lastIt] = std::minmax_element(
                pointingProfile.begin(),
                pointingProfile.end(),
                [](const auto& aFirstPair, const auto& aSecondPair) -> bool
                {
                    return aFirstPair.first < aSecondPair.first;
                }
            );

            // The profile can also be extrapolated, but its derivative may change at its bounds
            return [start = firstIt->first, end = lastIt->first](const Instant& anInstant) -> std::optional<Interval>
            {
                if (anInstant < start)
                {
                    return Interval::HalfOpenRight(anInstant - UnboundedExtent, start);
                }

                if (anInstant > end)
                {
                    return Interval::HalfOpenLeft(end, anInstant + UnboundedExtent);
                }

                return Interval::Closed(start, end);
            };
        }

        default:
            return nullptr;
    }
}

/// @brief Construct a flight profile with custom pointing, from the continuous intervals of its targets.
///
/// @param anOrbit An orbit
/// @param anOrientationGenerator An orientation generator
/// @param aContinuousIntervalProviderArray The continuous interval providers of the targets used by the generator
/// @param aStepSize The step size of the finite difference used to compute the angular velocity
/// @return Flight profile
Profile GenerateCustomPointingProfile(
    const trajectory::Orbit& anOrbit,
    const std::function<Quaternion(const State&)>& anOrientationGenerator,
    const Array<ContinuousIntervalProvider>& aContinuousIntervalProviderArray,
    const Duration& aStepSize
)
{
    if (!aStepSize.isStrictlyPositive())
    {
        throw ostk::core::error::RuntimeError("Step size must be positive.");
    }

    // The orientation is continuous where the orbit and the targets all are.
    const auto calculateContinuousIntervalAt = [aContinuousIntervalProviderArray](
                                                   const trajectory::Orbit& aProfileOrbit, const Instant& anInstant
                                               ) -> std::optional<Interval>
    {
        std::optional<Interval> continuousInterval = aProfileOrbit.getModel().getContinuousIntervalAt(anInstant);

        for (const ContinuousIntervalProvider& targetContinuousIntervalProvider : aContinuousIntervalProviderArray)
        {
            continuousInterval = IntersectContinuousIntervals(
                anInstant, continuousInterval, targetContinuousIntervalProvider(anInstant)
            );
        }

        return continuousInterval;
    };

    // Copy the orbit and orientation generator to avoid dangling references.
    const auto dynamicProviderGenerator = [anOrbit, anOrientationGenerator, calculateContinuousIntervalAt, aStepSize](
                                              const Instant& anInstant
                                          ) -> Transform
    {
        const std::optional<Stencil> stencil = PlaceStencil(
            [&anOrbit, &calculateContinuousIntervalAt](const Instant& anEvaluationInstant) -> std::optional<Interval>
            {
                return calculateContinuousIntervalAt(anOrbit, anEvaluationInstant);
            },
            anInstant,
            aStepSize,
            3
        );

        // Calculate all states at once: this is much faster for numerically propagated orbits, which require sorted
        // instants.

        Array<Instant> instants = {anInstant};

        if (stencil.has_value())
        {
            const Array<int> stepCounts = stencil->isCentral ? Array<int> {-1, 0, 1} : Array<int> {0, 1, 2, 3};

            for (const int stepCount : stepCounts)
            {
                instants.add(stencil->getInstantAt(stepCount));
            }

            std::sort(instants.begin(), instants.end());
            instants.erase(std::unique(instants.begin(), instants.end()), instants.end());
        }

        const Array<State> states = anOrbit.getStatesAt(instants);

        const auto stateAt = [&instants, &states](const Instant& anEvaluationInstant) -> State
        {
            const auto instantIt = std::lower_bound(instants.begin(), instants.end(), anEvaluationInstant);

            return states[std::distance(instants.begin(), instantIt)].inFrame(DEFAULT_PROFILE_FRAME);
        };

        const State state = stateAt(anInstant);
        const Quaternion q_B_GCRF = anOrientationGenerator(state);

        // If the instant is isolated, its angular velocity is not defined: leave it to zero.
        Vector3d w_B_GCRF_in_B = Vector3d::Zero();

        if (stencil.has_value())
        {
            const Quaternion q_B_GCRF_origin =
                (stencil->origin == anInstant) ? q_B_GCRF : anOrientationGenerator(stateAt(stencil->origin));

            // Rotation of the body frame since the origin of the stencil, expressed in the body frame. Its derivative
            // at the origin is the angular velocity.
            const auto rotationAt = [&](int aStepCount) -> Vector3d
            {
                return ComputeRotationVector(
                    anOrientationGenerator(stateAt(stencil->getInstantAt(aStepCount))), q_B_GCRF_origin
                );
            };

            const double step = stencil->step.inSeconds();

            w_B_GCRF_in_B =
                stencil->isCentral
                    ? Vector3d((rotationAt(1) - rotationAt(-1)) / (2.0 * step))
                    : Vector3d((18.0 * rotationAt(1) - 9.0 * rotationAt(2) + 2.0 * rotationAt(3)) / (6.0 * step));
        }

        return Transform::Active(
            anInstant,
            -state.getPosition().getCoordinates(),
            -state.getVelocity().getCoordinates(),
            q_B_GCRF,
            w_B_GCRF_in_B
        );
    };

    const auto continuousIntervalProvider = [anOrbit, calculateContinuousIntervalAt](const Instant& anInstant
                                            ) -> std::optional<Interval>
    {
        return calculateContinuousIntervalAt(anOrbit, anInstant);
    };

    return Profile(
        TransformModel(DynamicProvider(dynamicProviderGenerator), DEFAULT_PROFILE_FRAME, continuousIntervalProvider)
    );
}

}  // namespace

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

Vector3d Profile::getAngularAccelerationAt(const Instant& anInstant) const
{
    const std::optional<Stencil> stencil = PlaceStencil(
        [this](const Instant& anEvaluationInstant) -> std::optional<Interval>
        {
            return this->modelUPtr_->getContinuousIntervalAt(anEvaluationInstant);
        },
        anInstant,
        DEFAULT_PROFILE_ANGULAR_RATE_STEP_SIZE,
        2
    );

    if (!stencil.has_value())
    {
        this->getStateAt(anInstant);  // Throws if the profile is not defined at the instant

        throw ostk::core::error::RuntimeError(
            "Angular acceleration is not defined at [{}]: the profile is not continuous around it.",
            anInstant.toString()
        );
    }

    const auto angularVelocityAt = [this, &stencil](int aStepCount) -> Vector3d
    {
        return this->getStateAt(stencil->getInstantAt(aStepCount)).getAngularVelocity();
    };

    const double step = stencil->step.inSeconds();

    // Start from the sample that is the furthest away. If the instant is shared by two arcs, the one that is used may
    // depend on the previous evaluation (see SGP4): it is then the one that the samples belong to.
    const Vector3d furthestAngularVelocity = angularVelocityAt(stencil->isCentral ? -1 : 2);
    const Vector3d nextAngularVelocity = angularVelocityAt(1);

    // The transport term cancels out: the derivative of the components of the angular velocity in the body frame is the
    // angular acceleration expressed in the body frame.

    if (stencil->isCentral)
    {
        return (nextAngularVelocity - furthestAngularVelocity) / (2.0 * step);
    }

    return (4.0 * nextAngularVelocity - furthestAngularVelocity - 3.0 * angularVelocityAt(0)) / (2.0 * step);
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
    const Angle& anAngularClockingOffset,
    const Duration& aStepSize
)
{
    const auto orientationGenerator = Profile::AlignAndConstrainGenerator(
        anOrbit.getCelestialObject(),
        anAlignmentPointingTargetSPtr,
        aClockingPointingTargetSPtr,
        anAngularClockingOffset
    );

    Array<ContinuousIntervalProvider> continuousIntervalProviders = Array<ContinuousIntervalProvider>::Empty();

    for (const auto& pointingTargetSPtr : {anAlignmentPointingTargetSPtr, aClockingPointingTargetSPtr})
    {
        const ContinuousIntervalProvider continuousIntervalProvider =
            GenerateContinuousIntervalProvider(pointingTargetSPtr);

        if (continuousIntervalProvider != nullptr)
        {
            continuousIntervalProviders.add(continuousIntervalProvider);
        }
    }

    return GenerateCustomPointingProfile(anOrbit, orientationGenerator, continuousIntervalProviders, aStepSize);
}

Profile Profile::CustomPointing(
    const trajectory::Orbit& anOrbit,
    const std::function<Quaternion(const State&)>& anOrientationGenerator,
    const Duration& aStepSize
)
{
    return GenerateCustomPointingProfile(
        anOrbit, anOrientationGenerator, Array<ContinuousIntervalProvider>::Empty(), aStepSize
    );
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

}  // namespace flight
}  // namespace astrodynamics
}  // namespace ostk
