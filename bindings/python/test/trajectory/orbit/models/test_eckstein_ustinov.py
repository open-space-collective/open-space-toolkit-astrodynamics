# Apache License 2.0

import math

import numpy as np
import pytest

from ostk.physics.coordinate import Frame
from ostk.physics.coordinate import Position
from ostk.physics.coordinate import Velocity
from ostk.physics.coordinate.frame.provider.iau import Theory
from ostk.physics.environment.gravitational import Earth as EarthGravitationalModel
from ostk.physics.time import DateTime
from ostk.physics.time import Instant
from ostk.physics.time import Scale
from ostk.physics.unit import Angle
from ostk.physics.unit import Derived
from ostk.physics.unit import Length

from ostk.astrodynamics.trajectory.orbit.model.kepler import COE
from ostk.astrodynamics.trajectory.orbit.model.eckstein_ustinov import (
    EcksteinUstinov,
    EcksteinUstinovKaula,
)


@pytest.fixture
def gravitational_parameter() -> Derived:
    return Derived(
        3.986004418e14,
        EarthGravitationalModel.EGM2008.gravitational_parameter.get_unit(),
    )


@pytest.fixture
def epoch() -> Instant:
    return Instant.date_time(DateTime(2025, 3, 14, 6, 30, 0), Scale.UTC)


@pytest.fixture
def cartesian_state() -> tuple[Position, Velocity]:
    return (
        Position.meters([6432900.0, -1577700.0, -2004100.0], Frame.GCRF()),
        Velocity.meters_per_second([2800.0, 4200.0, 5600.0], Frame.GCRF()),
    )


@pytest.fixture
def eckstein_ustinov() -> EcksteinUstinov:
    return EcksteinUstinov(
        semi_major_axis=Length.meters(6900000.0),
        argument_of_latitude=Angle.radians(1.2),
        eccentricity_x=0.0003,
        eccentricity_y=-0.0009,
        inclination=Angle.radians(1.7016),
        raan=Angle.radians(2.1),
    )


@pytest.fixture
def eckstein_ustinov_kaula(epoch: Instant) -> EcksteinUstinovKaula:
    return EcksteinUstinovKaula(
        semi_major_axis=Length.meters(6900000.0),
        argument_of_latitude=Angle.radians(1.2),
        eccentricity_x=0.0003,
        eccentricity_y=-0.0009,
        inclination=Angle.radians(1.7016),
        raan=Angle.radians(2.1),
        epoch=epoch,
        degree=10,
    )


class TestEcksteinUstinov:
    def test_constructor(self, eckstein_ustinov: EcksteinUstinov):
        assert isinstance(eckstein_ustinov, EcksteinUstinov)

    def test_comparators(self, eckstein_ustinov: EcksteinUstinov):
        assert eckstein_ustinov == eckstein_ustinov
        assert not (eckstein_ustinov != eckstein_ustinov)

    def test_str(self, eckstein_ustinov: EcksteinUstinov):
        assert "Eckstein-Ustinov" in str(eckstein_ustinov)

    def test_getters(self, eckstein_ustinov: EcksteinUstinov):
        assert eckstein_ustinov.get_semi_major_axis() == Length.meters(6900000.0)
        assert eckstein_ustinov.get_argument_of_latitude() == Angle.radians(1.2)
        assert eckstein_ustinov.get_eccentricity_x() == 0.0003
        assert eckstein_ustinov.get_eccentricity_y() == -0.0009
        assert eckstein_ustinov.get_inclination() == Angle.radians(1.7016)
        assert eckstein_ustinov.get_raan() == Angle.radians(2.1)
        assert eckstein_ustinov.get_eccentricity() == pytest.approx(
            math.hypot(0.0003, 0.0009)
        )
        assert isinstance(eckstein_ustinov.get_aop(), Angle)
        assert isinstance(eckstein_ustinov.get_mean_anomaly(), Angle)
        assert np.allclose(
            eckstein_ustinov.get_si_vector(),
            [6900000.0, 1.2, 0.0003, -0.0009, 1.7016, 2.1],
        )

    def test_to_coe_round_trip(self, eckstein_ustinov: EcksteinUstinov):
        osculating_coe: COE = eckstein_ustinov.to_coe()

        assert isinstance(osculating_coe, COE)

        mean: EcksteinUstinov = EcksteinUstinov.coe(osculating_coe)

        assert mean.get_semi_major_axis().in_meters() == pytest.approx(
            6900000.0, abs=1e-6
        )
        assert mean.get_argument_of_latitude().in_radians() == pytest.approx(
            1.2, abs=1e-12
        )
        assert mean.get_eccentricity_x() == pytest.approx(0.0003, abs=1e-12)
        assert mean.get_eccentricity_y() == pytest.approx(-0.0009, abs=1e-12)

    def test_cartesian(
        self,
        cartesian_state: tuple[Position, Velocity],
        gravitational_parameter: Derived,
    ):
        eckstein_ustinov: EcksteinUstinov = EcksteinUstinov.cartesian(
            cartesian_state, gravitational_parameter
        )

        assert eckstein_ustinov.get_semi_major_axis().in_meters() == pytest.approx(
            6.825592940188e06, abs=1e-3
        )

        position, velocity = eckstein_ustinov.get_cartesian_state(
            gravitational_parameter, Frame.GCRF()
        )

        assert np.allclose(
            position.get_coordinates(),
            cartesian_state[0].get_coordinates(),
            atol=1e-5,
        )
        assert np.allclose(
            velocity.get_coordinates(),
            cartesian_state[1].get_coordinates(),
            atol=1e-8,
        )

    def test_static_methods(self):
        variations = EcksteinUstinov.compute_short_periodic_variations(
            np.array([6915000.0, 1.2, 0.0003, -0.0009, 1.7016, 2.1])
        )

        assert variations[0] == pytest.approx(-6.905893684086402e03, abs=1e-6)

        vector = np.array([7000000.0, 1.0, 0.001, 0.0, 0.5, 2.0])
        coe: COE = EcksteinUstinov.coe_from_non_singular_vector(vector)

        assert np.allclose(EcksteinUstinov.non_singular_vector_from_coe(coe), vector)
        assert EcksteinUstinov.from_si_vector(vector).get_si_vector() == pytest.approx(
            vector
        )


