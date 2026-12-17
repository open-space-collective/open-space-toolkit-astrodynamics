# Apache License 2.0

import pytest

from ostk.physics.unit import Length
from ostk.physics.unit import Angle
from ostk.physics.time import Instant
from ostk.physics.time import Time
from ostk.physics.environment.gravitational import Earth
from ostk.physics.environment.object.celestial import Sun
from ostk.physics.environment.object import Celestial
from ostk.physics import Environment

from ostk.astrodynamics.trajectory.orbit.model.kepler import COE


@pytest.fixture
def semi_major_axis() -> Length:
    return Length.kilometers(7000.0)


@pytest.fixture
def eccentricity() -> float:
    return 0.1


@pytest.fixture
def inclination() -> Angle:
    return Angle.degrees(35.0)


@pytest.fixture
def raan() -> Angle:
    return Angle.degrees(40.0)


@pytest.fixture
def aop() -> Angle:
    return Angle.degrees(50.0)


@pytest.fixture
def true_anomaly() -> Angle:
    return Angle.degrees(60.0)


@pytest.fixture
def coe(
    semi_major_axis: Length,
    eccentricity: float,
    inclination: Angle,
    raan: Angle,
    aop: Angle,
    true_anomaly: Angle,
) -> COE:
    return COE(semi_major_axis, eccentricity, inclination, raan, aop, true_anomaly)


@pytest.fixture
def environment() -> Environment:
    return Environment.default()


@pytest.fixture
def earth(environment: Environment) -> Celestial:
    return environment.get_celestial_object_with_name("Earth")


