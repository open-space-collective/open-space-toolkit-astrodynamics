/// Apache License 2.0

#include <cmath>
#include <numeric>
#include <optional>

#include <OpenSpaceToolkit/Core/Error/Runtime/Wrong.hpp>

#include <OpenSpaceToolkit/Physics/Coordinate/Velocity.hpp>
#include <OpenSpaceToolkit/Physics/Environment/Gravitational/Earth.hpp>

#include <OpenSpaceToolkit/Astrodynamics/Dynamics/Tabulated.hpp>
#include <OpenSpaceToolkit/Astrodynamics/EventCondition/LogicalCondition.hpp>
#include <OpenSpaceToolkit/Astrodynamics/EventCondition/RealCondition.hpp>
#include <OpenSpaceToolkit/Astrodynamics/GuidanceLaw/CompositeGuidanceLaw.hpp>
#include <OpenSpaceToolkit/Astrodynamics/GuidanceLaw/ConstantThrust.hpp>
#include <OpenSpaceToolkit/Astrodynamics/RootSolver.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model/Propagated.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Propagator.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Segment.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/CoordinateSubset.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/CoordinateSubset/CartesianAcceleration.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/CoordinateSubset/CartesianPosition.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/CoordinateSubset/CartesianVelocity.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/StateBuilder.hpp>

