# Apache License 2.0

import pytest
from ostk.astrodynamics.dynamics import CentralBodyGravity, PositionDerivative
from ostk.astrodynamics.trajectory import Orbit, Propagator, State
from ostk.astrodynamics.trajectory.orbit.model import Composite, Kepler, Propagated
from ostk.astrodynamics.trajectory.orbit.model.kepler import COE
from ostk.astrodynamics.trajectory.state import CoordinateSubset, NumericalSolver
from ostk.astrodynamics.trajectory.state.coordinate_subset import (
    CartesianPosition,
    CartesianVelocity,
)
from ostk.physics.coordinate import Frame
from ostk.physics.environment.object.celestial import Earth
from ostk.physics.time import Duration, Instant, Interval
from ostk.physics.unit import Angle, Length


@pytest.fixture
def epoch() -> Instant:
    return Instant.J2000()


@pytest.fixture
def earth() -> Earth:
    return Earth.spherical()


@pytest.fixture
def kepler(epoch: Instant, earth: Earth) -> Kepler:
    coe = COE(
        Length.kilometers(7000.0),
        0.0,
        Angle.degrees(45.0),
        Angle.degrees(0.0),
        Angle.degrees(0.0),
        Angle.degrees(0.0),
    )

    return Kepler(coe, epoch, earth, Kepler.PerturbationType.No)


@pytest.fixture
def propagated(kepler: Kepler, epoch: Instant, earth: Earth) -> Propagated:
    kepler_state: State = kepler.calculate_state_at(epoch)

    state = State(
        epoch,
        [*kepler_state.get_coordinates(), 200.0],
        Frame.GCRF(),
        [
            CartesianPosition.default(),
            CartesianVelocity.default(),
            CoordinateSubset.mass(),
        ],
    )

    propagator = Propagator(
        NumericalSolver.default(),
        [PositionDerivative(), CentralBodyGravity(earth)],
    )

    return Propagated(propagator, state)


@pytest.fixture
def model_and_interval_array(
    kepler: Kepler,
    propagated: Propagated,
    epoch: Instant,
) -> list[tuple]:
    return [
        (kepler, Interval.closed(epoch, epoch + Duration.minutes(30.0))),
        (
            propagated,
            Interval.closed(
                epoch + Duration.minutes(40.0), epoch + Duration.minutes(60.0)
            ),
        ),
    ]


@pytest.fixture
def composite(epoch: Instant, model_and_interval_array: list[tuple]) -> Composite:
    return Composite(
        model_and_interval_array,
        epoch_and_revolution_number=(epoch, 2),
    )


class TestComposite:
    def test_constructors(
        self,
        composite: Composite,
        epoch: Instant,
        model_and_interval_array: list[tuple],
        earth: Earth,
    ):
        assert composite is not None
        assert isinstance(composite, Composite)

        composite_with_default_arguments = Composite(model_and_interval_array)

        assert composite_with_default_arguments is not None
        assert isinstance(composite_with_default_arguments, Composite)

        composite_with_all_arguments = Composite(
            model_and_interval_array=model_and_interval_array,
            coordinate_subsets=[
                CartesianPosition.default(),
                CartesianVelocity.default(),
                CoordinateSubset.mass(),
            ],
            allow_extrapolation=False,
            output_frame=Frame.ITRF(),
            epoch_and_revolution_number=(epoch, 2),
        )

        assert composite_with_all_arguments is not None
        assert isinstance(composite_with_all_arguments, Composite)

        orbit = Orbit(composite, earth)

        assert orbit is not None
        assert isinstance(orbit, Orbit)

    def test_comparators(
        self,
        composite: Composite,
    ):
        assert (composite == composite) is True
        assert (composite != composite) is False

    def test_str_and_repr(
        self,
        composite: Composite,
    ):
        assert isinstance(str(composite), str)
        assert isinstance(repr(composite), str)

    def test_getters(
        self,
        composite: Composite,
        epoch: Instant,
    ):
        assert composite.get_epoch() == epoch

        assert composite.get_revolution_number_at_epoch() == 2

        assert composite.get_output_frame() == Frame.GCRF()

        assert isinstance(composite.get_models_with_intervals(), list)

        assert isinstance(composite.get_coordinate_subsets(), list)

        assert composite.get_allow_extrapolation() is True

    def test_calculate_state_at(
        self,
        composite: Composite,
        epoch: Instant,
    ):
        instant: Instant = epoch + Duration.minutes(35.0)

        state: State = composite.calculate_state_at(instant)

        assert state is not None
        assert isinstance(state, State)
        assert state.get_instant() == instant

    def test_get_continuous_interval_at(
        self,
        composite: Composite,
        epoch: Instant,
        model_and_interval_array: list[tuple],
        earth: Earth,
    ):
        # The arcs, and the gap between them
        for instant, expected_interval in [
            (epoch, model_and_interval_array[0][1]),
            (epoch + Duration.minutes(30.0), model_and_interval_array[0][1]),
            (epoch + Duration.minutes(60.0), model_and_interval_array[1][1]),
            (
                epoch + Duration.minutes(35.0),
                Interval.open(
                    epoch + Duration.minutes(30.0), epoch + Duration.minutes(40.0)
                ),
            ),
        ]:
            assert composite.get_continuous_interval_at(instant) == expected_interval
            assert (
                Orbit(composite, earth).get_model().get_continuous_interval_at(instant)
                == expected_interval
            )

    def test_get_continuous_interval_at_seam(
        self,
        kepler: Kepler,
        propagated: Propagated,
        epoch: Instant,
    ):
        seam: Instant = epoch + Duration.minutes(10.0)
        end: Instant = epoch + Duration.minutes(20.0)

        composite = Composite(
            [
                (kepler, Interval.half_open_right(epoch, seam)),
                (propagated, Interval.closed(seam, end)),
            ],
            allow_extrapolation=False,
        )

        assert composite.get_continuous_interval_at(epoch) == Interval.half_open_right(
            epoch, seam
        )
        assert composite.get_continuous_interval_at(seam) == Interval.closed(seam, end)

        # Not defined at the instant: the interval of the closest arc does not contain it
        instant: Instant = end + Duration.seconds(1.0)

        assert not composite.get_continuous_interval_at(instant).contains_instant(instant)

    def test_calculate_states_at(
        self,
        composite: Composite,
        epoch: Instant,
    ):
        instants: list[Instant] = [
            epoch + Duration.minutes(10.0),
            epoch + Duration.minutes(50.0),
        ]

        states: list[State] = composite.calculate_states_at(instants)

        assert isinstance(states, list)
        assert all(isinstance(state, State) for state in states)

    def test_calculate_revolution_number_at(
        self,
        composite: Composite,
        epoch: Instant,
    ):
        assert composite.calculate_revolution_number_at(epoch) == 2

        assert isinstance(
            composite.calculate_revolution_number_at(epoch + Duration.minutes(20.0)),
            int,
        )

    def test_is_composite_and_as_composite(
        self,
        composite: Composite,
        kepler: Kepler,
    ):
        assert composite.is_composite() is True
        assert isinstance(composite.as_composite(), Composite)

        assert kepler.is_composite() is False
