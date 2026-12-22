/// Apache License 2.0

#include <optional>

#include <OpenSpaceToolkit/Core/Error.hpp>
#include <OpenSpaceToolkit/Core/Utility.hpp>

#include <OpenSpaceToolkit/Mathematics/CurveFitting/Interpolator.hpp>
#include <OpenSpaceToolkit/Mathematics/Object/Vector.hpp>

#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Model/Nadir.hpp>

namespace ostk
{
namespace astrodynamics
{
namespace trajectory
{
namespace model
{

using ostk::core::type::String;

using ostk::physics::coordinate::Position;

using ostk::mathematics::curvefitting::Interpolator;
using ostk::mathematics::object::MatrixXd;
using ostk::mathematics::object::Vector3d;
using ostk::mathematics::object::VectorXd;

Nadir::Nadir(const Orbit& anOrbit, const Duration& aStepSize)
    : Model(),
      orbit_(anOrbit),
      stepSize_(aStepSize)
{
}

Nadir* Nadir::clone() const
{
    return new Nadir(*this);
}

bool Nadir::operator==(const Nadir& aNadirModel) const
{
    return orbit_ == aNadirModel.orbit_;
}

bool Nadir::operator!=(const Nadir& aNadirModel) const
{
    return !((*this) == aNadirModel);
}

std::ostream& operator<<(std::ostream& anOutputStream, const Nadir& aNadirModel)
{
    aNadirModel.print(anOutputStream);

    return anOutputStream;
}

const Orbit& Nadir::getOrbit() const
{
    return orbit_;
}

const Duration& Nadir::getStepSize() const
{
    return stepSize_;
}

std::optional<Interval> Nadir::getValidityInterval() const
{
    return orbit_.getModel().getValidityInterval();
}

State Nadir::calculateStateAt(const Instant& anInstant) const
{
    const Shared<const Frame> celestialBodyFrame = orbit_.getCelestialObject()->getFrame();

    const auto calculateNadirPositionAt = [this, &celestialBodyFrame](const Instant& anEvaluationInstant) -> Position
    {
        const State state = orbit_.getStateAt(anEvaluationInstant);

        const LLA lla =
            LLA::FromPosition(
                state.getPosition().inFrame(celestialBodyFrame, anEvaluationInstant), orbit_.getCelestialObject()
            )
                .onSurface();

        return Position::FromLLA(lla, orbit_.getCelestialObject()).inFrame(Frame::GCRF(), anEvaluationInstant);
    };

    const Position position = calculateNadirPositionAt(anInstant);

    // interpolate the velocity using polynomial interpolation, over a stencil centered on the instant, unless it would
    // reach beyond the validity interval of the orbit (if any): it is then shifted to lie within it.

    Duration stencilShift = Duration::Zero();

    const std::optional<Interval> validityInterval = this->getValidityInterval();

    if (validityInterval.has_value())
    {
        if ((anInstant - stepSize_ * 2) < validityInterval->getStart())
        {
            stencilShift = validityInterval->getStart() - (anInstant - stepSize_ * 2);
        }
        else if ((anInstant + stepSize_ * 2) > validityInterval->getEnd())
        {
            stencilShift = validityInterval->getEnd() - (anInstant + stepSize_ * 2);
        }
    }

    const Array<Instant> instants = {
        anInstant - stepSize_ * 2 + stencilShift,
        anInstant - stepSize_ + stencilShift,
        anInstant + stencilShift,
        anInstant + stepSize_ + stencilShift,
        anInstant + stepSize_ * 2 + stencilShift,
    };

    VectorXd times(instants.getSize());
    MatrixXd positionCoordinates(3, instants.getSize());

    Size i = 0;
    for (const auto& instant : instants)
    {
        times(i) = (instant - anInstant).inSeconds();

        positionCoordinates.col(i) =
            (instant == anInstant) ? position.getCoordinates() : calculateNadirPositionAt(instant).getCoordinates();

        ++i;
    }

    const Array<Shared<const Interpolator>> interpolators = {
        Interpolator::GenerateInterpolator(Interpolator::Type::CubicSpline, times, positionCoordinates.row(0)),
        Interpolator::GenerateInterpolator(Interpolator::Type::CubicSpline, times, positionCoordinates.row(1)),
        Interpolator::GenerateInterpolator(Interpolator::Type::CubicSpline, times, positionCoordinates.row(2)),
    };

    const Vector3d velocityCoordinates = {
        interpolators[0]->computeDerivative(0.0),
        interpolators[1]->computeDerivative(0.0),
        interpolators[2]->computeDerivative(0.0),
    };

    const Velocity velocity = Velocity::MetersPerSecond(velocityCoordinates, Frame::GCRF());

    return State(anInstant, position, velocity);
}

void Nadir::print(std::ostream& anOutputStream, bool displayDecorator) const
{
    displayDecorator ? ostk::core::utils::Print::Header(anOutputStream, "Nadir") : void();

    orbit_.print(anOutputStream, false);

    displayDecorator ? ostk::core::utils::Print::Footer(anOutputStream) : void();
}

bool Nadir::operator==(const Model& aModel) const
{
    const Nadir* staticModelPtr = dynamic_cast<const Nadir*>(&aModel);

    return (staticModelPtr != nullptr) && this->operator==(*staticModelPtr);
}

bool Nadir::operator!=(const Model& aModel) const
{
    return !((*this) == aModel);
}

}  // namespace model
}  // namespace trajectory
}  // namespace astrodynamics
}  // namespace ostk