class TestEcksteinUstinovKaula:
    def test_constructor(
        self, eckstein_ustinov_kaula: EcksteinUstinovKaula, epoch: Instant
    ):
        assert isinstance(eckstein_ustinov_kaula, EcksteinUstinovKaula)
        assert isinstance(eckstein_ustinov_kaula, EcksteinUstinov)

        with pytest.raises(RuntimeError):
            EcksteinUstinovKaula(
                semi_major_axis=Length.meters(6900000.0),
                argument_of_latitude=Angle.radians(1.2),
                eccentricity_x=0.0003,
                eccentricity_y=-0.0009,
                inclination=Angle.radians(1.7016),
                raan=Angle.radians(2.1),
                epoch=epoch,
                degree=EcksteinUstinovKaula.maximum_degree + 1,
            )

    def test_comparators(self, eckstein_ustinov_kaula: EcksteinUstinovKaula):
        assert eckstein_ustinov_kaula == eckstein_ustinov_kaula
        assert not (eckstein_ustinov_kaula != eckstein_ustinov_kaula)

    def test_str(self, eckstein_ustinov_kaula: EcksteinUstinovKaula):
        assert "Eckstein-Ustinov-Kaula" in str(eckstein_ustinov_kaula)

    def test_getters(self, eckstein_ustinov_kaula: EcksteinUstinovKaula, epoch: Instant):
        assert eckstein_ustinov_kaula.get_epoch() == epoch
        assert eckstein_ustinov_kaula.get_degree() == 10
        assert (
            eckstein_ustinov_kaula.get_gravitational_model_type()
            == EarthGravitationalModel.Type.EGM96
        )

    def test_to_coe_round_trip(
        self, eckstein_ustinov_kaula: EcksteinUstinovKaula, epoch: Instant
    ):
        osculating_coe: COE = eckstein_ustinov_kaula.to_coe()

        mean: EcksteinUstinovKaula = EcksteinUstinovKaula.coe(osculating_coe, epoch, 10)

        assert mean.get_semi_major_axis().in_meters() == pytest.approx(
            6900000.0, abs=1e-6
        )
        assert mean.get_inclination().in_radians() == pytest.approx(1.7016, abs=1e-12)

    def test_cartesian(
        self,
        cartesian_state: tuple[Position, Velocity],
        gravitational_parameter: Derived,
        epoch: Instant,
    ):
        eckstein_ustinov_kaula: EcksteinUstinovKaula = EcksteinUstinovKaula.cartesian(
            cartesian_state,
            gravitational_parameter,
            epoch,
            10,
            EarthGravitationalModel.Type.EGM96,
        )

        assert eckstein_ustinov_kaula.get_semi_major_axis().in_meters() == pytest.approx(
            6.825648551151e06, abs=1e-2
        )

        position, velocity = eckstein_ustinov_kaula.get_cartesian_state(
            gravitational_parameter, Frame.GCRF()
        )

        assert position.get_frame() == Frame.GCRF()
        assert np.allclose(
            position.get_coordinates(),
            cartesian_state[0].get_coordinates(),
            atol=1e-5,
        )
        assert np.allclose(
            velocity.get_coordinates(),
            cartesian_state[1].get_coordinates(),
            atol=1e-8,
        )

    def test_elements_frame(self, epoch: Instant):
        assert EcksteinUstinovKaula.elements_frame(epoch) == Frame.TOD(
            epoch, Theory.IAU_2006
        )

    def test_static_methods(self, epoch: Instant):
        mean_elements = np.array([6915000.0, 1.2, 0.0003, -0.0009, 1.7016, 2.1])

        perturbations = EcksteinUstinovKaula.compute_kaula_perturbations(
            mean_elements, epoch, 20
        )

        # Reference values from an independent implementation of Kaula's theory (C20 excluded)
        assert perturbations[0] == pytest.approx(1.0633063438781537e01, abs=1e-4)
        assert perturbations[2] == pytest.approx(3.2481133820556053e-05, abs=5e-9)
        assert perturbations[3] == pytest.approx(8.3818914461684035e-06, abs=5e-9)

        assert EcksteinUstinovKaula.compute_greenwich_mean_sidereal_time(
            epoch
        ).in_radians() == pytest.approx(4.705988954135988, abs=1e-5)
