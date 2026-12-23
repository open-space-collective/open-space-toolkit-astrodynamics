/// Apache License 2.0

#include <optional>

#include <OpenSpaceToolkit/Core/Error.hpp>
#include <OpenSpaceToolkit/Core/Utility.hpp>

#include <OpenSpaceToolkit/Mathematics/CurveFitting/Interpolator.hpp>
#include <OpenSpaceToolkit/Mathematics/Object/Vector.hpp>

#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Model/Nadir.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Utility/FiniteDifference.hpp>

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

using ostk::astrodynamics::utility::Stencil;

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

std::optional<Interval> Nadir::getContinuousIntervalAt(const Instant& anInstant) const
{
    return orbit_.getModel().getContinuousIntervalAt(anInstant);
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

    // Interpolate the velocity using polynomial interpolation, over a stencil that spans two steps on both sides of the
    // instant. If it does not fit in the continuous interval of the orbit, it spans four steps on the same side
    // instead. The stencil of an isolated instant is left as is, for the orbit model to throw.

    const Stencil stencil = utility::PlaceStencil(
                                [this](const Instant& anEvaluationInstant) -> std::optional<Interval>
                                {
                                    return this->getContinuousIntervalAt(anEvaluationInstant);
                                },
                                anInstant,
                                stepSize_ * 2.0,
                                2
    )
                                .value_or(Stencil {anInstant, stepSize_ * 2.0, true});

    const Duration step = stencil.step / 2.0;
    const int firstStepCount = stencil.isCentral ? -2 : 0;

    // The interpolators require increasing times
    const bool isReversed = !step.isPositive();

    const Size nodeCount = 5;

    VectorXd times(nodeCount);
    MatrixXd positionCoordinates(3, nodeCount);

    for (Size i = 0; i < nodeCount; ++i)
    {
        const int stepCount = firstStepCount + static_cast<int>(isReversed ? (nodeCount - 1 - i) : i);

        const Instant instant = stencil.origin + step * static_cast<double>(stepCount);

        times(i) = (instant - stencil.origin).inSeconds();

        positionCoordinates.col(i) =
            (instant == anInstant) ? position.getCoordinates() : calculateNadirPositionAt(instant).getCoordinates();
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
