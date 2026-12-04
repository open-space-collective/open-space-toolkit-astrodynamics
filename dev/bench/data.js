window.BENCHMARK_DATA = {
  "lastUpdate": 1796396770028,
  "repoUrl": "https://github.com/open-space-collective/open-space-toolkit-astrodynamics",
  "entries": {
    "Benchmark": [
      {
        "commit": {
          "author": {
            "email": "98616558+apaletta3@users.noreply.github.com",
            "name": "Antoine Paletta",
            "username": "apaletta3"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "ddc1924a0912bfafc89ef3a217ad21cfc2d98b1f",
          "message": "test: add new interpolators to tabulated model tests (#767)",
          "timestamp": "2026-11-17T11:28:36-08:00",
          "tree_id": "ace6c08f10031f625e49f69f9b14e454e7605538",
          "url": "https://github.com/open-space-collective/open-space-toolkit-astrodynamics/commit/ddc1924a0912bfafc89ef3a217ad21cfc2d98b1f"
        },
        "date": 1796124457062,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "Access | Ground Station <> TLE/iterations:10",
            "value": 213173722.1999856,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 183236647.5 ns\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (ITRF out) | 1 target | 2 weeks/iterations:3",
            "value": 260.6820586666648,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 260.57360599999976 ms\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (GCRF out) | 1 target | 2 weeks/iterations:3",
            "value": 1144.3039923333345,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 1144.0332553333335 ms\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (ITRF out) | 100 targets | 1 week | Elevation/iterations:3",
            "value": 61.32309666668334,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 61.24271933333366 ms\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | Spherical/iterations:10",
            "value": 1206696579.7000194,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 1206524021.2000003 ns\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | EGM1984 {100, 100}/iterations:10",
            "value": 3359860076.7999983,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 3359646002.700001 ns\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | EGM1996 {100, 100}/iterations:10",
            "value": 3344919022.900001,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 3344690342.5000005 ns\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | EGM2008 {100, 100}/iterations:10",
            "value": 3336972554.799979,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 3336741863.9000025 ns\nthreads: 1"
          },
          {
            "name": "BM_Segment_ConstantThrust_Intrack_550_to_580/iterations:1",
            "value": 0.32087300500006677,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 0.32081603900000744 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_Analytical_SMA_550_to_580/iterations:1",
            "value": 1.0982773689999021,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 1.0981704619999988 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_FiniteDifference_SMA_550_to_580/iterations:1",
            "value": 1.1819123380000747,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 1.1818258880000059 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_Analytical_Frozen_550_to_580/iterations:1",
            "value": 1.5072249009999723,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 1.5071649540000038 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_ConstantThrust_Intrack_DutyCycle_550_to_580/iterations:1",
            "value": 3.0844382329999007,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 3.084218958000008 s\nthreads: 1"
          },
          {
            "name": "BM_Sequence_QLaw_SSO_540_to_550_SMA_AoP/iterations:1",
            "value": 2.75342410199994,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 2.753004983000011 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_SSO_540_to_550_SMA_AoP/iterations:1",
            "value": 2.7173879099999567,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 2.7170598470000016 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_SSO_540_to_550_FullHorizon/iterations:1",
            "value": 49.67559544699998,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 49.67062993100001 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_SSO_540_to_550_ExtractManeuvers/iterations:1",
            "value": 0.011951208999903429,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 0.011948380999996289 s\nthreads: 1"
          },
          {
            "name": "BM_QLaw_CalculateThrustAccelerationAt",
            "value": 11.49424264072178,
            "unit": "us/iter",
            "extra": "iterations: 60332\ncpu: 11.492919147384402 us\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "vishwa2710@gmail.com",
            "name": "Vishwa Shah",
            "username": "vishwa2710"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "8fd662e89349ab352525b24d8efb1ecec18e422a",
          "message": "docs: move the example notebooks here from open-space-toolkit and update them to v18 (#769)\n\n* docs: move the Astrodynamics notebooks from the open-space-toolkit repository\n\nMoved verbatim from open-space-toolkit/notebooks/Astrodynamics into tutorials/python/notebooks.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\n\n* docs: update the notebooks to astrodynamics 18\n\n- Environment/Geometry getters: access_* -> get_*.\n- Undefined models/directories -> None or omitted (Earth.from_models,\n  EarthGravitationalModel); NumericalSolver.default_conditional -> default.\n- brouwerLyddaneMean module -> brouwer_lyddane_mean.\n- QLaw takes coe_domain (Osculating); Tabulated revolution number is last.\n- Pointing API: TrajectoryPointingTarget / PointingTarget with\n  direction_in_body_frame; constant_local_orbital_frame_pointing;\n  aligned_and_constrained_pointing.\n- TLE satellite name is the third argument; AccessTarget.get_position\n  takes the celestial body; Access AOS/LOS getters.\n- get_observed_states no longer repeats the start state, so drop [1:].\n- Cross platform validation: parse CSV values as floats.\n- Raw strings for LaTeX labels; %pip for the cesiumpy install.\n\nAll notebooks re-executed against astrodynamics 18.0.1. Cesium viewer\noutputs are left empty since they embed the Cesium Ion token.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\n\n* docs: render the tutorial notebooks from tutorials/python/notebooks\n\ndocs/notebooks links to tutorials/python/notebooks, and notebook.rst groups\nthem by topic. build-documentation no longer asks ostk-build-docs to fetch\nnotebooks from the open-space-toolkit repository. README links point to\nthe new location.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\n\n* docs: make the GMAT report destination configurable\n\nThe GMAT scripts wrote their CSV to an absolute path on a CI runner.\nUse a bare file name instead, which GMAT writes to the startup file's\nOUTPUT_PATH, and document in gmat_scripts/README.md how to point\nOUTPUT_PATH at the notebook's data directory. Replace the proprietary\ncopyright header with the repository's Apache License 2.0 header.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\n\n* docs: clock the nadir yaw-compensated profile on the sliding ground velocity\n\ntarget_velocity does not compensate for Earth rotation;\ntarget_sliding_ground_velocity does. Same trajectory and body direction.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\n\n* docs: clock the target-tracking yaw-compensated profile on the sliding ground velocity\n\ntarget_velocity does not compensate for Earth rotation;\ntarget_sliding_ground_velocity does. Same trajectory and body direction.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\n\n* docs: glob all tutorial notebooks recursively\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\n\n---------\n\nCo-authored-by: Claude Opus 5.5 <noreply@anthropic.com>",
          "timestamp": "2026-12-02T13:08:47-08:00",
          "tree_id": "b4dc4473b4e16ab95c496402fd309f4184b495de",
          "url": "https://github.com/open-space-collective/open-space-toolkit-astrodynamics/commit/8fd662e89349ab352525b24d8efb1ecec18e422a"
        },
        "date": 1796247095018,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "Access | Ground Station <> TLE/iterations:10",
            "value": 227874782.80000073,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 201244085.50000006 ns\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (ITRF out) | 1 target | 2 weeks/iterations:3",
            "value": 297.11408499999453,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 296.94390433333325 ms\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (GCRF out) | 1 target | 2 weeks/iterations:3",
            "value": 1252.9269796666729,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 1252.4596989999998 ms\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (ITRF out) | 100 targets | 1 week | Elevation/iterations:3",
            "value": 68.62586633333952,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 68.62305800000001 ms\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | Spherical/iterations:10",
            "value": 1328765913.8000038,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 1328633016.4000003 ns\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | EGM1984 {100, 100}/iterations:10",
            "value": 3186287700.90001,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 3186148023.499999 ns\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | EGM1996 {100, 100}/iterations:10",
            "value": 3185819489.099998,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 3185691292.4000006 ns\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | EGM2008 {100, 100}/iterations:10",
            "value": 3185488216.1000032,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 3185357310.100001 ns\nthreads: 1"
          },
          {
            "name": "BM_Segment_ConstantThrust_Intrack_550_to_580/iterations:1",
            "value": 0.3542508599999792,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 0.3542243579999962 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_Analytical_SMA_550_to_580/iterations:1",
            "value": 1.1737811939999574,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 1.1737306630000148 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_FiniteDifference_SMA_550_to_580/iterations:1",
            "value": 1.268950177000022,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 1.2688947400000075 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_Analytical_Frozen_550_to_580/iterations:1",
            "value": 1.6334168809999596,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 1.6333420190000112 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_ConstantThrust_Intrack_DutyCycle_550_to_580/iterations:1",
            "value": 3.78804166499998,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 3.7878856490000032 s\nthreads: 1"
          },
          {
            "name": "BM_Sequence_QLaw_SSO_540_to_550_SMA_AoP/iterations:1",
            "value": 2.9446628410000812,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 2.944513563999976 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_SSO_540_to_550_SMA_AoP/iterations:1",
            "value": 2.9391566220000414,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 2.939027828999997 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_SSO_540_to_550_FullHorizon/iterations:1",
            "value": 53.867344755999966,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 53.86354817099999 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_SSO_540_to_550_ExtractManeuvers/iterations:1",
            "value": 0.012606358000084583,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 0.012604037000016888 s\nthreads: 1"
          },
          {
            "name": "BM_QLaw_CalculateThrustAccelerationAt",
            "value": 11.874435610815269,
            "unit": "us/iter",
            "extra": "iterations: 58954\ncpu: 11.873659531159548 us\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "35860220+alex-liang3@users.noreply.github.com",
            "name": "Alex Liang",
            "username": "alex-liang3"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "89479a1443a93ae8f37e566b7767a51f8d28d849",
          "message": "fix: remove py.typed from stubs (#772)",
          "timestamp": "2026-12-04T14:37:12Z",
          "tree_id": "0ed5866440301a3ad2ca31efcc400486fa3333e2",
          "url": "https://github.com/open-space-collective/open-space-toolkit-astrodynamics/commit/89479a1443a93ae8f37e566b7767a51f8d28d849"
        },
        "date": 1796396768732,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "Access | Ground Station <> TLE/iterations:10",
            "value": 424350193.20000154,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 320633626.1000001 ns\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (ITRF out) | 1 target | 2 weeks/iterations:3",
            "value": 439.3320589999992,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 439.30327433333304 ms\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (GCRF out) | 1 target | 2 weeks/iterations:3",
            "value": 1836.2568580000127,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 1835.8837126666674 ms\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (ITRF out) | 100 targets | 1 week | Elevation/iterations:3",
            "value": 95.88367800000697,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 95.87448799999976 ms\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | Spherical/iterations:10",
            "value": 1924738398.2000089,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 1924590419.8999996 ns\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | EGM1984 {100, 100}/iterations:10",
            "value": 5024108255.900006,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 5023871091.799998 ns\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | EGM1996 {100, 100}/iterations:10",
            "value": 5017739159.200016,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 5017374203.100001 ns\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | EGM2008 {100, 100}/iterations:10",
            "value": 5013092497.299999,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 5012651013.199996 ns\nthreads: 1"
          },
          {
            "name": "BM_Segment_ConstantThrust_Intrack_550_to_580/iterations:1",
            "value": 0.5243487589998495,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 0.5243243799999959 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_Analytical_SMA_550_to_580/iterations:1",
            "value": 1.7419123590000254,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 1.741742740000035 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_FiniteDifference_SMA_550_to_580/iterations:1",
            "value": 1.8934117290000358,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 1.8932444919999796 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_Analytical_Frozen_550_to_580/iterations:1",
            "value": 2.419413979999945,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 2.419203280999966 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_ConstantThrust_Intrack_DutyCycle_550_to_580/iterations:1",
            "value": 5.38589199799992,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 5.38540151600003 s\nthreads: 1"
          },
          {
            "name": "BM_Sequence_QLaw_SSO_540_to_550_SMA_AoP/iterations:1",
            "value": 3.952145881999968,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 3.9517491139999947 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_SSO_540_to_550_SMA_AoP/iterations:1",
            "value": 3.9176343710000765,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 3.917151805000003 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_SSO_540_to_550_FullHorizon/iterations:1",
            "value": 74.09967213300001,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 74.09279421800002 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_SSO_540_to_550_ExtractManeuvers/iterations:1",
            "value": 0.0186972420000302,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 0.018696100999989085 s\nthreads: 1"
          },
          {
            "name": "BM_QLaw_CalculateThrustAccelerationAt",
            "value": 17.852975535014302,
            "unit": "us/iter",
            "extra": "iterations: 39158\ncpu: 17.851121558813066 us\nthreads: 1"
          }
        ]
      }
    ]
  }
}