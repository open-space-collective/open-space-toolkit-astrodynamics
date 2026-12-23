/// Apache License 2.0

#ifndef __OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Composite__
#define __OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Composite__

#include <optional>

#include <OpenSpaceToolkit/Core/Container/Array.hpp>
#include <OpenSpaceToolkit/Core/Container/Pair.hpp>
#include <OpenSpaceToolkit/Core/Type/Index.hpp>
#include <OpenSpaceToolkit/Core/Type/Shared.hpp>

#include <OpenSpaceToolkit/Physics/Coordinate/Frame.hpp>
#include <OpenSpaceToolkit/Physics/Time/Instant.hpp>
#include <OpenSpaceToolkit/Physics/Time/Interval.hpp>

#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Model.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Orbit/Model.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/CoordinateSubset.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/CoordinateSubset/CartesianPosition.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/CoordinateSubset/CartesianVelocity.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/StateBuilder.hpp>

namespace ostk
{
namespace astrodynamics
{
namespace trajectory
{
namespace orbit
{
namespace model
{

using ostk::core::container::Array;
using ostk::core::container::Pair;
using ostk::core::type::Index;
using ostk::core::type::Shared;

using ostk::physics::coordinate::Frame;
using ostk::physics::time::Instant;
using ostk::physics::time::Interval;

using ostk::astrodynamics::trajectory::State;
using ostk::astrodynamics::trajectory::state::CoordinateSubset;
using ostk::astrodynamics::trajectory::state::coordinatesubset::CartesianPosition;
using ostk::astrodynamics::trajectory::state::coordinatesubset::CartesianVelocity;
using ostk::astrodynamics::trajectory::StateBuilder;

#define DEFAULT_COMPOSITE_ORBIT_COORDINATE_SUBSETS \
    Array<Shared<const CoordinateSubset>>({CartesianPosition::Default(), CartesianVelocity::Default()})
#define DEFAULT_COMPOSITE_ORBIT_ALLOW_EXTRAPOLATION true
#define DEFAULT_COMPOSITE_ORBIT_OUTPUT_FRAME Frame::GCRF()

/// @brief Composite orbit model.
///
/// @details Orbit model made of a sequence of arcs, each arc being an orbit model paired with its associated interval.
/// Any orbit model can be used for an arc. Arcs can be provided in any order, do not need to be contiguous and may
/// overlap. Extrapolation can be disabled by setting the extrapolation flag to false.
///
/// At a given instant, the state is the weighted average of the states calculated by the applicable arc models:
///     - If the instant falls within one arc, the state of that arc is used.
///     - If the instant falls within two or more arcs, these arcs are weighted equally.
///     - If extrapolation is allowed and the instant falls in a gap between arcs, the closest neighbor(s) on each side
///       (left and right) are used. Each side is weighted linearly by its temporal proximity to the instant, the
///       closer side getting the larger weight.
///     - If extrapolation is allowed and the instant is before the earliest arc(s) or after the latest arc(s), the
///       closest neighbor(s) are used.
///     - If extrapolation is not allowed and the instant does not fall within any arc, an error is thrown.
///
/// @note Arcs can use heterogeneous orbit models, for instance a Kepler model for one arc and a Propagated model for
/// another.
///
/// @note An epoch and a revolution number at that epoch can be given at construction, in which case they supersede
/// the epoch and revolution number at epoch of the arc models. If they are not given and the composite has a single
/// arc, they are taken from its model. If they are not given and the composite has multiple arcs, the epoch and the
/// revolution number at epoch are undefined: getting them (or calculating a revolution number) throws an error.
///
/// @note On each side of the instant, the closest neighbor is the arc whose end (left side) or start (right side) is
/// closest to the instant. If two or more arcs are equally close, they share the weight of that side equally.
///
/// @note Allowing extrapolation lets an arc model be used at instants outside of its associated interval, but it does
/// not extend the range of the underlying model: if that model cannot calculate a state at the instant (for instance a
/// Tabulated model outside of its tabulated states), an error is still thrown.
///
/// @note The state at a given instant contains the coordinate subsets given at construction (position and velocity by
/// default). Every arc model used at that instant should provide these coordinate subsets: for instance, a composite
/// with position, velocity and mass should not use a Kepler arc, which only provides position and velocity. No
/// covariance is attached to the state, even if the arc model states have one.
class Composite : public trajectory::orbit::Model
{
   public:
    /// @brief Constructor.
    ///
    /// @code{.cpp}
    ///     const Kepler kepler = {coe, epoch, earth, Kepler::PerturbationType::None};
    ///     const Propagated propagated = {propagator, state};
    ///
    ///     Array<Pair<Shared<const orbit::Model>, Interval>> arcs = {
    ///         {std::make_shared<Kepler>(kepler), firstInterval},
    ///         {std::make_shared<Propagated>(propagated), secondInterval},
    ///     };
    ///     Composite composite = {arcs};
    ///     Composite compositeWithEpoch = {
    ///         arcs, coordinateSubsets, true, Frame::GCRF(), Pair<Instant, int>(epoch, 1)
    ///     };
    /// @endcode
    ///
    /// @param aModelSPtrAndIntervalArray An array of pairs, each containing an orbit model and its associated
    /// interval. Must not be empty.
    /// @param aCoordinateSubsetArray The coordinate subsets of the calculated states. Every arc model used at a given
    /// instant should provide them. Defaults to Cartesian position and Cartesian velocity.
    /// @param allowExtrapolation Whether states outside of the associated intervals of the arcs are allowed. This does
    /// not lift the limitations of the arc models (for instance a Tabulated model outside of its tabulated states).
    /// Defaults to true.
    /// @param anOutputFrameSPtr The frame in which states are averaged and expressed. Defaults to GCRF.
    /// @param anEpochAndRevolutionNumber The epoch and the revolution number at epoch of the composite orbit
    /// model. If given, they supersede the epoch and revolution number at epoch of the arc models. If not given and
    /// there is a single arc, they are taken from its model. If not given and there are multiple arcs, they are
    /// undefined and getting them throws an error. Defaults to std::nullopt.
    ///
    /// @throw ostk::core::error::RuntimeError If there are no arcs or if a model is null.
    /// @throw ostk::core::error::runtime::Undefined If a coordinate subset or the output frame is null.
    Composite(
        const Array<Pair<Shared<const trajectory::orbit::Model>, Interval>>& aModelSPtrAndIntervalArray,
        const Array<Shared<const CoordinateSubset>>& aCoordinateSubsetArray =
            DEFAULT_COMPOSITE_ORBIT_COORDINATE_SUBSETS,
        bool allowExtrapolation = DEFAULT_COMPOSITE_ORBIT_ALLOW_EXTRAPOLATION,
        const Shared<const Frame>& anOutputFrameSPtr = DEFAULT_COMPOSITE_ORBIT_OUTPUT_FRAME,
        const std::optional<Pair<Instant, int>>& anEpochAndRevolutionNumber = std::nullopt
    );

