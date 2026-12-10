/// Apache License 2.0

#ifndef __OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Composite__
#define __OpenSpaceToolkit_Astrodynamics_Trajectory_Orbit_Model_Composite__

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
#define DEFAULT_COMPOSITE_ORBIT_INITIAL_REVOLUTION_NUMBER 1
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
/// @note On each side of the instant, the closest neighbor is the arc whose end (left side) or start (right side) is
/// closest to the instant. If two or more arcs are equally close, they share the weight of that side equally.
///
/// @note The state at a given instant contains the coordinate subsets given at construction (position and velocity by
/// default). Every arc model used at that instant should provide these coordinate subsets: for instance, a composite
/// with position, velocity and mass should not use a Kepler arc, which only provides position and velocity.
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
    ///     Composite composite = {epoch, arcs};
    /// @endcode
    ///
    /// @param anEpoch The epoch of the composite orbit model.
    /// @param aModelSPtrAndIntervalArray An array of pairs, each containing an orbit model and its associated
    /// interval. Must not be empty.
    /// @param aCoordinateSubsetArray The coordinate subsets of the calculated states. Every arc model used at a given
    /// instant should provide them. Defaults to Cartesian position and Cartesian velocity.
    /// @param allowExtrapolation If true, states can be calculated at instants not contained in any arc (in a gap
    /// between arcs, before the earliest arc or after the latest arc). If false, calculating a state at such an instant
    /// throws an error. Defaults to true.
    /// @param anInitialRevolutionNumber The revolution number at epoch. Defaults to 1.
    /// @param anOutputFrameSPtr The frame in which states are averaged and expressed. Defaults to GCRF.
    ///
    /// @throw ostk::core::error::RuntimeError If there are no arcs or if a model is null.
    /// @throw ostk::core::error::runtime::Undefined If the output frame is null.
    Composite(
        const Instant& anEpoch,
        const Array<Pair<Shared<const trajectory::orbit::Model>, Interval>>& aModelSPtrAndIntervalArray,
        const Array<Shared<const CoordinateSubset>>& aCoordinateSubsetArray =
            DEFAULT_COMPOSITE_ORBIT_COORDINATE_SUBSETS,
        bool allowExtrapolation = DEFAULT_COMPOSITE_ORBIT_ALLOW_EXTRAPOLATION,
        int anInitialRevolutionNumber = DEFAULT_COMPOSITE_ORBIT_INITIAL_REVOLUTION_NUMBER,
        const Shared<const Frame>& anOutputFrameSPtr = DEFAULT_COMPOSITE_ORBIT_OUTPUT_FRAME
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
    ///     Composite composite = {epoch, arcs};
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
    /// @return True if states can be calculated at instants not contained in any arc.
    bool getAllowExtrapolation() const;

    /// @brief Get the output frame.
    ///
    /// @return The frame in which states are averaged and expressed.
    Shared<const Frame> getOutputFrame() const;

    /// @brief Get the epoch of the composite orbit model.
    ///
    /// @return The epoch instant.
    virtual Instant getEpoch() const override;

    /// @brief Get the revolution number at epoch.
    ///
    /// @return The revolution number at epoch.
    virtual int getRevolutionNumberAtEpoch() const override;

    /// @brief Calculate the state at a given instant as the weighted average of the applicable arc model states.
    ///
    /// @code{.cpp}
    ///     Composite composite = {epoch, arcs};
    ///     State state = composite.calculateStateAt(Instant::Now());
    /// @endcode
    ///
    /// @note Throws an error if extrapolation is not allowed and the instant is not contained in any arc, or if an arc
    /// model used at the instant does not provide all the coordinate subsets of the composite.
    ///
    /// @param anInstant An instant at which to calculate the state.
    /// @return The state at the given instant, expressed in the output frame.
    virtual State calculateStateAt(const Instant& anInstant) const override;

    /// @brief Print the composite orbit model to an output stream.
    ///
    /// @param anOutputStream An output stream.
    /// @param displayDecorator If true, display a decorator around the output.
    virtual void print(std::ostream& anOutputStream, bool displayDecorator = true) const override;

   protected:
    virtual bool operator==(const trajectory::Model& aModel) const override;

    virtual bool operator!=(const trajectory::Model& aModel) const override;

   private:
    Instant epoch_;
    Array<Pair<Shared<const trajectory::orbit::Model>, Interval>> modelSPtrAndIntervalArray_;
    StateBuilder stateBuilder_;
    bool allowExtrapolation_;
    int initialRevolutionNumber_;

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
