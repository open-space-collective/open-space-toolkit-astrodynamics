/// Apache License 2.0

#include <OpenSpaceToolkit/Core/Error.hpp>
#include <OpenSpaceToolkit/Core/Utility.hpp>

#include <OpenSpaceToolkit/Astrodynamics/Flight/Profile/Model/Transform.hpp>

namespace ostk
{
namespace astrodynamics
{
namespace flight
{
namespace profile
{
namespace model
{

Transform::Transform(
    const DynamicProvider& aDynamicTransformProvider,
    const Shared<const Frame>& aFrameSPtr,
    const std::function<std::optional<Interval>(const Instant&)>& aContinuousIntervalProvider
)
    : transformProvider_(aDynamicTransformProvider),
      frameSPtr_(aFrameSPtr),
      continuousIntervalProvider_(aContinuousIntervalProvider)
{
    if (frameSPtr_ == nullptr)
    {
        throw ostk::core::error::runtime::Undefined("Frame");
    }
}

Transform* Transform::clone() const
{
    return new Transform(*this);
}

std::optional<Interval> Transform::getContinuousIntervalAt(const Instant& anInstant) const
{
    return (continuousIntervalProvider_ != nullptr) ? continuousIntervalProvider_(anInstant) : std::nullopt;
}

std::ostream& operator<<(std::ostream& anOutputStream, const Transform& aTransformModel)
{
    aTransformModel.print(anOutputStream, true);

    return anOutputStream;
}

State Transform::calculateStateAt(const Instant& anInstant) const
{
    using ostk::physics::coordinate::Position;
    using ostk::physics::coordinate::Transform;
    using ostk::physics::coordinate::Velocity;

    const Transform T_REF_B = this->transformProvider_.getTransformAt(anInstant);

    const Quaternion q_REF_B = T_REF_B.getOrientation();
    const Vector3d w_REF_B_in_REF = T_REF_B.getAngularVelocity();

    const Vector3d x_REF = T_REF_B.applyToPosition({0.0, 0.0, 0.0});
    const Vector3d v_REF_in_REF = T_REF_B.applyToVelocity({0.0, 0.0, 0.0}, {0.0, 0.0, 0.0});
    const Quaternion q_B_REF = q_REF_B.toConjugate();
    const Vector3d w_B_REF_in_B = q_B_REF * (w_REF_B_in_REF * -1.0);

    return {
        anInstant,
        Position::Meters(x_REF, this->frameSPtr_),
        Velocity::MetersPerSecond(v_REF_in_REF, this->frameSPtr_),
        q_B_REF,
        w_B_REF_in_B,
        this->frameSPtr_
    };
}

Axes Transform::getAxesAt(const Instant& anInstant) const
{
    using ostk::physics::coordinate::Transform;

    const Transform transform = this->transformProvider_.getTransformAt(anInstant);

    const Quaternion q_GCRF_BODY = transform.getOrientation();

    const Vector3d xAxis = q_GCRF_BODY * Vector3d::X();
    const Vector3d yAxis = q_GCRF_BODY * Vector3d::Y();
    const Vector3d zAxis = q_GCRF_BODY * Vector3d::Z();

    return {xAxis, yAxis, zAxis, this->frameSPtr_};
}

Shared<const Frame> Transform::constructBodyFrame(const String& aFrameName) const
{
    using ostk::physics::coordinate::Transform;

    const DynamicProvider dynamicTransformProvider = {
        [this](const Instant& anInstant) -> Transform
        {
            return this->transformProvider_.getTransformAt(anInstant).getInverse();
        }
    };

    return Frame::Construct(
        aFrameName, false, this->frameSPtr_, std::make_shared<const DynamicProvider>(dynamicTransformProvider)
    );
}

void Transform::print(std::ostream& anOutputStream, bool displayDecorator) const
{
    displayDecorator ? ostk::core::utils::Print::Header(anOutputStream, "Transform") : void();

    displayDecorator ? ostk::core::utils::Print::Footer(anOutputStream) : void();
}

Transform Transform::InertialPointing(const Trajectory& aTrajectory, const Quaternion& aQuaternion)
{
    using ostk::physics::coordinate::Transform;

    const DynamicProvider dynamicTransformProvider = {
        [aTrajectory, aQuaternion](const Instant& anInstant) -> Transform
        {
            static const Shared<const Frame> gcrfSPtr = Frame::GCRF();

            const trajectory::State trajectoryState = aTrajectory.getStateAt(anInstant).inFrame(gcrfSPtr);

            const Vector3d x_GCRF = trajectoryState.getPosition().getCoordinates();
            const Vector3d v_GCRF = trajectoryState.getVelocity().getCoordinates();

            return Transform::Passive(anInstant, x_GCRF, v_GCRF, aQuaternion, {0.0, 0.0, 0.0});
        }
    };

    const auto continuousIntervalProvider = [aTrajectory](const Instant& anInstant) -> std::optional<Interval>
    {
        return aTrajectory.getModel().getContinuousIntervalAt(anInstant);
    };

    return {dynamicTransformProvider, Frame::GCRF(), continuousIntervalProvider};
}

Transform Transform::LocalOrbitalFramePointing(
    const trajectory::Orbit& anOrbit, const trajectory::Orbit::FrameType& anOrbitalFrameType
)
{
    using ostk::physics::coordinate::Transform;

    const Shared<const Frame> orbitalFrameSPtr = anOrbit.getOrbitalFrame(anOrbitalFrameType);

    const DynamicProvider dynamicTransformProvider = {
        [anOrbit, orbitalFrameSPtr](const Instant& anInstant) -> Transform
        {
            static const Shared<const Frame> gcrfSPtr = Frame::GCRF();

            return orbitalFrameSPtr->getTransformTo(gcrfSPtr, anInstant);
        }
    };

    const auto continuousIntervalProvider = [anOrbit](const Instant& anInstant) -> std::optional<Interval>
    {
        return anOrbit.getModel().getContinuousIntervalAt(anInstant);
    };

    return {dynamicTransformProvider, Frame::GCRF(), continuousIntervalProvider};
}

bool Transform::operator==(const Model& aModel) const
{
    const Transform* transformModelPtr = dynamic_cast<const Transform*>(&aModel);

    throw ostk::core::error::runtime::ToBeImplemented("Transform::operator ==");

    return (this->frameSPtr_ == transformModelPtr->frameSPtr_);
}

}  // namespace model
}  // namespace profile
}  // namespace flight
}  // namespace astrodynamics
}  // namespace ostk