    /// @brief Clone the composite orbit model.
    ///
    /// @return A pointer to a cloned composite orbit model.
    virtual Composite* clone() const override;

    /// @brief Equal to operator.
    ///
    /// @param aCompositeModel A composite orbit model to compare against.
    /// @return True if the models are equal.
    bool operator==(const Composite& aCompositeModel) const;

    /// @brief Not equal to operator.
    ///
    /// @param aCompositeModel A composite orbit model to compare against.
    /// @return True if the models are not equal.
    bool operator!=(const Composite& aCompositeModel) const;

    /// @brief Get the orbit models with their corresponding intervals.
    ///
    /// @code{.cpp}
    ///     Composite composite = {arcs};
    ///     auto modelSPtrAndIntervalArray = composite.getModelsWithIntervals();
    /// @endcode
    ///
    /// @return An array of pairs, each containing an orbit model and its interval.
    Array<Pair<Shared<const trajectory::orbit::Model>, Interval>> getModelsWithIntervals() const;

    /// @brief Get the coordinate subsets of the calculated states.
    ///
    /// @return The coordinate subsets.
    Array<Shared<const CoordinateSubset>> getCoordinateSubsets() const;

    /// @brief Get whether extrapolation is allowed.
    ///
    /// @note This does not lift the limitations of the arc models (for instance a Tabulated model outside of its
    /// tabulated states).
    ///
    /// @return True if states outside of the associated intervals of the arcs are allowed.
    bool getAllowExtrapolation() const;

    /// @brief Get the output frame.
    ///
    /// @return The frame in which states are averaged and expressed.
    Shared<const Frame> getOutputFrame() const;

    /// @brief Get the epoch of the composite orbit model.
    ///
    /// @details The given epoch if any, otherwise the epoch of the model of the single arc.
    ///
    /// @throw ostk::core::error::RuntimeError If no epoch was given and there are multiple arcs.
    ///
    /// @return The epoch instant.
    virtual Instant getEpoch() const override;

