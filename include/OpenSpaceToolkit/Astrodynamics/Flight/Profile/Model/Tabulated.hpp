/// Apache License 2.0

#ifndef __OpenSpaceToolkit_Astrodynamics_Flight_Profile_Model_Tabulated__
#define __OpenSpaceToolkit_Astrodynamics_Flight_Profile_Model_Tabulated__

#include <OpenSpaceToolkit/Core/Container/Array.hpp>
#include <OpenSpaceToolkit/Core/Container/Map.hpp>
#include <OpenSpaceToolkit/Core/Container/Pair.hpp>
#include <OpenSpaceToolkit/Core/FileSystem/File.hpp>
#include <OpenSpaceToolkit/Core/Type/Index.hpp>

#include <OpenSpaceToolkit/Mathematics/CurveFitting/Interpolator.hpp>
#include <OpenSpaceToolkit/Mathematics/Object/Vector.hpp>

#include <OpenSpaceToolkit/Physics/Time/Instant.hpp>
#include <OpenSpaceToolkit/Physics/Time/Interval.hpp>

#include <OpenSpaceToolkit/Astrodynamics/Flight/Profile/Model.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/Model/Tabulated.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/State/CoordinateSubset.hpp>
#include <OpenSpaceToolkit/Astrodynamics/Trajectory/StateBuilder.hpp>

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

using ostk::core::container::Array;
using ostk::core::container::Map;
using ostk::core::container::Pair;
using ostk::core::filesystem::File;
using ostk::core::type::Index;
using ostk::core::type::String;

using ostk::mathematics::curvefitting::Interpolator;
using ostk::mathematics::object::MatrixXd;
using ostk::mathematics::object::VectorXd;

using ostk::physics::coordinate::Axes;
using ostk::physics::coordinate::Frame;
using ostk::physics::time::Instant;
using ostk::physics::time::Interval;

using ostk::astrodynamics::flight::profile::Model;
using ostk::astrodynamics::trajectory::State;
using ostk::astrodynamics::trajectory::state::CoordinateSubset;
using ostk::astrodynamics::trajectory::StateBuilder;

#define DEFAULT_TABULATED_PROFILE_INTERPOLATION_TYPE Interpolator::Type::BarycentricRational

/// @brief Tabulated profile model.
///
/// @details Represents a flight profile model that interpolates states from a set of tabulated data
/// points. Attitude quaternions are interpolated using SLERP, while other coordinate subsets use
/// the specified interpolation type (defaults to BarycentricRational).
class Tabulated : public virtual Model
{
   public:
    /// @brief Constructor
    ///
    /// @code{.cpp}
    ///     flight::profile::model::Tabulated tabulated = { aStateArray } ;
    /// @endcode
    ///
    /// @param aStateArray An array of states
    /// @param anInterpolationType  The type of interpolation used for all but the AttitudeQuaternion subset. Attitude
    /// quaternions will be interpolated using spherical linear interpolation (SLERP). Defaults to BarycentricRational.
    Tabulated(
        const Array<State>& aStateArray,
        const Interpolator::Type& anInterpolationType = DEFAULT_TABULATED_PROFILE_INTERPOLATION_TYPE
    );

    /// @brief Constructor with per-coordinate-subset interpolation types.
    ///
    /// @details Each coordinate subset is interpolated using the interpolation type associated with it, except the
    /// attitude quaternion, which is always interpolated using spherical linear interpolation (SLERP).
    ///
    /// @code{.cpp}
    ///     flight::profile::model::Tabulated tabulated = { aStateArray, interpolationTypes } ;
    /// @endcode
    ///
    /// @param aStateArray An array of states
    /// @param anInterpolationTypeMap A mapping from coordinate subset to the interpolation type to use for that
    /// subset's coordinates. Every coordinate subset present in the states (other than the attitude quaternion) must
    /// have an entry in the map (an error is raised otherwise). Entries for coordinate subsets that are not present in
    /// the states are ignored; in particular, any entry for the attitude quaternion subset is ignored as attitude is
    /// always interpolated using SLERP.
    Tabulated(
        const Array<State>& aStateArray,
        const Map<Shared<const CoordinateSubset>, Interpolator::Type>& anInterpolationTypeMap
    );

    /// @brief Clone the tabulated model
    ///
    /// @return Pointer to the cloned tabulated model
    virtual Tabulated* clone() const override;