class TestCOE:
    def test_constructors(
        self,
        semi_major_axis: Length,
        eccentricity: float,
        inclination: Angle,
        raan: Angle,
        aop: Angle,
        true_anomaly: Angle,
    ):
        coe: COE = COE(
            semi_major_axis,
            eccentricity,
            inclination,
            raan,
            aop,
            true_anomaly,
        )

        assert coe is not None
        assert isinstance(coe, COE)

    def test_comparators(
        self,
        coe: COE,
    ):
        assert coe == coe
        assert (coe != coe) is False

    def test_getters(
        self,
        coe: COE,
        semi_major_axis: Length,
        eccentricity: float,
        inclination: Angle,
        raan: Angle,
        aop: Angle,
        true_anomaly: Angle,
        earth: Celestial,
    ):
        assert coe.get_semi_major_axis() == semi_major_axis
        assert coe.get_eccentricity() == eccentricity
        assert coe.get_inclination() == inclination
        assert coe.get_raan() == raan
        assert coe.get_aop() == aop
        assert coe.get_true_anomaly() == true_anomaly
        assert coe.get_argument_of_latitude() == aop + true_anomaly
        assert coe.get_mean_anomaly() is not None
        assert coe.get_eccentric_anomaly() is not None
        assert coe.get_mean_motion(Earth.EGM2008.gravitational_parameter) is not None
        assert (
            coe.get_argument_of_latitude_angular_rate(
                earth.get_gravitational_parameter(),
                earth.get_equatorial_radius(),
                earth.get_j2(),
            )
            is not None
        )
        assert coe.get_orbital_period(Earth.EGM2008.gravitational_parameter) is not None
        assert (
            coe.get_nodal_period(
                earth.get_gravitational_parameter(),
                earth.get_equatorial_radius(),
                earth.get_j2(),
            )
            is not None
        )
        assert coe.get_periapsis_radius() is not None
        assert coe.get_apoapsis_radius() is not None
        assert coe.get_semi_latus_rectum() is not None
        assert coe.get_radial_distance() is not None
        assert coe.get_angular_momentum(Earth.EGM2008.gravitational_parameter) is not None
        assert coe.get_SI_vector(COE.AnomalyType.TrueAnomaly) is not None
        assert coe.get_SI_vector(COE.AnomalyType.MeanAnomaly) is not None
        assert coe.get_SI_vector(COE.AnomalyType.EccentricAnomaly) is not None

    def test_anomaly_conversions(self):
        assert (
            COE.eccentric_anomaly_from_true_anomaly(Angle.degrees(0.0), 0.0) is not None
        )
        assert (
            COE.true_anomaly_from_eccentric_anomaly(Angle.degrees(0.0), 0.0) is not None
        )
        assert (
            COE.mean_anomaly_from_eccentric_anomaly(Angle.degrees(0.0), 0.0) is not None
        )
        assert (
            COE.eccentric_anomaly_from_mean_anomaly(Angle.degrees(0.0), 0.0, 0.0)
            is not None
        )

    def test_compute_methods(self, earth: Celestial):
        semi_latus_rectum: float = COE.compute_semi_latus_rectum(7000.0e3, 0.0)
        assert semi_latus_rectum is not None
        assert (
            COE.compute_angular_momentum(
                7000.0e3, 0.0, Earth.EGM2008.gravitational_parameter
            )
            is not None
        )
        assert (
            COE.compute_angular_momentum(
                semi_latus_rectum, Earth.EGM2008.gravitational_parameter
            )
            is not None
        )
        assert COE.compute_radial_distance(7000.0e3, 0.0, 0.0) is not None
        assert COE.compute_periapsis_radius(7000.0e3, 0.1) is not None
        assert COE.compute_apoapsis_radius(7000.0e3, 0.1) is not None
        assert (
            COE.compute_mean_motion(7000.0e3, Earth.EGM2008.gravitational_parameter)
            is not None
        )
        assert (
            COE.compute_orbital_period(7000.0e3, Earth.EGM2008.gravitational_parameter)
            is not None
        )
        assert (
            COE.compute_nodal_precession_rate(
                7000.0e3,
                0.1,
                Angle.degrees(56.0).in_radians(),
                Earth.EGM2008.gravitational_parameter,
                6.378137e6,
                1.08262668e-3,
            )
            is not None
        )
        assert (
            COE.compute_argument_of_latitude_angular_rate(
                (590.0 + 6378.137) * 1e3,
                0.001,
                Angle.degrees(97.0).in_radians(),
                earth.get_gravitational_parameter(),
                float(earth.get_equatorial_radius().in_meters()),
                float(earth.get_j2()),
            )
            is not None
        )

        assert (
            COE.compute_nodal_period(
                7000.0e3,
                0.001,
                Angle.degrees(97.0).in_radians(),
                Angle.degrees(90.0).in_radians(),
                Earth.EGM2008.gravitational_parameter,
                6.378137e6,
                1.08262668e-3,
            )
            is not None
        )

        assert COE.compute_ltan(Angle.degrees(270.0), Instant.J2000()) is not None
        assert (
            COE.compute_ltan(Angle.degrees(270.0), Instant.J2000(), Sun.default())
            is not None
        )
        assert COE.compute_mean_ltan(Angle.degrees(270.0), Instant.J2000()) is not None
        assert (
            COE.compute_mean_ltan(Angle.degrees(270.0), Instant.J2000(), Sun.default())
            is not None
        )
        assert COE.compute_ltdn(Angle.degrees(270.0), Instant.J2000()) is not None
        assert (
            COE.compute_ltdn(Angle.degrees(270.0), Instant.J2000(), Sun.default())
            is not None
        )
        assert COE.compute_mean_ltdn(Angle.degrees(270.0), Instant.J2000()) is not None
        assert (
            COE.compute_mean_ltdn(Angle.degrees(270.0), Instant.J2000(), Sun.default())
            is not None
        )
        assert (
            COE.compute_sun_synchronous_inclination(Length.meters(7130982.0), 0.0, earth)
            is not None
        )
        assert (
            COE.compute_raan_from_ltan(Time.parse("12:00:00"), Instant.J2000(), earth)
            is not None
        )

    def test_from_SI_vector(
        self,
        coe: COE,
        semi_major_axis: Length,
        eccentricity: float,
        inclination: Angle,
        raan: Angle,
        aop: Angle,
        true_anomaly: Angle,
    ):
        assert coe == COE.from_SI_vector(
            [
                semi_major_axis.in_meters(),
                eccentricity,
                inclination.in_radians(),
                raan.in_radians(),
                aop.in_radians(),
                true_anomaly.in_radians(),
            ],
            COE.AnomalyType.TrueAnomaly,
        )

    def test_string_from_element(self):
        element_str = COE.string_from_element(COE.Element.SemiMajorAxis)
        assert element_str == "SemiMajorAxis"

    def test_sun_synchronous(self, earth: Celestial):
        semi_major_axis: Length = Length.meters(7130982.0)
        local_time_at_ascending_node: Time = Time.parse("12:00:00")
        epoch: Instant = Instant.J2000()
        eccentricity: float = 0.0
        argument_of_latitude: Angle = Angle.degrees(30.0)

        assert (
            COE.sun_synchronous(
                semi_major_axis,
                local_time_at_ascending_node,
                epoch,
                earth,
                eccentricity,
                argument_of_latitude,
            )
            is not None
        )
        assert (
            COE.sun_synchronous(
                semi_major_axis, local_time_at_ascending_node, epoch, earth, eccentricity
            )
            is not None
        )
        assert (
            COE.sun_synchronous(
                semi_major_axis, local_time_at_ascending_node, epoch, earth
            )
            is not None
        )

    def test_geo_synchronous(self, earth: Celestial):
        epoch: Instant = Instant.J2000()
        inclination: Angle = Angle.degrees(0.01)
        longitude: Angle = Angle.degrees(0.0)

        assert COE.geo_synchronous(epoch, inclination, longitude, earth) is not None

    def test_circular(self):
        semi_major_axis: Length = Length.kilometers(7000.0)
        inclination: Angle = Angle.degrees(45.0)
        argument_of_latitude: Angle = Angle.degrees(30.0)

        assert (
            COE.circular(semi_major_axis, inclination, argument_of_latitude) is not None
        )
        assert COE.circular(semi_major_axis, inclination) is not None
        assert COE.circular(semi_major_axis) is not None

    def test_equatorial(self):
        semi_major_axis: Length = Length.kilometers(7000.0)
        eccentricity: float = 0.1
        true_anomaly: Angle = Angle.degrees(45.0)

        assert COE.equatorial(semi_major_axis, eccentricity, true_anomaly) is not None
        assert COE.equatorial(semi_major_axis, eccentricity) is not None
        assert COE.equatorial(semi_major_axis) is not None

    def test_frozen_orbit(
        self,
        semi_major_axis: Length,
        inclination: Angle,
    ):
        coe: COE = COE.frozen_orbit(
            semi_major_axis,
            Earth.EGM2008.equatorial_radius,
            Earth.EGM2008.J2,
            Earth.EGM2008.J3,
            inclination=inclination,
        )

        assert coe is not None
        assert isinstance(coe, COE)

        coe: COE = COE.frozen_orbit(
            semi_major_axis,
            Environment.default().get_celestial_object_with_name("Earth"),
        )

        assert coe is not None
        assert isinstance(coe, COE)

        earth = Environment.default().get_celestial_object_with_name("Earth")

        assert COE.frozen_orbit(semi_major_axis, earth, eccentricity=None) is not None
        assert COE.frozen_orbit(semi_major_axis, earth, eccentricity=0.0006) is not None
        assert (
            COE.frozen_orbit(
                semi_major_axis,
                Earth.EGM2008.equatorial_radius,
                Earth.EGM2008.J2,
                Earth.EGM2008.J3,
                eccentricity=None,
            )
            is not None
        )
        assert (
            COE.frozen_orbit(
                semi_major_axis,
                Earth.EGM2008.equatorial_radius,
                Earth.EGM2008.J2,
                Earth.EGM2008.J3,
                eccentricity=0.0006,
            )
            is not None
        )