    /// @brief Get the revolution number at epoch.
    ///
    /// @details The given revolution number at epoch if any, otherwise the revolution number at epoch of the model of
    /// the single arc.
    ///
    /// @throw ostk::core::error::RuntimeError If no revolution number at epoch was given and there are multiple arcs.
    ///
    /// @return The revolution number at epoch.
    virtual int getRevolutionNumberAtEpoch() const override;

    /// @brief Calculate the state at a given instant as the weighted average of the applicable arc model states.
    ///
    /// @code{.cpp}
    ///     Composite composite = {arcs};
    ///     State state = composite.calculateStateAt(Instant::Now());
    /// @endcode
    ///
    /// @note The state only contains the coordinate subsets of the composite and is expressed in the output frame. No
    /// covariance is attached to it, even if the arc model states have one.
    ///
    /// @note Throws an error if extrapolation is not allowed and the instant is not contained in any arc, or if an arc
    /// model used at the instant does not provide all the coordinate subsets of the composite.
    ///
    /// @param anInstant An instant at which to calculate the state.
    /// @return The state at the given instant, expressed in the output frame.
    virtual State calculateStateAt(const Instant& anInstant) const override;

    /// @brief Calculate the states at given instants, each as the weighted average of the applicable arc model states.
    ///
    /// @details Each arc model is called once, with all the instants at which it is used (in the order they were
    /// provided), so that models that benefit from batch calculations (for instance a Propagated model, which then
    /// propagates once over all of its instants) are not called once per instant.
    ///
    /// @code{.cpp}
    ///     Composite composite = {arcs};
    ///     Array<State> states = composite.calculateStatesAt(instants);
    /// @endcode
    ///
    /// @note The states only contain the coordinate subsets of the composite and are expressed in the output frame. No
    /// covariance is attached to them, even if the arc model states have one.
    ///
    /// @note Throws an error if extrapolation is not allowed and an instant is not contained in any arc, or if an arc
    /// model used at an instant does not provide all the coordinate subsets of the composite. Arc models that require
    /// sorted instants (for instance a Propagated model) also throw if the instants are not sorted.
    ///
    /// @param anInstantArray An array of instants.
    /// @return The states at the given instants, in the same order, expressed in the output frame.
    virtual Array<State> calculateStatesAt(const Array<Instant>& anInstantArray) const override;

    /// @brief Get the continuous interval around a given instant: that over which the same arc models are used.
    ///
    /// @details The seams between arcs, the bounds of overlaps and those of gaps are never crossed, nor are the bounds
    /// of the continuous intervals of the arc models themselves. If the instant is the only one at which its arc models
    /// are used together (e.g. the instant shared by two contiguous closed intervals), the interval is reduced to it.
    /// If extrapolation is allowed, the interval extends 100 years before the first arc, or after the last one.
    ///
    /// @param anInstant An instant.
    /// @return The continuous interval around the instant. The model is not defined at the instant if it does not
    /// contain it: the interval is then that of the closest arc.
    virtual std::optional<Interval> getContinuousIntervalAt(const Instant& anInstant) const override;

    /// @brief Print the composite orbit model to an output stream.
    ///
    /// @param anOutputStream An output stream.
    /// @param displayDecorator If true, display a decorator around the output.
    virtual void print(std::ostream& anOutputStream, bool displayDecorator = true) const override;

   protected:
    virtual bool operator==(const trajectory::Model& aModel) const override;

    virtual bool operator!=(const trajectory::Model& aModel) const override;

   private:
    Array<Pair<Shared<const trajectory::orbit::Model>, Interval>> modelSPtrAndIntervalArray_;
    StateBuilder stateBuilder_;
    bool allowExtrapolation_;
    std::optional<Pair<Instant, int>> epochAndRevolutionNumber_;

    /// @brief Calculate the non-zero weight of each applicable arc at a given instant.
    ///
    /// @param anInstant An instant.
    /// @return An array of pairs, each containing the index of an applicable arc and its weight. Arcs with a zero
    /// weight are not included, and the weights sum to 1.0.
    Array<Pair<Index, double>> calculateNonZeroWeightsAt(const Instant& anInstant) const;
};

}  // namespace model
}  // namespace orbit
}  // namespace trajectory
}  // namespace astrodynamics
}  // namespace ostk

#endif