namespace ostk
{
namespace astrodynamics
{
namespace trajectory
{

using ostk::mathematics::object::Vector3d;

using EarthGravitationalModel = ostk::physics::environment::gravitational::Earth;
using ostk::physics::coordinate::Velocity;

using TabulatedDynamics = ostk::astrodynamics::dynamics::Tabulated;
using ostk::astrodynamics::eventcondition::LogicalCondition;
using ostk::astrodynamics::eventcondition::RealCondition;
using ostk::astrodynamics::guidancelaw::CompositeGuidanceLaw;
using ostk::astrodynamics::guidancelaw::ConstantThrust;
using ostk::astrodynamics::trajectory::orbit::model::Propagated;
using ostk::astrodynamics::trajectory::Propagator;
using ostk::astrodynamics::trajectory::state::CoordinateSubset;
using ostk::astrodynamics::trajectory::state::coordinatesubset::CartesianAcceleration;
using ostk::astrodynamics::trajectory::state::coordinatesubset::CartesianPosition;
using ostk::astrodynamics::trajectory::state::coordinatesubset::CartesianVelocity;
using ostk::astrodynamics::trajectory::StateBuilder;
using FlightManeuver = ostk::astrodynamics::flight::Maneuver;

namespace
{

// When solving for thrust toggles, the step size is limited to the smallest of this maximum, and of the subsegment
// duration divided by this count.
const double maximumToggleStepSize_s = 120.0;
const double minimumToggleStepCount = 10.0;

}  // namespace

Segment::ManeuverConstraints::ManeuverConstraints(
    const std::optional<Duration>& aMinimumDuration,
    const std::optional<Pair<Duration, MaximumManeuverDurationViolationStrategy>>& aMaximumManeuverDurationAndStrategy,
    const std::optional<Duration>& aMinimumSeparation,
    const std::optional<Pair<Duration, Duration>>& aMaximumDutyCycle,
    const std::optional<Pair<LocalOrbitalFrameFactory, std::optional<Angle>>>& aConstantLocalOrbitalFrameEnforcement
)
    : minimumDuration(aMinimumDuration),
      maximumManeuverDurationAndStrategy(aMaximumManeuverDurationAndStrategy),
      minimumSeparation(aMinimumSeparation),
      maximumDutyCycle(aMaximumDutyCycle),
      constantLocalOrbitalFrameEnforcement(aConstantLocalOrbitalFrameEnforcement)
{
    if (maximumDutyCycle.has_value())
    {
        if (maximumDutyCycle->first <= Duration::Zero())
        {
            throw ostk::core::error::RuntimeError("maximum duty cycle numerator must be greater than zero.");
        }

        if (maximumDutyCycle->second <= Duration::Zero())
        {
            throw ostk::core::error::RuntimeError("maximum duty cycle denominator must be greater than zero.");
        }

        if (!(maximumDutyCycle->first < maximumDutyCycle->second))
        {
            throw ostk::core::error::RuntimeError("maximum duty cycle numerator must be less than denominator.");
        }

        // If both the maximum duty cycle and the maximum duration are defined, the maximum duration must be less or
        // equal than the maximum duty cycle numerator. As one cannot perform a maneuver that is longer than the maximum
        // duty cycle numerator. E.g.:
        // - Maximum duty cycle: 40 minutes / 98 minutes
        // - Maximum duration: 60 minutes
        //
        // One cannot try to allocate any maneuver that is longer than 40min, as the maneuver itself would exceed the
        // maximum duty cycle.
        if (maximumManeuverDurationAndStrategy.has_value() &&
            maximumManeuverDurationAndStrategy->first > maximumDutyCycle->first)
        {
            throw ostk::core::error::RuntimeError(
                "Maximum duration must be less or equal than maximum duty cycle numerator."
            );
        }

        // If the maximum duty cycle is defined but the maximum duration is not, the maximum duration should be set to
        // the maximum duty cycle numerator. This will ensure that maneuvers, by themselves, do not exceed the maximum
        // duty cycle.
        if (!maximumManeuverDurationAndStrategy.has_value())
        {
            maximumManeuverDurationAndStrategy = Pair<Duration, MaximumManeuverDurationViolationStrategy>(
                maximumDutyCycle->first, MaximumManeuverDurationViolationStrategy::Fail
            );
        }

        // Minimum separation must be defined if maximum duty cycle is defined.
        if (!minimumSeparation.has_value())
        {
            throw ostk::core::error::RuntimeError("Minimum separation must be defined if maximum duty cycle is defined."
            );
        }
    }

    if (minimumDuration.has_value() && minimumDuration.value() <= Duration::Zero())
    {
        throw ostk::core::error::RuntimeError("Minimum duration must be greater than zero.");
    }

    if (maximumManeuverDurationAndStrategy.has_value() && maximumManeuverDurationAndStrategy->first <= Duration::Zero())
    {
        throw ostk::core::error::RuntimeError("Maximum duration must be greater than zero.");
    }

    if (minimumSeparation.has_value() && minimumSeparation.value() <= Duration::Zero())
    {
        throw ostk::core::error::RuntimeError("Minimum separation must be greater than zero.");
    }

    if (maximumManeuverDurationAndStrategy.has_value() && minimumDuration.has_value() &&
        maximumManeuverDurationAndStrategy->first < minimumDuration.value())
    {
        throw ostk::core::error::RuntimeError("Maximum duration must be greater than minimum duration.");
    }

    if (maximumManeuverDurationAndStrategy.has_value() && !minimumSeparation.has_value())
    {
        throw ostk::core::error::RuntimeError(
            "Minimum separation of at least 1 second must be defined if maximum duration is defined. This is to "
            "prevent "
            "aliasing issues which can cause sequential maneuver intervals to overlap by a nanosecond."
        );
    }
}

bool Segment::ManeuverConstraints::intervalHasValidMinimumDuration(const Interval& aManeuverInterval) const
{
    if (!minimumDuration.has_value())
    {
        return true;
    }

    return aManeuverInterval.getDuration() >= minimumDuration.value();
}

bool Segment::ManeuverConstraints::intervalHasValidMaximumDuration(const Interval& aManeuverInterval) const
{
    if (!maximumManeuverDurationAndStrategy.has_value())
    {
        return true;
    }

    return aManeuverInterval.getDuration() <= maximumManeuverDurationAndStrategy->first;
}

bool Segment::ManeuverConstraints::intervalHasValidMaximumDutyCycle(
    const Interval& aManeuverInterval, const Array<Interval>& aPreviousManeuverIntervals
) const
{
    // If there are no maximum duty cycle constraints, return valid
    if (!maximumDutyCycle.has_value())
    {
        return true;
    }

    for (const auto& previousManeuverInterval : aPreviousManeuverIntervals)
    {
        if (previousManeuverInterval.getEnd() >= aManeuverInterval.getStart())
        {
            throw ostk::core::error::RuntimeError(
                "Previous maneuver intervals must be before the candidate maneuver interval."
            );
        }
    }

    // Create the "tail" interval:
    //
    // ----------------------------------|xxxxxx|  (Candidate maneuver)
    // ----------|          denominator         |  (Tail interval)
    const Interval tailInterval =
        Interval::Closed(aManeuverInterval.getEnd() - maximumDutyCycle->second, aManeuverInterval.getEnd());

    // Check how much maneuvering time takes place during the tail interval:
    //
    // -----|xxxxxx|----|xxxxxx|---------|xxxxxx|  (Previous maneuvers and candidate maneuver)
    // ----------|          denominator         |  (Tail interval)
    //           |x|----|xxxxxx|---------|xxxxxx|  (Total maneuvering time during tail interval)
    const Array<Interval> previousManeuverIntervalsDuringTail =
        Interval::LogicalAnd(aPreviousManeuverIntervals, {tailInterval});

    // Get the sum of the maneuver intervals during the tail
    Duration tailManeuverDuration = std::accumulate(
        previousManeuverIntervalsDuringTail.begin(),
        previousManeuverIntervalsDuringTail.end(),
        aManeuverInterval.getDuration(),
        [](const Duration& sum, const Interval& interval)
        {
            return sum + interval.getDuration();
        }
    );

    return tailManeuverDuration <= maximumDutyCycle->first;
}

void Segment::ManeuverConstraints::print(std::ostream& anOutputStream, bool displayDecorator) const
{
    if (displayDecorator)
    {
        ostk::core::utils::Print::Header(anOutputStream, "Maneuver Constraints");
    }

    ostk::core::utils::Print::Line(anOutputStream)
        << "Minimum Duration:" << (this->minimumDuration.has_value() ? this->minimumDuration->toString() : "Undefined");
    ostk::core::utils::Print::Line(anOutputStream) << "Maximum Duration:"
                                                   << (this->maximumManeuverDurationAndStrategy.has_value()
                                                           ? this->maximumManeuverDurationAndStrategy->first.toString()
                                                           : "Undefined");
    ostk::core::utils::Print::Line(anOutputStream)
        << "Minimum Separation:"
        << (this->minimumSeparation.has_value() ? this->minimumSeparation->toString() : "Undefined");
    ostk::core::utils::Print::Line(anOutputStream)
        << "Maximum Duration Strategy:"
        << (this->maximumManeuverDurationAndStrategy.has_value()
                ? Segment::StringFromMaximumManeuverDurationViolationStrategy(
                      this->maximumManeuverDurationAndStrategy->second
                  )
                : "Undefined");
    ostk::core::utils::Print::Line(anOutputStream)
        << "maximum duty cycle:"
        << (this->maximumDutyCycle.has_value()
                ? String::Format(
                      "[{}, {}]", this->maximumDutyCycle->first.toString(), this->maximumDutyCycle->second.toString()
                  )
                : "Undefined");
    ostk::core::utils::Print::Line(anOutputStream)
        << "Constant Local Orbital Frame Enforcement:"
        << (this->constantLocalOrbitalFrameEnforcement.has_value() ? "Defined" : "Undefined");
    ostk::core::utils::Print::Line(anOutputStream)
        << "Maximum Allowed Angular Offset:"
        << ((this->constantLocalOrbitalFrameEnforcement.has_value() &&
             this->constantLocalOrbitalFrameEnforcement->second.has_value())
                ? this->constantLocalOrbitalFrameEnforcement->second->toString()
                : "Undefined");

    if (displayDecorator)
    {
        ostk::core::utils::Print::Footer(anOutputStream);
    }
}

std::ostream& operator<<(std::ostream& anOutputStream, const Segment::ManeuverConstraints& aManeuverConstraints)
{
    aManeuverConstraints.print(anOutputStream);
    return anOutputStream;
}

String Segment::StringFromMaximumManeuverDurationViolationStrategy(
    const MaximumManeuverDurationViolationStrategy& aMaximumDurationStrategy
)
{
    switch (aMaximumDurationStrategy)
    {
        case MaximumManeuverDurationViolationStrategy::Fail:
            return "Fail";
        case MaximumManeuverDurationViolationStrategy::Skip:
            return "Skip";
        case MaximumManeuverDurationViolationStrategy::TruncateEnd:
            return "TruncateEnd";
        case MaximumManeuverDurationViolationStrategy::TruncateStart:
            return "TruncateStart";
        case MaximumManeuverDurationViolationStrategy::Center:
            return "Center";
        case MaximumManeuverDurationViolationStrategy::Chunk:
            return "Chunk";
        default:
            return "Unknown";
    };
}

Segment::Solution::Solution(
    const String& aName,
    const Array<Shared<Dynamics>>& aDynamicsArray,
    const Array<State>& aStateArray,
    const bool& aConditionIsSatisfied,
    const Segment::Type& aSegmentType,
    const std::optional<Array<Interval>>& aManeuverIntervals
)
    : name(aName),
      dynamics(aDynamicsArray),
      states(aStateArray),
      conditionIsSatisfied(aConditionIsSatisfied),
      segmentType(aSegmentType),
      maneuverIntervals(aManeuverIntervals.value_or(Array<Interval>::Empty()))
{
}

Instant Segment::Solution::getStartInstant() const
{
    if (this->states.isEmpty())
    {
        throw ostk::core::error::RuntimeError("No solution available.");
    }

    return this->states.getFirst().getInstant();
}

Instant Segment::Solution::getEndInstant() const
{
    if (this->states.isEmpty())
    {
        throw ostk::core::error::RuntimeError("No solution available.");
    }

    return this->states.getLast().getInstant();
}

Interval Segment::Solution::getInterval() const
{
    if (this->states.isEmpty())
    {
        throw ostk::core::error::RuntimeError("No solution available.");
    }

    return Interval::Closed(getStartInstant(), getEndInstant());
}

Mass Segment::Solution::getInitialMass() const
{
    if (this->states.isEmpty())
    {
        throw ostk::core::error::RuntimeError("No solution available.");
    }

    return Mass::Kilograms(this->states.getFirst().extractCoordinate(CoordinateSubset::Mass())[0]);
}

Mass Segment::Solution::getFinalMass() const
{
    if (this->states.isEmpty())
    {
        throw ostk::core::error::RuntimeError("No solution available.");
    }

    return Mass::Kilograms(this->states.getLast().extractCoordinate(CoordinateSubset::Mass())[0]);
}

Duration Segment::Solution::getPropagationDuration() const
{
    return getEndInstant() - getStartInstant();
}

Shared<Thruster> Segment::Solution::getThrusterDynamics() const
{
    if (this->segmentType == Segment::Type::Coast)
    {
        throw ostk::core::error::RuntimeError("Cannot get thruster dynamics from a Coast segment solution.");
    }

    // Find the Thruster dynamics from the segment dynamics
    Shared<Thruster> thrusterDynamics = nullptr;
    for (const Shared<Dynamics>& dynamic : this->dynamics)
    {
        const Shared<Thruster> candidateThruster = std::dynamic_pointer_cast<Thruster>(dynamic);
        if (candidateThruster != nullptr)
        {
            if (thrusterDynamics != nullptr)
            {
                throw ostk::core::error::RuntimeError(
                    "Multiple Thruster dynamics found in Maneuvering segment solution."
                );
            }
            thrusterDynamics = candidateThruster;
        }
    }

    if (thrusterDynamics == nullptr)
    {
        throw ostk::core::error::RuntimeError("No Thruster dynamics found in Maneuvering segment solution.");
    }

    return thrusterDynamics;
}

double Segment::Solution::computeDeltaV(double aSpecificImpulse) const
{
    // TBM: This is only valid for constant thrust, constant Isp
    if (this->segmentType != Segment::Type::Maneuver)
    {
        return 0.0;
    }

    return aSpecificImpulse * EarthGravitationalModel::gravityConstant *
           std::log(getInitialMass().inKilograms() / getFinalMass().inKilograms());
}

Mass Segment::Solution::computeDeltaMass() const
{
    if (this->segmentType != Segment::Type::Maneuver)
    {
        return Mass::Kilograms(0.0);
    }

    return Mass::Kilograms(getInitialMass().inKilograms() - getFinalMass().inKilograms());
}

Array<FlightManeuver> Segment::Solution::extractManeuvers(const Shared<const Frame>& aFrameSPtr) const
{
    if (aFrameSPtr == nullptr)
    {
        throw ostk::core::error::runtime::Undefined("Frame");
    }

    if (this->states.isEmpty())
    {
        throw ostk::core::error::RuntimeError("No states exist within Segment Solution.");
    }

    if (this->segmentType != Segment::Type::Maneuver)
    {
        return {};
    }

    const Shared<Thruster> segmentThrusterDynamics = this->getThrusterDynamics();

    // Use the ungated guidance law to ensure thrust acceleration contributions and maneuver intervals consistency.
    const Shared<Thruster> ungatedThrusterDynamics = std::make_shared<Thruster>(
        segmentThrusterDynamics->getSatelliteSystem(),
        segmentThrusterDynamics->getGuidanceLaw()->constructUngatedGuidanceLaw(),
        segmentThrusterDynamics->getName() + " (Ungated)"
    );

    const Size numberOfStates = this->states.getSize();

    Array<Pair<Size, Size>> maneuverBlockStartStopIndices = Array<Pair<Size, Size>>::Empty();

    for (const Interval& maneuverInterval : this->maneuverIntervals)
    {
        std::optional<Size> blockStart = std::nullopt;
        std::optional<Size> blockEnd = std::nullopt;

        for (Size i = 0; i < numberOfStates; i++)
        {
            const Instant& stateInstant = this->states[i].getInstant();

            if (maneuverInterval.contains(stateInstant))
            {
                if (!blockStart.has_value())
                {
                    blockStart = i;
                }
                blockEnd = i + 1;  // Exclusive end
            }
        }

        if (blockStart.has_value() && blockEnd.has_value())
        {
            maneuverBlockStartStopIndices.add(Pair<Size, Size>(blockStart.value(), blockEnd.value()));
        }
    }

    // If no thrusting has occured during this maneuvering segment (which is possible), return an empty array
    if (maneuverBlockStartStopIndices.isEmpty())
    {
        return {};
    }

    const StateBuilder stateBuilder = {
        aFrameSPtr,
        {
            CartesianPosition::Default(),
            CartesianVelocity::Default(),
            CartesianAcceleration::ThrustAcceleration(),
            CoordinateSubset::MassFlowRate(),
        }
    };

    // Evaluating the thruster dynamics is expensive (a state-dependent guidance law is re-evaluated
    // at every state), so only the states that belong to a maneuver block are evaluated here, rather
    // than computing the contribution over the whole segment and discarding the coasting rows.
    const StateBuilder thrusterInputStateBuilder =
        StateBuilder(aFrameSPtr, ungatedThrusterDynamics->getReadCoordinateSubsets());

    const auto computeThrusterContributionAt =
        [&ungatedThrusterDynamics, &thrusterInputStateBuilder, &aFrameSPtr](const State& aState) -> VectorXd
    {
        return ungatedThrusterDynamics->computeContribution(
            aState.getInstant(), thrusterInputStateBuilder.reduce(aState).getCoordinates(), aFrameSPtr
        );
    };

    Array<FlightManeuver> extractedManeuvers = Array<FlightManeuver>::Empty();

    for (const Pair<Size, Size>& startStopPair : maneuverBlockStartStopIndices)
    {
        const Size blockLength = startStopPair.second - startStopPair.first;

        Array<State> maneuverStatesBlock = Array<State>::Empty();
        maneuverStatesBlock.reserve(blockLength);

        bool blockIsThrusting = false;

        for (Size i = 0; i < blockLength; ++i)
        {
            const State& state = this->states[startStopPair.first + i].inFrame(aFrameSPtr);

            const VectorXd thrusterContribution = computeThrusterContributionAt(state);

            VectorXd coordinates(10);
            coordinates.segment<6>(0) = state.extractCoordinates({
                CartesianPosition::Default(),
                CartesianVelocity::Default(),
            });
            coordinates.segment<3>(6) = thrusterContribution.segment<3>(0);
            coordinates(9) = thrusterContribution(3);

            blockIsThrusting = blockIsThrusting || (thrusterContribution(3) < 0.0);

            maneuverStatesBlock.add(stateBuilder.build(state.getInstant(), coordinates));
        }

        // No thrusting has occured during this block (which is possible for very short thrust arcs, whose states are
        // all at the thrust toggling instants), skip it
        if (!blockIsThrusting)
        {
            continue;
        }

        extractedManeuvers.add(FlightManeuver(maneuverStatesBlock));
    }

    return extractedManeuvers;
}

Array<State> Segment::Solution::calculateStatesAt(
    const Array<Instant>& anInstantArray, const NumericalSolver& aNumericalSolver
) const
{
    if (this->states.isEmpty())
    {
        throw ostk::core::error::RuntimeError("No states exist within segment.");
    }

    if (anInstantArray.isEmpty())
    {
        return Array<State>::Empty();
    }

    for (Size k = 0; k < anInstantArray.getSize() - 1; ++k)
    {
        if (anInstantArray[k] > anInstantArray[k + 1])
        {
            throw ostk::core::error::runtime::Wrong(
                "Unsorted Instant Array",
                String::Format(
                    "Index {}: {} > Index {}: {}",
                    k,
                    anInstantArray[k].toString(),
                    k + 1,
                    anInstantArray[k + 1].toString()
                )
            );
        }
    }

    for (const Instant& instant : anInstantArray)
    {
        if (instant < this->getStartInstant() || instant > this->getEndInstant())
        {
            throw ostk::core::error::RuntimeError("Instant outside of segment.");
        }
    }

    const Propagated propagated = {
        {
            aNumericalSolver,
            this->dynamics,
        },
        this->states,
    };

    return propagated.calculateStatesAt(anInstantArray);
}

MatrixXd Segment::Solution::getDynamicsContribution(
    const Shared<Dynamics>& aDynamicsSPtr,
    const Shared<const Frame>& aFrameSPtr,
    const Array<Shared<const CoordinateSubset>>& aCoordinateSubsetSPtrArray
) const
{
    // Check dynamics is part of the segment dynamics (Thruster dynamics may be created with an ungated guidance law)
    const bool isThrusterDynamics = std::dynamic_pointer_cast<Thruster>(aDynamicsSPtr) != nullptr;

    if (!isThrusterDynamics && !this->dynamics.contains(aDynamicsSPtr))
    {
        throw ostk::core::error::RuntimeError("Non-Thruster provided dynamics is not part of the segment dynamics.");
    }

    // Extract write coordinate subsets from dynamics
    const Array<Shared<const CoordinateSubset>> dynamicsWriteCoordinateSubsets =
        aDynamicsSPtr->getWriteCoordinateSubsets();

    // Check that the provided coordinate subsets are part of the dynamics write coordinate subsets
    for (const auto& aCoordinateSubsetSPtr : aCoordinateSubsetSPtrArray)
    {
        if (!dynamicsWriteCoordinateSubsets.contains(aCoordinateSubsetSPtr))
        {
            throw ostk::core::error::RuntimeError(String::Format(
                "Provided coordinate subset [{}] is not part of the dynamics write coordinate subsets.",
                aCoordinateSubsetSPtr->getName()
            ));
        }
    }

    // Initialize the definitive coordinate subset array
    Array<Shared<const CoordinateSubset>> definitiveCoordinateSubsetArray = aCoordinateSubsetSPtrArray;

    // Check value for aCoordinateSubsetSPtrArray
    if (aCoordinateSubsetSPtrArray.isEmpty())
    {
        definitiveCoordinateSubsetArray = dynamicsWriteCoordinateSubsets;
    }

    // Extract states size
    const Size numberOfstates = this->states.getSize();

    // Extract dynamics context and behavior relative to state
    Array<Shared<const CoordinateSubset>> dynamicsReadCoordinateSubsets = aDynamicsSPtr->getReadCoordinateSubsets();

    // Construct state builder
    const StateBuilder builder = StateBuilder(aFrameSPtr, dynamicsReadCoordinateSubsets);

    // Compute the size of dynamicsContributionMatrix
    Size dynamicsWriteSize = std::accumulate(
        definitiveCoordinateSubsetArray.begin(),
        definitiveCoordinateSubsetArray.end(),
        0,
        [](int sum, const Shared<const CoordinateSubset>& subset)
        {
            return sum + subset->getSize();
        }
    );

    // Initialize the dynamicsContributionMatrix
    MatrixXd dynamicsContributionMatrix = MatrixXd::Zero(numberOfstates, dynamicsWriteSize);

    // Construct the dynamicsContributionMatrix, state by state (a.k.a row by row)
    for (Index stateIndex = 0; stateIndex < numberOfstates; ++stateIndex)
    {
        const State& state = this->states[stateIndex];

        VectorXd dynamicsContributionAtState = aDynamicsSPtr->computeContribution(
            state.getInstant(), builder.reduce(state.inFrame(aFrameSPtr)).getCoordinates(), aFrameSPtr
        );

        dynamicsContributionMatrix.row(stateIndex) = dynamicsContributionAtState;
    }

    return dynamicsContributionMatrix;
}

MatrixXd Segment::Solution::getDynamicsAccelerationContribution(
    const Shared<Dynamics>& aDynamicsSPtr, const Shared<const Frame>& aFrameSPtr
) const
{
    return this->getDynamicsContribution(aDynamicsSPtr, aFrameSPtr, {CartesianVelocity::Default()});
}

Map<Shared<Dynamics>, MatrixXd> Segment::Solution::getAllDynamicsContributions(const Shared<const Frame>& aFrameSPtr
) const
{
    // Each MatrixXd contains the contribution of a single dynamics for all the segment states
    Map<Shared<Dynamics>, MatrixXd> dynamicsContributionsMap = Map<Shared<Dynamics>, MatrixXd>();

    for (const Shared<Dynamics>& aDynamicsSPtr : this->dynamics)
    {
        MatrixXd dynamicsContribution = this->getDynamicsContribution(aDynamicsSPtr, aFrameSPtr);
        dynamicsContributionsMap.emplace(aDynamicsSPtr, dynamicsContribution);
    }

    return dynamicsContributionsMap;
}

void Segment::Solution::print(std::ostream& anOutputStream, bool displayDecorator) const
{
    if (displayDecorator)
    {
        ostk::core::utils::Print::Header(anOutputStream, "Segment Solution");
    }

    ostk::core::utils::Print::Line(anOutputStream) << "Name:" << this->name;
    ostk::core::utils::Print::Line(anOutputStream)
        << "Condition satisfied:" << (this->conditionIsSatisfied ? "True" : "False");
    ostk::core::utils::Print::Line(anOutputStream)
        << "Segment type:" << (this->segmentType == Segment::Type::Coast ? "Coast" : "Maneuver");

    ostk::core::utils::Print::Line(anOutputStream) << "Start instant:" << getStartInstant().toString();
    ostk::core::utils::Print::Line(anOutputStream) << "End instant:" << getEndInstant().toString();
    ostk::core::utils::Print::Line(anOutputStream)
        << "Propagation duration:" << (getEndInstant() - getStartInstant()).toString();

    if (this->segmentType == Segment::Type::Maneuver)
    {
        ostk::core::utils::Print::Line(anOutputStream) << "Initial mass:" << getInitialMass().toString();
        ostk::core::utils::Print::Line(anOutputStream) << "Final mass:" << getFinalMass().toString();
        ostk::core::utils::Print::Line(anOutputStream) << "Total mass consumed:" << computeDeltaMass().toString();
        for (const auto& maneuverInterval : this->maneuverIntervals)
        {
            ostk::core::utils::Print::Line(anOutputStream) << "Maneuver interval:" << maneuverInterval.toString();
        }
    }

    if (displayDecorator)
    {
        ostk::core::utils::Print::Footer(anOutputStream);
    }
}

std::ostream& operator<<(std::ostream& anOutputStream, const Segment::Solution& aSolution)
{
    aSolution.print(anOutputStream);

    return anOutputStream;
}

Segment::Segment(
    const String& aName,
    const Segment::Type& aType,
    const Shared<EventCondition>& anEventConditionSPtr,
    const Array<Shared<Dynamics>>& aFreeDynamicsArray,
    const Shared<Thruster>& aThrusterDynamics,
    const NumericalSolver& aNumericalSolver,
    const std::optional<ManeuverConstraints>& aManeuverConstraints
)
    : name_(aName),
      type_(aType),
      eventCondition_(anEventConditionSPtr),
      freeDynamicsArray_(aFreeDynamicsArray),
      thrusterDynamicsSPtr_(aThrusterDynamics),
      numericalSolver_(aNumericalSolver),
      maneuverConstraints_(aManeuverConstraints)
{
    if (eventCondition_ == nullptr)
    {
        throw ostk::core::error::runtime::Undefined("Event condition");
    }

    if (freeDynamicsArray_.isEmpty())
    {
        throw ostk::core::error::runtime::Undefined("Coast dynamics");
    }

    if (type_ == Segment::Type::Coast && thrusterDynamicsSPtr_ != nullptr)
    {
        throw ostk::core::error::runtime::Wrong("Thruster dynamics", "Coast segment cannot have thruster dynamics.");
    }

    if (type_ == Segment::Type::Maneuver && thrusterDynamicsSPtr_ == nullptr)
    {
        throw ostk::core::error::runtime::Wrong("Thruster dynamics", "Maneuver segment must have thruster dynamics.");
    }

    // Check that coast dynamics doesn't contain any Thruster dynamics
    for (const Shared<Dynamics>& dynamic : freeDynamicsArray_)
    {
        const Shared<Thruster> candidateThruster = std::dynamic_pointer_cast<Thruster>(dynamic);
        if (candidateThruster != nullptr)
        {
            throw ostk::core::error::runtime::Wrong(
                "Coast dynamics", "Coast dynamics array cannot contain Thruster dynamics."
            );
        }
    }
}

std::ostream& operator<<(std::ostream& anOutputStream, const Segment& aSegment)
{
    aSegment.print(anOutputStream);

    return anOutputStream;
}

const String& Segment::getName() const
{
    return name_;
}

const Shared<EventCondition>& Segment::getEventCondition() const
{
    return eventCondition_;
}

Array<Shared<Dynamics>> Segment::getDynamics() const
{
    Array<Shared<Dynamics>> allDynamics = freeDynamicsArray_;
    if (thrusterDynamicsSPtr_ != nullptr)
    {
        allDynamics.add(thrusterDynamicsSPtr_);
    }
    return allDynamics;
}

const Array<Shared<Dynamics>>& Segment::getFreeDynamics() const
{
    return freeDynamicsArray_;
}

const NumericalSolver& Segment::getNumericalSolver() const
{
    return numericalSolver_;
}

Segment::Type Segment::getType() const
{
    return type_;
}

const Shared<Thruster>& Segment::getThrusterDynamics() const
{
    if (type_ == Segment::Type::Coast)
    {
        throw ostk::core::error::RuntimeError("Coast segment does not have thruster dynamics.");
    }
    return thrusterDynamicsSPtr_;
}

const std::optional<Segment::ManeuverConstraints>& Segment::getManeuverConstraints() const
{
    return maneuverConstraints_;
}

Segment::Solution Segment::solve(
    const State& aState, const Duration& maximumPropagationDuration, const Array<Interval>& previousManeuverIntervals
) const
{
    // Sort the previous maneuver intervals
    const Array<Interval> sortedPreviousManeuverIntervals = Interval::Sort(previousManeuverIntervals);

    // Check that inputs are not ill-posed
    for (const Interval& previousManeuverInterval : sortedPreviousManeuverIntervals)
    {
        if (previousManeuverInterval.getEnd() > aState.getInstant())
        {
            throw ostk::core::error::RuntimeError(String::Format(
                "All maneuver intervals must be before the initial state instant. Maneuver interval [{}] ends "
                "after "
                "the initial state instant.",
                previousManeuverInterval.toString()
            ));
        }
    }

    if (type_ == Segment::Type::Coast)
    {
        return solveCoast_(aState, aState.getInstant() + maximumPropagationDuration);
    }

    // A maneuver segment without maneuver constraints is solved as if no constraint was defined
    const ManeuverConstraints maneuverConstraints = maneuverConstraints_.value_or(ManeuverConstraints());

    // We must solve maneuver by maneuver to get the exact maneuver start and stop times
    Array<State> segmentStates = {aState};
    Array<Interval> acceptedManeuverIntervals = Array<Interval>::Empty();

    // Running "last" maneuver interval for minimum separation: start from last of initial intervals if any
    std::optional<Interval> previousManeuverInterval =
        sortedPreviousManeuverIntervals.isEmpty() ? std::nullopt
                                                  : std::make_optional(sortedPreviousManeuverIntervals.getLast());

    // Helper lambda to build a thruster dynamics that only thrusts within the given interval
    const Shared<Thruster> segmentThrusterDynamics = this->getThrusterDynamics();
    const Shared<const GuidanceLaw> originalGuidanceLaw = segmentThrusterDynamics->getGuidanceLaw();

    const auto buildThrusterDynamicsWithinInterval =
        [&originalGuidanceLaw, &segmentThrusterDynamics](const Interval& aManeuverInterval) -> Shared<Thruster>
    {
        const Shared<CompositeGuidanceLaw> compositeGuidanceLaw = std::make_shared<CompositeGuidanceLaw>();
        compositeGuidanceLaw->addGuidanceLaw(originalGuidanceLaw, aManeuverInterval);

        return std::make_shared<Thruster>(
            segmentThrusterDynamics->getSatelliteSystem(), compositeGuidanceLaw, segmentThrusterDynamics->getName()
        );
    };

    bool segmentConditionIsSatisfied = eventCondition_->isSatisfied(aState, aState);

    // Helper lambda to solve a coast segment and update segmentStates
    const Instant maximumInstant = aState.getInstant() + maximumPropagationDuration;
    const auto solveAndAcceptCoast = [&](const Instant& endInstant) -> bool
    {
        const State& lastState = segmentStates.getLast();
        const Segment::Solution coastSegmentSolution = solveCoast_(lastState, std::min(endInstant, maximumInstant));

        segmentStates.add(Array<State>(coastSegmentSolution.states.begin() + 1, coastSegmentSolution.states.end()));

        segmentConditionIsSatisfied = coastSegmentSolution.conditionIsSatisfied;

        return segmentConditionIsSatisfied;
    };

    // Helper lambda to get the maneuver intervals that might influence the maximum duty cycle constraint of a candidate
    // maneuver starting at the provided instant
    const auto getManeuverIntervalsToConsiderForDutyCycle = [&](const Instant& aCandidateManeuverStart
                                                            ) -> Array<Interval>
    {
        const Instant dutyCycleInfluenceCutoff = aCandidateManeuverStart - maneuverConstraints.maximumDutyCycle->second;

        Array<Interval> maneuverIntervals = Array<Interval>::Empty();

        for (const Array<Interval>& intervals : {sortedPreviousManeuverIntervals, acceptedManeuverIntervals})
        {
            for (const Interval& interval : intervals)
            {
                if (interval.getEnd() >= dutyCycleInfluenceCutoff)
                {
                    maneuverIntervals.add(interval);
                }
            }
        }

        return maneuverIntervals;
    };

    // Step size used to discretize the search space to find a maneuver interval compliant with the maximum duty cycle.
    static const Duration dutyCycleSearchStepSize = Duration::Seconds(10.0);

    // Helper lambda to find the earliest (and then longest) chunk of a candidate maneuver that complies with the
    // maximum duty cycle, if any.
    const auto findDutyCycleCompliantChunk = [&](const Interval& candidateManeuverInterval,
                                                 const Array<Interval>& previousManeuverIntervalsToConsiderForDutyCycle
                                             ) -> std::optional<Interval>
    {
        const Duration& maximumManeuverDuration = maneuverConstraints.maximumManeuverDurationAndStrategy->first;

        // Discretize using dutyCycleSearchStepSize and try different candidate maneuvers, whilst:
        // - keeping the start time as close as possible to the original start time
        // - maximizing the duration
        //
        // Example:
        //    (previous maneuvers)                 (candidate maneuver)
        // --|***|----|************|-----------|****************************|
        //
        //                                      Candidate 1
        //                         duration = min(numerator, original duration)
        // --|***|----|************|-----------|************|         [REJECTED]
        //
        //                                    Candidate 2
        //                                 duration -= stepSize
        // --|***|----|************|-----------|********|             [REJECTED]
        //
        //                                   Candidate 3
        //                                 duration -= stepSize
        // --|***|----|************|-----------|****|                 [REJECTED]
        //
        //
        //                      (shift start time by stepSzie)
        //
        //
        //                                      Candidate 1
        //                         duration = min(numerator, original end - new start)
        // --|***|----|************|---------------|************|         [REJECTED]
        //
        //                                    Candidate 2
        //                                 duration -= stepSize
        // --|***|----|************|---------------|********|             [REJECTED]
        //
        //                                   Candidate 3
        //                                 duration -= stepSize
        // --|***|----|************|---------------|****|                 [ACCEPTED]
        const auto isDutyCycleCompliant = [&](const Interval& anInterval) -> bool
        {
            return maneuverConstraints.intervalHasValidMaximumDutyCycle(
                anInterval, previousManeuverIntervalsToConsiderForDutyCycle
            );
        };

        const Duration minimumDuration = maneuverConstraints.minimumDuration.value_or(Duration::Nanoseconds(1.0));

        for (Instant start = candidateManeuverInterval.getStart(); start < candidateManeuverInterval.getEnd();
             start += dutyCycleSearchStepSize)
        {
            const Duration longestDuration =
                std::min(candidateManeuverInterval.getEnd() - start, maximumManeuverDuration);

            if (longestDuration < minimumDuration)
            {
                continue;
            }

            // For a given start, the maneuvering time within the duty cycle window never decreases with the maneuver
            // duration: if the shortest duration is not compliant, none is.
            Duration shortestDuration = longestDuration;
            while (shortestDuration - dutyCycleSearchStepSize >= minimumDuration)
            {
                shortestDuration -= dutyCycleSearchStepSize;
            }

            if (!isDutyCycleCompliant(Interval::Closed(start, start + shortestDuration)))
            {
                continue;
            }

            for (Duration duration = longestDuration; duration >= minimumDuration; duration -= dutyCycleSearchStepSize)
            {
                const Interval chunk = Interval::Closed(start, start + duration);

                if (isDutyCycleCompliant(chunk))
                {
                    return chunk;
                }
            }
        }

        return std::nullopt;
    };

    // Helper lambda to limit how far a candidate maneuver has to be solved for, with the "Chunk" strategy and a duty
    // cycle constraint.
    //
    // The earliest compliant chunk is the same for all candidate maneuvers that end after its start plus the maximum
    // maneuver duration, so there is no need to find out when exactly the thrust turns off beyond that instant.
    const auto limitDutyCycleSolutionInstant = [&](const Instant& aCandidateManeuverStart,
                                                   const Instant& anEndInstant) -> Instant
    {
        const Array<Interval> previousIntervals = getManeuverIntervalsToConsiderForDutyCycle(aCandidateManeuverStart);

        for (const Interval& previousInterval : previousIntervals)
        {
            // Leave it to the duty cycle check to report this, if the candidate maneuver gets that far
            if (previousInterval.getEnd() >= aCandidateManeuverStart)
            {
                return anEndInstant;
            }
        }

        const std::optional<Interval> chunk =
            findDutyCycleCompliantChunk(Interval::Closed(aCandidateManeuverStart, anEndInstant), previousIntervals);

        if (!chunk.has_value())
        {
            return anEndInstant;
        }

        // The solver shortens its last steps to land on the end instant, and derives its maximum step size from the
        // duration to solve for. Margins are taken for neither to alter the steps up to the limit, such that a thrust
        // arc that ends before it is solved identically.
        const Instant limit = chunk->getStart() + maneuverConstraints.maximumManeuverDurationAndStrategy->first +
                              Duration::Seconds(maximumToggleStepSize_s);
        const Instant minimumEndInstant =
            aCandidateManeuverStart + Duration::Seconds(maximumToggleStepSize_s * minimumToggleStepCount);

        return std::min(std::max(limit, minimumEndInstant), anEndInstant);
    };

    // Helper lambda to solve a single maneuver and extract results
    const auto solveSingleManeuver = [&](const Shared<Thruster>& thrusterDynamics
                                     ) -> std::pair<Segment::Solution, std::optional<FlightManeuver>>
    {
        const State& lastState = segmentStates.getLast();
        const Segment::Solution coastSolution = solveUntilThrusterOn_(lastState, maximumInstant, thrusterDynamics);

        // The segment condition is satisfied, or the maximum instant is reached, before the thruster turns on
        if (coastSolution.conditionIsSatisfied || coastSolution.states.getLast().getInstant() >= maximumInstant)
        {
            return {coastSolution, std::nullopt};
        }

        // Only adding the coast states after the early return above, otherwise, the caller to this
        // function will append them a second time.
        segmentStates.add(Array<State>(coastSolution.states.begin() + 1, coastSolution.states.end()));

        Instant maximumManeuverSolutionInstant = maximumInstant;

        // Performance when considering a maximum maneuver duration constraint for the "Chunk" strategy
        // can be optimized by eliminating redundant solver iterations and unnecessary trimming.
        if (maneuverConstraints.maximumManeuverDurationAndStrategy.has_value() &&
            maneuverConstraints.maximumManeuverDurationAndStrategy->second ==
                MaximumManeuverDurationViolationStrategy::Chunk)
        {
            // If there is no duty cycle constraint, we can safely stop maneuvering after the maximum duration.
            //
            // |*********************************************************************| (Potential maneuver)
            // |<-- maximum duration -->|  (No need to solve beyond this point)
            Duration optimizedTriming = maneuverConstraints.maximumManeuverDurationAndStrategy->first;

            // However, if the duty cycle constraint is defined, we extend beyond the maximum duration, all the
            // way to the denominator, to give the solver a chance to shift the chunk forward in time.
            //
            // |*********************************************************************| (Potential maneuver)
            // |<------------ denominator ----------->|  (No need to solve beyond this point)
            //
            // This gives enough room for the chunk strategy to allocate a duty-cycle compliant maneuver, e.g.:
            // |************| (Rejected chunk)
            //           |************| (Rejected chunk)
            //                 |************| (Accepted chunk)
            if (maneuverConstraints.maximumDutyCycle.has_value())
            {
                optimizedTriming = maneuverConstraints.maximumDutyCycle->second;
            }

            const Instant maneuverStart = segmentStates.getLast().getInstant();

            maximumManeuverSolutionInstant = std::min(maneuverStart + optimizedTriming, maximumManeuverSolutionInstant);

            if (maneuverConstraints.maximumDutyCycle.has_value())
            {
                maximumManeuverSolutionInstant =
                    limitDutyCycleSolutionInstant(maneuverStart, maximumManeuverSolutionInstant);
            }
        }

        const Segment::Solution maneuverSolution =
            solveUntilThrusterOff_(segmentStates.getLast(), maximumManeuverSolutionInstant, thrusterDynamics);

        if (maneuverSolution.states.getSize() < 2)
        {
            return {maneuverSolution, std::nullopt};
        }

        // Note: the maneuver is extracted even if the thrust arc is made of very few states (i.e. if it is shorter
        // than an integration step), so that it is subjected to the maneuver constraints like any other maneuver.
        const Array<FlightManeuver> maneuvers = maneuverSolution.extractManeuvers(aState.getFrame());

        if (maneuvers.isEmpty())
        {
            return {maneuverSolution, std::nullopt};
        }

        return {maneuverSolution, maneuvers.getFirst()};
    };

    const auto constructLOFCompliantManeuverSolution = [&](const Segment::Solution& maneuverSolution,
                                                           const FlightManeuver& maneuver) -> Segment::Solution
    {
        if (!maneuverConstraints.constantLocalOrbitalFrameEnforcement.has_value())
        {
            return maneuverSolution;
        }

        return constructLOFCompliantManeuverSolution_(segmentStates.getLast(), maneuver);
    };

    // This is necessary for scenarios where we have a variable attitude guidance law that produces a maneuver (t0, tf)
    // which is then modified into a constant attitude guidance law maneuver.
    // When the next maneuver is solved for, the variable attitude guidance law might produce a thrust at tf because the
    // position velocity state at tf is now different, because it has been propagated with the constant thrust dynamics.
    // This is mostly required for the case that we have no minimum maneuver separation constraint.
    static const Duration shortManeuverThreshold = Duration::Seconds(5.0);

    // This is used to increase the coast duration after a short maneuver, in the case that we are doing several short
    // maneuvers in a row. This is reset when a maneuver has been accepted.
    Size multiplier = 1;

    // Helper lambda to accept a maneuver solution, updating segmentStates and segmentCompositeGuidanceLaw
    // It also updates the last maneuver interval and adds the interval to acceptedManeuverIntervals
    const Shared<CompositeGuidanceLaw> segmentCompositeGuidanceLaw = std::make_shared<CompositeGuidanceLaw>();
    const auto acceptManeuver = [&](const Segment::Solution& maneuverSolution, const FlightManeuver& maneuver) -> void
    {
        segmentStates.add(Array<State>(maneuverSolution.states.begin() + 1, maneuverSolution.states.end()));

        segmentConditionIsSatisfied = maneuverSolution.conditionIsSatisfied;

        previousManeuverInterval = maneuver.getInterval();

        // Track the accepted maneuver interval for explicit maneuver extraction
        acceptedManeuverIntervals.add(previousManeuverInterval.value());

        // Reset the multiplier to 1, as we have accepted a maneuver
        multiplier = 1;

        segmentCompositeGuidanceLaw->addGuidanceLaw(
            maneuverSolution.getThrusterDynamics()->getGuidanceLaw(), previousManeuverInterval.value()
        );
    };

    // helper lambda to solve and accept a constant-lof maneuver
    const auto solveAndAcceptConstantLofManeuver = [&](const Interval& validManeuverInterval) -> bool
    {
        const Shared<Thruster> slicedThruster = buildThrusterDynamicsWithinInterval(validManeuverInterval);
        const Segment::Solution maneuverSolution =
            solveManeuverForInterval_(segmentStates.getLast(), slicedThruster, validManeuverInterval);
        const FlightManeuver validManeuver = maneuverSolution.extractManeuvers(aState.getFrame()).getFirst();
        const Segment::Solution maneuverLOFCompliantSolution =
            constructLOFCompliantManeuverSolution(maneuverSolution, validManeuver);

        acceptManeuver(maneuverLOFCompliantSolution, validManeuver);

        return maneuverLOFCompliantSolution.conditionIsSatisfied;
    };

    // Helper lambda to handle maximum duty cycle violation strategies, returning true if the segment condition is
    // satisfied. It also updates the segment states and the guidance law if the maneuver is accepted.
    const auto handleMaximumDutyCycleViolation =
        [&](const Interval& candidateManeuverInterval,
            const Array<Interval>& previousManeuverIntervalsToConsiderForDutyCycle) -> bool
    {
        // The maximum maneuver duration is always defined when the maximum duty cycle is defined
        const Duration& maximumManeuverDuration = maneuverConstraints.maximumManeuverDurationAndStrategy->first;

        const Duration& stepSize = dutyCycleSearchStepSize;
        switch (maneuverConstraints.maximumManeuverDurationAndStrategy->second)
        {
            case MaximumManeuverDurationViolationStrategy::Fail:
            {
                throw ostk::core::error::RuntimeError(
                    "Maneuver duty cycle exceeds maximum maneuver duty cycle constraint, change the maximum maneuver "
                    "duration strategy to prevent the Sequence from failing."
                );
            }

            case MaximumManeuverDurationViolationStrategy::Skip:
            {
                return solveAndAcceptCoast(candidateManeuverInterval.getEnd());
            }

            case MaximumManeuverDurationViolationStrategy::TruncateEnd:
            {
                // Discretize using stepSize and try different candidate maneuvers, whilst:
                // - keeping the start time
                // - maximizing the duration
                //
                // Example:
                //    (previous maneuvers)               (candidate maneuver)
                // --|***|----|************|-----------|*********************|
                //
                //                                      Candidate 1
                //                         duration = min(numerator, original duration)
                // --|***|----|************|-----------|************|         [REJECTED]
                //
                //                                    Candidate 2
                //                                 duration -= stepSize
                // --|***|----|************|-----------|********|             [REJECTED]
                //
                //                                   Candidate 3
                //                                 duration -= stepSize
                // --|***|----|************|-----------|****|                 [ACCEPTED]
                Duration newDuration = std::min(candidateManeuverInterval.getDuration(), maximumManeuverDuration);

                while (newDuration > Duration::Zero())
                {
                    const Interval newCandidateManeuverInterval = Interval::Closed(
                        candidateManeuverInterval.getStart(), candidateManeuverInterval.getStart() + newDuration
                    );

                    if (!maneuverConstraints.intervalHasValidMinimumDuration(newCandidateManeuverInterval))
                    {
                        break;
                    }

                    if (maneuverConstraints.intervalHasValidMaximumDutyCycle(
                            newCandidateManeuverInterval, previousManeuverIntervalsToConsiderForDutyCycle
                        ))
                    {
                        const bool conditionIsSatisfied =
                            solveAndAcceptConstantLofManeuver(newCandidateManeuverInterval);

                        if (conditionIsSatisfied)
                        {
                            return true;
                        }

                        return solveAndAcceptCoast(candidateManeuverInterval.getEnd());
                    }

                    newDuration -= stepSize;
                }

                // Could not find a valid maneuver interval, skip
                return solveAndAcceptCoast(candidateManeuverInterval.getEnd());
            }

            case MaximumManeuverDurationViolationStrategy::TruncateStart:
            {
                // Discretize using stepSize and try different candidate maneuvers, whilst:
                // - keeping the end time
                // - maximizing the duration
                //
                // Example:
                //    (previous maneuvers)               (candidate maneuver)
                // --|***|----|************|-----------|*********************|
                //
                //                                               Candidate 1
                //                              duration = min(numerator, original duration)
                // --|***|----|************|--------------------|************|         [REJECTED]
                //
                //                                                  Candidate 2
                //                                             duration -= stepSize
                // --|***|----|************|------------------------|********|         [REJECTED]
                //
                //                                                    Candidate 3
                //                                              duration -= stepSize
                // --|***|----|************|----------------------------|****|         [ACCEPTED]
                Duration newDuration = std::min(candidateManeuverInterval.getDuration(), maximumManeuverDuration);

                while (newDuration > Duration::Zero())
                {
                    const Interval newCandidateManeuverInterval = Interval::Closed(
                        candidateManeuverInterval.getEnd() - newDuration, candidateManeuverInterval.getEnd()
                    );

                    if (!maneuverConstraints.intervalHasValidMinimumDuration(newCandidateManeuverInterval))
                    {
                        break;
                    }

                    if (maneuverConstraints.intervalHasValidMaximumDutyCycle(
                            newCandidateManeuverInterval, previousManeuverIntervalsToConsiderForDutyCycle
                        ))
                    {
                        return solveAndAcceptConstantLofManeuver(newCandidateManeuverInterval);
                    }

                    newDuration -= stepSize;
                }

                // Could not find a valid maneuver interval, skip
                return solveAndAcceptCoast(candidateManeuverInterval.getEnd());
            }

            case MaximumManeuverDurationViolationStrategy::Center:
            {
                // Discretize using stepSize and try different candidate maneuvers, whilst:
                // - keeping the central time
                // - maximizing the duration
                //
                // Example:
                //    (previous maneuvers)               (candidate maneuver)
                // --|***|----|************|-----------|*********************|
                //
                //                                           Candidate 1
                //                             duration = min(numerator, original duration)
                // --|***|----|************|--------------|************|           [REJECTED]
                //
                //                                           Candidate 2
                //                                      duration -= stepSize
                // --|***|----|************|-----------------|*******|             [REJECTED]
                //
                //                                          Candidate 3
                //                                      duration -= stepSize
                // --|***|----|************|-------------------|***|               [ACCEPTED]
                Duration newDuration = std::min(candidateManeuverInterval.getDuration(), maximumManeuverDuration);

                while (newDuration > Duration::Zero())
                {
                    const Interval newCandidateManeuverInterval =
                        Interval::Centered(candidateManeuverInterval.getCenter(), newDuration, Interval::Type::Closed);

                    if (!maneuverConstraints.intervalHasValidMinimumDuration(newCandidateManeuverInterval))
                    {
                        break;
                    }

                    if (maneuverConstraints.intervalHasValidMaximumDutyCycle(
                            newCandidateManeuverInterval, previousManeuverIntervalsToConsiderForDutyCycle
                        ))
                    {
                        const bool conditionIsSatisfied =
                            solveAndAcceptConstantLofManeuver(newCandidateManeuverInterval);

                        if (conditionIsSatisfied)
                        {
                            return true;
                        }

                        return solveAndAcceptCoast(candidateManeuverInterval.getEnd());
                    }

                    newDuration -= stepSize;
                }

                // Could not find a valid maneuver interval, skip
                return solveAndAcceptCoast(candidateManeuverInterval.getEnd());
            }

            case MaximumManeuverDurationViolationStrategy::Chunk:
            {
                const std::optional<Interval> chunk = findDutyCycleCompliantChunk(
                    candidateManeuverInterval, previousManeuverIntervalsToConsiderForDutyCycle
                );

                if (chunk.has_value())
                {
                    return solveAndAcceptConstantLofManeuver(chunk.value());
                }

                // Could not find a valid maneuver interval, skip
                return solveAndAcceptCoast(candidateManeuverInterval.getEnd());
            }

            default:
            {
                throw ostk::core::error::runtime::ToBeImplemented("Maximum maneuver duration strategy");
            }
        }
    };

    // Helper lambda to handle maximum duration violation strategies, returning true if the segment
    // condition is satisfied. It also updates the segment states and the guidance law if the
    // maneuver is accepted.
    const auto handleMaximumDurationViolation = [&](const Interval& candidateManeuverInterval) -> bool
    {
        const Duration& maximumManeuverDuration = maneuverConstraints.maximumManeuverDurationAndStrategy->first;

        switch (maneuverConstraints.maximumManeuverDurationAndStrategy->second)
        {
            case MaximumManeuverDurationViolationStrategy::Fail:
            {
                throw ostk::core::error::RuntimeError(
                    "Maneuver duration exceeds maximum maneuver duration constraint, change the "
                    "maximum maneuver "
                    "duration strategy to prevent the Sequence from failing."
                );
            }

            case MaximumManeuverDurationViolationStrategy::Skip:
            {
                return solveAndAcceptCoast(candidateManeuverInterval.getEnd());
            }

            case MaximumManeuverDurationViolationStrategy::TruncateEnd:
            {
                const Interval validManeuverInterval = Interval::Closed(
                    candidateManeuverInterval.getStart(), candidateManeuverInterval.getStart() + maximumManeuverDuration
                );

                const bool conditionIsSatisfied = solveAndAcceptConstantLofManeuver(validManeuverInterval);

                if (conditionIsSatisfied)
                {
                    return true;
                }

                return solveAndAcceptCoast(candidateManeuverInterval.getEnd());
            }

            case MaximumManeuverDurationViolationStrategy::TruncateStart:
            {
                const Interval validManeuverInterval = Interval::Closed(
                    candidateManeuverInterval.getEnd() - maximumManeuverDuration, candidateManeuverInterval.getEnd()
                );

                return solveAndAcceptConstantLofManeuver(validManeuverInterval);
            }

            case MaximumManeuverDurationViolationStrategy::Center:
            {
                const Interval validManeuverInterval = Interval::Centered(
                    candidateManeuverInterval.getCenter(), maximumManeuverDuration, Interval::Type::Closed
                );

                const bool conditionIsSatisfied = solveAndAcceptConstantLofManeuver(validManeuverInterval);

                if (conditionIsSatisfied)
                {
                    return true;
                }

                return solveAndAcceptCoast(candidateManeuverInterval.getEnd());
            }

            case MaximumManeuverDurationViolationStrategy::Chunk:
            {
                const Interval validManeuverInterval = Interval::Closed(
                    candidateManeuverInterval.getStart(), candidateManeuverInterval.getStart() + maximumManeuverDuration
                );

                return solveAndAcceptConstantLofManeuver(validManeuverInterval);
            }

            default:
            {
                throw ostk::core::error::runtime::ToBeImplemented("Maximum maneuver duration strategy");
            }
        }
    };

    // Main loop: solve maneuver by maneuver, applying constraints
    while (segmentStates.getLast().getInstant() < maximumInstant && !segmentConditionIsSatisfied)
    {
        // Check minimum maneuver separation constraint from previous maneuver
        if (maneuverConstraints.minimumSeparation.has_value() && previousManeuverInterval.has_value())
        {
            const Instant endInstant =
                previousManeuverInterval->getEnd() + maneuverConstraints.minimumSeparation.value();

            // No need to coast if we are already past the minimum separation target
            if (segmentStates.getLast().getInstant() < endInstant)
            {
                if (solveAndAcceptCoast(endInstant))
                {
                    break;
                }
            }
        }

        const auto [maneuverSubSegmentSolution, subsegmentManeuver] = solveSingleManeuver(segmentThrusterDynamics);

        // No maneuvers found
        if (!subsegmentManeuver.has_value())
        {
            // The thruster never turned on: add the coast states
            if (maneuverSubSegmentSolution.segmentType == Segment::Type::Coast)
            {
                segmentStates.add(
                    Array<State>(maneuverSubSegmentSolution.states.begin() + 1, maneuverSubSegmentSolution.states.end())
                );
                segmentConditionIsSatisfied = maneuverSubSegmentSolution.conditionIsSatisfied;

                continue;
            }

            // The thruster turned on, but no maneuver could be extracted from the thrust arc. Coast through it
            // instead of adding its (thrusting) states, as all thrust in the segment solution must belong to an
            // accepted maneuver. A small buffer is added to a zero duration arc for the segment to advance.
            Instant instantToCoastTo = maneuverSubSegmentSolution.states.getLast().getInstant();

            if (instantToCoastTo <= segmentStates.getLast().getInstant())
            {
                instantToCoastTo = segmentStates.getLast().getInstant() + Duration::Seconds(1.0);
            }

            segmentConditionIsSatisfied = solveAndAcceptCoast(instantToCoastTo);

            continue;
        }

        const Interval candidateManeuverInterval = subsegmentManeuver->getInterval();

        if (candidateManeuverInterval.getDuration() < shortManeuverThreshold)
        {
            segmentConditionIsSatisfied =
                solveAndAcceptCoast(candidateManeuverInterval.getEnd() + shortManeuverThreshold * multiplier);

            // Increment the multiplier for each time we skip a short maneuver
            ++multiplier;

            continue;
        }

        // Check minimum maneuver duration constraint
        if (!maneuverConstraints.intervalHasValidMinimumDuration(candidateManeuverInterval))
        {
            // The extracted maneuver might be a single-point maneuver. This happens as the maneuver
            // window might have been small enough (see note below) for the propagator to only step
            // inside it once. Producing a single-point acceleration block and thus a zero duration
            // Maneuver.
            //
            // In order for the segment to advance, and not get stuck at the single-point maneuver
            // time, we add a small buffer to the end of the maneuver interval.
            //
            // Note: maneuver windows might end up being very small, especially when using
            // state-dependent guidance laws (e.g. Q-Law) in combination with maneuvering
            // constraints (e.g. minimum maneuver duration). An originally short maneuver is
            // filtered out as it doesn't meet the minimum duration constraint. The satellite will
            // coast until the end of the original manevuer and then check for the next maneuver.
            // The guidance law might still produce a yet smaller maneuver (since the satellite
            // might still be at an optimum orbit location), which again gets filtered out. This
            // process continues until the maneuver is finally skipped.
            Instant instantToCoastTo = candidateManeuverInterval.getEnd();

            if (candidateManeuverInterval.getDuration().isZero())
            {
                instantToCoastTo += Duration::Seconds(1.0);
            }

            segmentConditionIsSatisfied = solveAndAcceptCoast(instantToCoastTo);

            continue;
        }

        // Check maximum duty cycle constraint (which also considers the maximum maneuver duration constraint)
        if (maneuverConstraints.maximumDutyCycle.has_value())
        {
            // Create an array of maneuver intervals that might influence the maximum duty cycle constraint
            const Array<Interval> previousManeuverIntervalsToConsiderForDutyCycle =
                getManeuverIntervalsToConsiderForDutyCycle(candidateManeuverInterval.getStart());

            // Now, handle the maximum duty cycle constraint
            if (!maneuverConstraints.intervalHasValidMaximumDutyCycle(
                    candidateManeuverInterval, previousManeuverIntervalsToConsiderForDutyCycle
                ))
            {
                segmentConditionIsSatisfied = handleMaximumDutyCycleViolation(
                    candidateManeuverInterval, previousManeuverIntervalsToConsiderForDutyCycle
                );

                continue;
            }
        }

        // Check maximum maneuver duration constraint
        if (!maneuverConstraints.intervalHasValidMaximumDuration(candidateManeuverInterval))
        {
            segmentConditionIsSatisfied = handleMaximumDurationViolation(candidateManeuverInterval);

            continue;
        }

        // Candidate maneuver passed all constraints - accept it
        if (maneuverConstraints.constantLocalOrbitalFrameEnforcement.has_value())
        {
            const Segment::Solution maneuverLOFCompliantSolution =
                constructLOFCompliantManeuverSolution(maneuverSubSegmentSolution, subsegmentManeuver.value());

            acceptManeuver(maneuverLOFCompliantSolution, subsegmentManeuver.value());

            continue;
        }

        // Re-solve the candidate maneuver with the ungated guidance law over its interval. The (gated) guidance law
        // can switch the thrust off within an integration step without the thrust toggle condition detecting it, in
        // which case the candidate maneuver solution consumes less propellant than its (extracted) maneuver.
        segmentConditionIsSatisfied = solveAndAcceptConstantLofManeuver(candidateManeuverInterval);
    }

    // Build final solution
    Array<Shared<Dynamics>> segmentDynamics = freeDynamicsArray_;

    segmentDynamics.add(std::make_shared<Thruster>(
        this->getThrusterDynamics()->getSatelliteSystem(),
        segmentCompositeGuidanceLaw,
        this->getThrusterDynamics()->getName() + " (Maneuvering Constraints)"
    ));

    return Segment::Solution(
        name_,
        segmentDynamics,
        segmentStates,
        segmentConditionIsSatisfied,
        Segment::Type::Maneuver,
        acceptedManeuverIntervals
    );
}

void Segment::print(std::ostream& anOutputStream, bool displayDecorator) const
{
    if (displayDecorator)
    {
        ostk::core::utils::Print::Header(anOutputStream, "Segment");
    }

    ostk::core::utils::Print::Line(anOutputStream) << "Name:" << name_;
    ostk::core::utils::Print::Line(anOutputStream) << "Type:" << (type_ == Segment::Type::Coast ? "Coast" : "Maneuver");
    ostk::core::utils::Print::Separator(anOutputStream, "Event Condition");
    eventCondition_->print(anOutputStream, false);
    ostk::core::utils::Print::Line(anOutputStream);

    ostk::core::utils::Print::Separator(anOutputStream, "Dynamics");
    for (const auto& dynamics : freeDynamicsArray_)
    {
        dynamics->print(anOutputStream, false);
    }
    if (thrusterDynamicsSPtr_ != nullptr)
    {
        thrusterDynamicsSPtr_->print(anOutputStream, false);
    }
    ostk::core::utils::Print::Line(anOutputStream);

    ostk::core::utils::Print::Separator(anOutputStream, "Numerical Solver");
    numericalSolver_.print(anOutputStream, false);

    if (displayDecorator)
    {
        ostk::core::utils::Print::Footer(anOutputStream);
    }
}

Segment Segment::Coast(
    const String& aName,
    const Shared<EventCondition>& anEventConditionSPtr,
    const Array<Shared<Dynamics>>& aDynamicsArray,
    const NumericalSolver& aNumericalSolver
)
{
    return {
        aName,
        Segment::Type::Coast,
        anEventConditionSPtr,
        aDynamicsArray,
        nullptr,
        aNumericalSolver,
        std::nullopt,
    };
}

Segment Segment::Maneuver(
    const String& aName,
    const Shared<EventCondition>& anEventConditionSPtr,
    const Shared<Thruster>& aThrusterDynamics,
    const Array<Shared<Dynamics>>& aDynamicsArray,
    const NumericalSolver& aNumericalSolver,
    const std::optional<ManeuverConstraints>& aManeuverConstraints
)
{
    return {
        aName,
        Segment::Type::Maneuver,
        anEventConditionSPtr,
        aDynamicsArray,
        aThrusterDynamics,
        aNumericalSolver,
        aManeuverConstraints,
    };
}

Segment::Solution Segment::solveWithDynamics_(
    const State& aState,
    const Instant& anEndInstant,
    const Array<Shared<Dynamics>>& aDynamicsArray,
    const Shared<EventCondition>& anEventCondition,
    const bool& limitMaxStepSize
) const
{
    // Use a solver with a max step size to ensure the integrator doesn't overshoot the thrust-on
    // boundary. The thrust toggle condition is a step function that can be missed entirely if the
    // adaptive stepper takes a step larger than the thrust window.
    NumericalSolver numericalSolver = numericalSolver_;
    if (limitMaxStepSize)
    {
        double maxStepSize = std::min(
            maximumToggleStepSize_s, (anEndInstant - aState.getInstant()).inSeconds() / minimumToggleStepCount
        );
        const std::optional<double> originalMaxStepSize = numericalSolver_.getMaxStepSize();
        if (originalMaxStepSize.has_value())
        {
            maxStepSize = std::min(maxStepSize, originalMaxStepSize.value());
        }
        numericalSolver.setMaxStepSize(maxStepSize);
    }

    const Propagator propagator = {
        numericalSolver,
        aDynamicsArray,
    };

    const NumericalSolver::ConditionSolution conditionSolution =
        propagator.calculateStateToCondition(aState, anEndInstant, *anEventCondition);

    // Expand states based on input state
    const StateBuilder stateBuilder = {aState};

    Array<State> states = Array<State>::Empty();
    states.reserve(propagator.getNumericalSolver().getObservedStates().getSize());

    for (const State& state : propagator.getNumericalSolver().getObservedStates())
    {
        states.add(stateBuilder.expand(state.inFrame(aState.getFrame()), aState));
    }

    return {
        name_,
        aDynamicsArray,
        states,
        conditionSolution.conditionIsSatisfied,
        type_,
    };
}

Array<State> Segment::propagateWithDynamics_(
    const State& aState, const Instant& anEndInstant, const Array<Shared<Dynamics>>& aDynamicsArray
) const
{
    const Propagator propagator = {
        numericalSolver_,
        aDynamicsArray,
    };

    propagator.calculateStateAt(aState, anEndInstant);

    // Expand states based on input state
    const StateBuilder stateBuilder = {aState};

    Array<State> states = Array<State>::Empty();
    states.reserve(propagator.getNumericalSolver().getObservedStates().getSize());

    for (const State& state : propagator.getNumericalSolver().getObservedStates())
    {
        states.add(stateBuilder.expand(state.inFrame(aState.getFrame()), aState));
    }

    return states;
}

Segment::Solution Segment::constructLOFCompliantManeuverSolution_(const State& aState, const FlightManeuver& aManeuver)
    const
{
    const Shared<ConstantThrust> constantThrust = std::make_shared<ConstantThrust>(ConstantThrust::FromManeuver(
        aManeuver,
        maneuverConstraints_->constantLocalOrbitalFrameEnforcement->first,
        maneuverConstraints_->constantLocalOrbitalFrameEnforcement->second
    ));

    const Shared<Thruster> constantThrustDynamics = std::make_shared<Thruster>(
        thrusterDynamicsSPtr_->getSatelliteSystem(),
        constantThrust,
        thrusterDynamicsSPtr_->getName() + " (Constant Thrust)"
    );

    return solveManeuverForInterval_(aState, constantThrustDynamics, aManeuver.getInterval());
}

Segment::Solution Segment::solveCoast_(const State& aState, const Instant& anEndInstant) const
{
    Segment::Solution solution = solveWithDynamics_(aState, anEndInstant, freeDynamicsArray_, eventCondition_);
    solution.segmentType = Segment::Type::Coast;

    return solution;
}

Shared<RealCondition> Segment::getThrusterToggleCondition_(const Shared<Thruster>& thrusterDynamics, const bool& isOn)
    const
{
    const Shared<const GuidanceLaw> guidanceLaw = thrusterDynamics->getGuidanceLaw();

    const std::function<double(const State&)> thrustAccelerationNormEvaluator = [guidanceLaw](const State& state
                                                                                ) -> double
    {
        const Vector3d positionCoordinates = state.getPosition().inMeters().getCoordinates();
        const Vector3d velocityCoordinates =
            state.getVelocity().inUnit(Velocity::Unit::MeterPerSecond).getCoordinates();

        const Vector3d thrustAcceleration = guidanceLaw->calculateThrustAccelerationAt(
            state.getInstant(), positionCoordinates, velocityCoordinates, 1.0, state.getFrame()
        );

        return thrustAcceleration.norm();
    };

    // Use a threshold of 0.5 to determine if the thrust is off, as the thrust acceleration norm
    // will either be 1.0 if on, or 0.0 if off.
    return std::make_shared<RealCondition>(
        "Thrust Toggle Condition",
        isOn ? RealCondition::Criterion::StrictlyPositive : RealCondition::Criterion::StrictlyNegative,
        thrustAccelerationNormEvaluator,
        0.5
    );
}

Segment::Solution Segment::solveUntilThrusterOff_(
    const State& aState, const Instant& anEndInstant, const Shared<Thruster>& thrusterDynamics
) const
{
    const Shared<RealCondition> thrusterToggleCondition = getThrusterToggleCondition_(thrusterDynamics, false);

    // Combine free dynamics and thruster dynamics into a single array
    Array<Shared<Dynamics>> dynamicsArray = freeDynamicsArray_;
    dynamicsArray.add(thrusterDynamics);

    // Solve the segment until the thrust is off
    const Shared<EventCondition> combinedCondition = std::make_shared<LogicalCondition>(
        "Combined Event or Thrust Off Condition",
        LogicalCondition::Type::Or,
        Array<Shared<EventCondition>> {eventCondition_, thrusterToggleCondition}
    );

    // Use a solver with a max step size to ensure the integrator doesn't overshoot the thrust-off
    // boundary. The thrust toggle condition is a step function that can be missed entirely if the
    // adaptive stepper takes a step larger than the remaining thrust window.
    Segment::Solution solution = solveWithDynamics_(aState, anEndInstant, dynamicsArray, combinedCondition, true);

    // As the event condition could have terminated due to the thruster off condition, we want to
    // re-evaluate the segment event condition to see if it's satisfied.
    solution.conditionIsSatisfied = reEvaluateEventCondition_(aState, solution.states);
    solution.segmentType = Segment::Type::Maneuver;
    solution.maneuverIntervals = {Interval::Closed(aState.getInstant(), solution.states.getLast().getInstant())};

    return solution;
}

Segment::Solution Segment::solveUntilThrusterOn_(
    const State& aState, const Instant& anEndInstant, const Shared<Thruster>& thrusterDynamics
) const
{
    const Shared<RealCondition> thrusterToggleCondition = getThrusterToggleCondition_(thrusterDynamics, true);

    // Solve the segment until the thrust is on
    const Shared<EventCondition> combinedCondition = std::make_shared<LogicalCondition>(
        "Combined Event or Thrust On Condition",
        LogicalCondition::Type::Or,
        Array<Shared<EventCondition>> {eventCondition_, thrusterToggleCondition}
    );

    // Use a solver with a max step size to ensure the integrator doesn't overshoot the thrust-on
    // boundary. The thrust toggle condition is a step function that can be missed entirely if the
    // adaptive stepper takes a step larger than the thrust window.
    Segment::Solution solution = solveWithDynamics_(aState, anEndInstant, freeDynamicsArray_, combinedCondition, true);

    // As the event condition could have terminated due to the thruster on condition, we want to
    // re-evaluate the segment event condition to see if it's satisfied.
    solution.conditionIsSatisfied = reEvaluateEventCondition_(aState, solution.states);
    solution.segmentType = Segment::Type::Coast;

    return solution;
}

Segment::Solution Segment::solveManeuverForInterval_(
    const State& aState, const Shared<Thruster>& thrusterDynamics, const Interval& validManeuverInterval
) const
{
    // Coast until the start of the maneuver to ensure we begin solving the maneuver at the exact
    // start instant
    Array<State> states = propagateWithDynamics_(aState, validManeuverInterval.getStart(), freeDynamicsArray_);

    // Since the maneuver interval is given, use the ungated guidance law to ensure maneuver interval consistency.
    const Shared<Thruster> ungatedThrusterDynamics = std::make_shared<Thruster>(
        thrusterDynamics->getSatelliteSystem(),
        thrusterDynamics->getGuidanceLaw()->constructUngatedGuidanceLaw(),
        thrusterDynamics->getName() + " (Ungated)"
    );

    const Array<Shared<Dynamics>> dynamicsArray =
        freeDynamicsArray_ + Array<Shared<Dynamics>> {ungatedThrusterDynamics};

    // Solve the maneuver for just the defined interval
    const State lastState = states.isEmpty() ? aState : states.getLast();
    const Array<State> maneuverStates =
        propagateWithDynamics_(lastState, validManeuverInterval.getEnd(), dynamicsArray);

    // Skip the first maneuver state if we have coast states (it duplicates the last coast state)
    const auto maneuverStartIter = states.isEmpty() ? maneuverStates.begin() : maneuverStates.begin() + 1;
    states.add(Array<State>(maneuverStartIter, maneuverStates.end()));

    return {
        name_,
        dynamicsArray,
        states,
        reEvaluateEventCondition_(aState, states),
        Segment::Type::Maneuver,
        Array<Interval> {validManeuverInterval}
    };
}

bool Segment::reEvaluateEventCondition_(const State& aState, const Array<State>& aStateArray) const
{
    if (aStateArray.getSize() > 1)
    {
        const State& lastState = aStateArray.getLast();
        const State& secondToLastState = aStateArray[aStateArray.getSize() - 2];
        return eventCondition_->isSatisfied(lastState, secondToLastState);
    }

    if (aStateArray.getSize() == 1)
    {
        const State& lastState = aStateArray.getLast();
        return eventCondition_->isSatisfied(lastState, aState);
    }

    return eventCondition_->isSatisfied(aState, aState);
}

}  // namespace trajectory
}  // namespace astrodynamics
}  // namespace ostk