class TestCOEFrame:
    def test_local_time_of_nodes_frame(self):
        from ostk.physics.coordinate import Frame
        from ostk.physics.time import DateTime, Scale

        instant = Instant.date_time(DateTime(2026, 1, 1, 0, 0, 0), Scale.UTC)
        raan = Angle.degrees(100.0)

        for compute in (
            COE.compute_ltan,
            COE.compute_ltdn,
            COE.compute_mean_ltan,
            COE.compute_mean_ltdn,
        ):
            assert compute(raan, instant) is not None
            assert compute(raan, instant, frame=Frame.CIRF()) is not None

    def test_raan_from_ltan_frame(self, earth: Celestial):
        from ostk.physics.coordinate import Frame
        from ostk.physics.time import DateTime, Scale

        epoch = Instant.date_time(DateTime(2026, 1, 1, 0, 0, 0), Scale.UTC)

        raan = COE.compute_raan_from_ltan(
            Time(10, 30, 0), epoch, earth, frame=Frame.CIRF()
        )

        assert raan is not None
        assert isinstance(raan, Angle)

    def test_sun_and_geo_synchronous_frame(self, earth: Celestial):
        from ostk.physics.coordinate import Frame
        from ostk.physics.time import DateTime, Scale

        epoch = Instant.date_time(DateTime(2026, 1, 1, 0, 0, 0), Scale.UTC)

        sso = COE.sun_synchronous(
            Length.kilometers(6878.0),
            Time(10, 30, 0),
            epoch,
            earth,
            frame=Frame.CIRF(),
        )

        assert sso is not None
        assert isinstance(sso, COE)

        geo = COE.geo_synchronous(
            epoch, Angle.degrees(0.01), Angle.degrees(30.0), earth, frame=Frame.CIRF()
        )

        assert geo is not None
        assert isinstance(geo, COE)