    /// @brief Equal to operator
    ///
    /// @param aTabulatedModel Another tabulated model
    /// @return True if models are equal
    bool operator==(const Tabulated& aTabulatedModel) const;

    /// @brief Not equal to operator
    ///
    /// @param aTabulatedModel Another tabulated model
    /// @return True if models are not equal
    bool operator!=(const Tabulated& aTabulatedModel) const;

    /// @brief Output stream operator
    ///
    /// @param anOutputStream An output stream
    /// @param aTabulatedModel A tabulated model
    /// @return A reference to the output stream
    friend std::ostream& operator<<(std::ostream& anOutputStream, const Tabulated& aTabulatedModel);

    /// @brief Get the interval of the tabulated model
    ///
    /// @return Interval of the model
    Interval getInterval() const;

    /// @brief Get the continuous interval around a given instant: that of the states of the model.
    ///
    /// @param anInstant An instant.
    /// @return The interval of the model. The model is not defined at the instant if it does not contain it.
    virtual std::optional<Interval> getContinuousIntervalAt(const Instant& anInstant) const override;

    /// @brief Get the interpolation type
    ///
    /// @return Interpolation type
    Interpolator::Type getInterpolationType() const;

    /// @brief Calculate the state at a given instant
    ///
    /// @param anInstant An instant
    /// @return State at the given instant
    virtual State calculateStateAt(const Instant& anInstant) const override;

    /// @brief Get the axes at a given instant
    ///
    /// @param anInstant An instant
    /// @return Axes at the given instant
    virtual Axes getAxesAt(const Instant& anInstant) const override;

    /// @brief Get the body frame for a given frame name
    ///
    /// @param aFrameName Name of the frame
    /// @return Shared pointer to the frame
    virtual Shared<const Frame> constructBodyFrame(const String& aFrameName) const override;

    /// @brief Print the tabulated model to an output stream
    ///
    /// @param anOutputStream An output stream
    /// @param displayDecorator If true, display decorator
    virtual void print(std::ostream& anOutputStream, bool displayDecorator = true) const override;

    /// @brief Load a tabulated model from a file
    ///
    /// @code{.cpp}
    ///     flight::profile::model::Tabulated tabulated =
    ///         flight::profile::model::Tabulated::Load(File::Path(Path::Parse("/path/to/profile.csv"))) ;
    /// @endcode
    ///
    /// @param aFile A file
    /// @return Tabulated model
    static Tabulated Load(const File& aFile);

    /// @brief Construct a tabulated profile model using the default per-coordinate-subset interpolation types.
    ///
    /// @details Each coordinate subset present in the states (other than the attitude quaternion, which is always
    /// interpolated using SLERP) is interpolated using the type given by
    /// trajectory::model::Tabulated::DefaultInterpolationTypes().
    ///
    /// @code{.cpp}
    ///     flight::profile::model::Tabulated tabulated = flight::profile::model::Tabulated::Default(aStateArray) ;
    /// @endcode
    ///
    /// @param aStateArray An array of states
    /// @return A tabulated profile model using the default interpolation types.
    static Tabulated Default(const Array<State>& aStateArray);

   protected:
    /// @brief Equal to operator for the base model
    ///
    /// @param aModel Another model
    /// @return True if models are equal
    virtual bool operator==(const Model& aModel) const override;

    /// @brief Not equal to operator for the base model
    ///
    /// @param aModel Another model
    /// @return True if models are not equal
    virtual bool operator!=(const Model& aModel) const override;

   private:
    Array<State> stateArray_;
    Interpolator::Type interpolationType_;
    StateBuilder stateBuilder_;
    Array<Shared<const Interpolator>> interpolators_;

    StateBuilder reducedStateBuilder_;

    void setMembers(const Array<State>& aStateArray);

    void setMembers(
        const Array<State>& aStateArray,
        const Map<Shared<const CoordinateSubset>, Interpolator::Type>& anInterpolationTypeMap
    );

    /// @brief Sort the provided states, and compute the interpolation timestamps and reduced coordinate matrix
    /// (excluding the attitude quaternion) shared by all constructors.
    void computeReducedInterpolationData(
        const Array<State>& aStateArray, VectorXd& aTimestampVector, MatrixXd& aReducedCoordinateMatrix
    );
};

}  // namespace model
}  // namespace profile
}  // namespace flight
}  // namespace astrodynamics
}  // namespace ostk

#endif
