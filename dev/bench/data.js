window.BENCHMARK_DATA = {
  "lastUpdate": 1798055335745,
  "repoUrl": "https://github.com/open-space-collective/open-space-toolkit-astrodynamics",
  "entries": {
    "Benchmark": [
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
          "id": "c10e1d663d85cb9ec2923aebe4c71ceba6bdc11e",
          "message": "perf: stream fixed-target access intervals and compare elevations in sine space (#771)\n\n* perf: stream fixed-target access intervals and compare elevations in sine space\n\nGenerator::computeAccessesForFixedTargets spent almost all of its time on the\ncoarse grid scan:\n\n- Visibility was stored in a dense (steps x targets) MatrixXi filled one row\n  per step. With column-major storage every row write is strided, and the\n  matrix is O(steps x targets) memory (3.5 GB for 10,000 targets over a day\n  at 1 s). Intervals are now built while stepping, from each target's\n  visibility transitions, with O(targets) memory.\n- The ElevationInterval filter re-normalized every target direction and\n  allocated three 3xN temporaries at every step, then took an asin per\n  target. Directions are now normalized once, and the bounds are compared in\n  sine space (elevation is monotonic in its sine over [-90, 90] deg).\n\nAccesses are unchanged (bit-identical on 10,000 targets over 24 h at 60, 10\nand 1 s steps). 10,000 targets, 24 h, elevation 60-90 deg, Release: 5.83 s ->\n0.53 s at a 10 s step, 35.4 s -> 4.6 s at a 1 s step.\n\nAdds a test checking the batched coarse intervals against a brute-force\nper-instant elevation oracle, including runs open at both ends of the\nanalysis interval and passes split by an upper elevation bound.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\n\n* perf: vectorize the fixed-target elevation interval filter\n\nEvaluate the elevation bounds of all targets with one (targets x 3) matrix-vector\nproduct and element-wise array operations, using precomputed target directions\nand norms, and compare against sin(bound) * range to avoid a division. About\n1.4x faster than the per-target loop on 10,000 targets.\n\nAlso address review comments: drop the coarse-interval oracle test and an\nobsolete comment, and trim the computeAccessesForFixedTargets documentation.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\n\n* Apply batched suggestions from code review\n\nCo-authored-by: Antoine Paletta <98616558+apaletta3@users.noreply.github.com>\n\n* docs: align the Access Generator Python docstrings with Generator.hpp\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\n\n* docs: AccessTarget position is only defined for fixed targets\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\n\n* refactor: remove the unused Generator::ComputeIntervals\n\nThe fixed-target path now builds access intervals while stepping, so the private\nhelper that converted a dense in-access flag series into intervals has no callers.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\n\n* style: clang-format Generator.cpp\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\n\n* Apply suggestion from @apaletta3\n\nCo-authored-by: Antoine Paletta <98616558+apaletta3@users.noreply.github.com>\n\n* style: clang-format Generator.hpp\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\n\n---------\n\nCo-authored-by: Claude Opus 5.5 <noreply@anthropic.com>\nCo-authored-by: Antoine Paletta <98616558+apaletta3@users.noreply.github.com>",
          "timestamp": "2026-12-15T13:10:03-08:00",
          "tree_id": "5480f135ee148a4ffb5f66dbe29a52bfdb63f525",
          "url": "https://github.com/open-space-collective/open-space-toolkit-astrodynamics/commit/c10e1d663d85cb9ec2923aebe4c71ceba6bdc11e"
        },
        "date": 1797370396388,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "Access | Ground Station <> TLE/iterations:10",
            "value": 409098695.4999835,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 198727436.70000005 ns\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (ITRF out) | 1 target | 2 weeks/iterations:3",
            "value": 257.39865633333164,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 257.3065326666667 ms\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (GCRF out) | 1 target | 2 weeks/iterations:3",
            "value": 1107.6202039999998,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 1107.5340716666667 ms\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (ITRF out) | 100 targets | 1 week | Elevation/iterations:3",
            "value": 46.70572766663857,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 46.67747933333347 ms\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | Spherical/iterations:10",
            "value": 1220833608.5999918,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 1220760835.4000006 ns\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | EGM1984 {100, 100}/iterations:10",
            "value": 3365218998.299997,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 3365106149.599999 ns\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | EGM1996 {100, 100}/iterations:10",
            "value": 3340781947.500011,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 3340648209.499999 ns\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | EGM2008 {100, 100}/iterations:10",
            "value": 3445252545.5000114,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 3445133583.399999 ns\nthreads: 1"
          },
          {
            "name": "BM_Segment_ConstantThrust_Intrack_550_to_580/iterations:1",
            "value": 0.327832755999907,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 0.32781069900001114 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_Analytical_SMA_550_to_580/iterations:1",
            "value": 1.1280452870000772,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 1.1279947759999942 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_FiniteDifference_SMA_550_to_580/iterations:1",
            "value": 1.207520734999889,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 1.2074619290000044 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_Analytical_Frozen_550_to_580/iterations:1",
            "value": 1.5760595400000739,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 1.5759969689999878 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_ConstantThrust_Intrack_DutyCycle_550_to_580/iterations:1",
            "value": 3.1440748490001624,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 3.1426709110000104 s\nthreads: 1"
          },
          {
            "name": "BM_Sequence_QLaw_SSO_540_to_550_SMA_AoP/iterations:1",
            "value": 2.84516178399997,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 2.8449903450000136 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_SSO_540_to_550_SMA_AoP/iterations:1",
            "value": 2.77056652400006,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 2.7704631639999775 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_SSO_540_to_550_FullHorizon/iterations:1",
            "value": 39.744801262000124,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 39.74298515199999 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_SSO_540_to_550_ExtractManeuvers/iterations:1",
            "value": 0.011664816000006795,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 0.01166371899998353 s\nthreads: 1"
          },
          {
            "name": "BM_QLaw_CalculateThrustAccelerationAt",
            "value": 11.29590115107044,
            "unit": "us/iter",
            "extra": "iterations: 61508\ncpu: 11.295417197763078 us\nthreads: 1"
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
          "id": "b6fc12334eec68a6f7526f256cad4b65de1b5925",
          "message": "perf: skip state construction for hidden fixed targets (#779)\n\nThe visibility mask already short-circuits the state filter, but the\ncoarse scan still evaluates every fixed target's trajectory at each\ninstant. Move getStateAt inside the visibility check so only targets\nthat reach the filter incur that cost.\n\nCover callback selection in a mixed batch and benchmark a pass-through\nfilter alongside the existing 100-target case.\n\nCo-authored-by: aurichj <5396181+aurichj@users.noreply.github.com>",
          "timestamp": "2026-12-17T16:21:26-08:00",
          "tree_id": "c549494cd7433533d5f8b3aad0e8ca1f6c529ae9",
          "url": "https://github.com/open-space-collective/open-space-toolkit-astrodynamics/commit/b6fc12334eec68a6f7526f256cad4b65de1b5925"
        },
        "date": 1797555097201,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "Access | Ground Station <> TLE/iterations:10",
            "value": 366261113.3999917,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 320505883.8 ns\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (ITRF out) | 1 target | 2 weeks/iterations:3",
            "value": 438.8102509999878,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 438.7211803333336 ms\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (GCRF out) | 1 target | 2 weeks/iterations:3",
            "value": 1832.2889626666665,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 1831.9063936666669 ms\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (ITRF out) | 100 targets | 1 week | Elevation/iterations:3",
            "value": 70.44163133332404,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 70.43149566666666 ms\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (ITRF out) | 100 targets | 1 week | Elevation + state filter/iterations:3",
            "value": 115.03646966665808,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 114.97658266666731 ms\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | Spherical/iterations:10",
            "value": 1920731712.6000018,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 1920521083.7 ns\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | EGM1984 {100, 100}/iterations:10",
            "value": 5015245319.800021,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 5014968621.400001 ns\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | EGM1996 {100, 100}/iterations:10",
            "value": 5016115221.000007,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 5015767939.800001 ns\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | EGM2008 {100, 100}/iterations:10",
            "value": 5016041910.599983,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 5015755135.999998 ns\nthreads: 1"
          },
          {
            "name": "BM_Segment_ConstantThrust_Intrack_550_to_580/iterations:1",
            "value": 0.5227286550000372,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 0.5226853590000076 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_Analytical_SMA_550_to_580/iterations:1",
            "value": 1.735176661999958,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 1.7350631619999888 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_FiniteDifference_SMA_550_to_580/iterations:1",
            "value": 1.884365088999857,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 1.8842240870000069 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_Analytical_Frozen_550_to_580/iterations:1",
            "value": 2.4129339759997492,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 2.41277120099997 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_ConstantThrust_Intrack_DutyCycle_550_to_580/iterations:1",
            "value": 5.327149626999926,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 5.326807525999982 s\nthreads: 1"
          },
          {
            "name": "BM_Sequence_QLaw_SSO_540_to_550_SMA_AoP/iterations:1",
            "value": 4.793952118999869,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 4.793471221999994 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_SSO_540_to_550_SMA_AoP/iterations:1",
            "value": 4.825075238999943,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 4.824774854999987 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_SSO_540_to_550_FullHorizon/iterations:1",
            "value": 91.8187914340001,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 91.81201748699996 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_SSO_540_to_550_ExtractManeuvers/iterations:1",
            "value": 0.01860822300000109,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 0.018607052999982443 s\nthreads: 1"
          },
          {
            "name": "BM_QLaw_CalculateThrustAccelerationAt",
            "value": 17.92685553058535,
            "unit": "us/iter",
            "extra": "iterations: 39164\ncpu: 17.926072311306292 us\nthreads: 1"
          }
        ]
      },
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
          "id": "f0689d854f0b8b35ed23800a6f542076f66adb89",
          "message": "feat: add nodal period computation (#780)\n\n* feat: add nodal period computation\n\n* fix: address vishwa's feedback",
          "timestamp": "2026-12-18T02:22:06Z",
          "tree_id": "e984b8b500716ba8d09a9826554c7093c9a639a0",
          "url": "https://github.com/open-space-collective/open-space-toolkit-astrodynamics/commit/f0689d854f0b8b35ed23800a6f542076f66adb89"
        },
        "date": 1797562442088,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "Access | Ground Station <> TLE/iterations:10",
            "value": 398160939.20001096,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 254947803.6999999 ns\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (ITRF out) | 1 target | 2 weeks/iterations:3",
            "value": 362.66720233332234,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 362.60787133333315 ms\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (GCRF out) | 1 target | 2 weeks/iterations:3",
            "value": 1582.931100333326,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 1582.7033696666667 ms\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (ITRF out) | 100 targets | 1 week | Elevation/iterations:3",
            "value": 56.57374233334167,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 56.57269633333328 ms\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (ITRF out) | 100 targets | 1 week | Elevation + state filter/iterations:3",
            "value": 86.66710233334622,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 86.66389566666646 ms\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | Spherical/iterations:10",
            "value": 1679492978.4999852,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 1679362505.6 ns\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | EGM1984 {100, 100}/iterations:10",
            "value": 4368707795.499994,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 4368332288.199999 ns\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | EGM1996 {100, 100}/iterations:10",
            "value": 4367557595.999994,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 4367100740.500002 ns\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | EGM2008 {100, 100}/iterations:10",
            "value": 4371228153.800007,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 4370818381.399998 ns\nthreads: 1"
          },
          {
            "name": "BM_Segment_ConstantThrust_Intrack_550_to_580/iterations:1",
            "value": 0.4459648829999878,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 0.44593724000000634 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_Analytical_SMA_550_to_580/iterations:1",
            "value": 1.4948781390000931,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 1.4947104799999806 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_FiniteDifference_SMA_550_to_580/iterations:1",
            "value": 1.601934513999936,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 1.6017289719999894 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_Analytical_Frozen_550_to_580/iterations:1",
            "value": 2.070971974000031,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 2.0707707900000116 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_ConstantThrust_Intrack_DutyCycle_550_to_580/iterations:1",
            "value": 4.362563094000052,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 4.361828700000018 s\nthreads: 1"
          },
          {
            "name": "BM_Sequence_QLaw_SSO_540_to_550_SMA_AoP/iterations:1",
            "value": 4.096012175999931,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 4.095607460999986 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_SSO_540_to_550_SMA_AoP/iterations:1",
            "value": 4.078579429999991,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 4.077936383000008 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_SSO_540_to_550_FullHorizon/iterations:1",
            "value": 78.07983383699991,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 78.07169726099997 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_SSO_540_to_550_ExtractManeuvers/iterations:1",
            "value": 0.015050923999979204,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 0.015049060000023928 s\nthreads: 1"
          },
          {
            "name": "BM_QLaw_CalculateThrustAccelerationAt",
            "value": 14.41798406890477,
            "unit": "us/iter",
            "extra": "iterations: 48647\ncpu: 14.415550928114001 us\nthreads: 1"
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
          "id": "1270663b36ab67da1a94a44f313fde9bcb21cf5f",
          "message": "fix: disable effectivity gating in the ungated QLaw (#782)\n\n* fix: disable effectivity gating in the ungated QLaw\n\nQLaw::constructUngatedGuidanceLaw set the absolute and relative effectivity\nthresholds to 0.0 instead of disabling them. The effectivities are evaluated\nagainst a discretized true anomaly grid, so in between the two grid points\nsurrounding the least effective true anomaly the current thrust can be\nmarginally less effective than every sampled one, yielding a (slightly)\nnegative relative effectivity which a 0.0 threshold still gates.\n\nSegment relies on the ungated guidance law thrusting throughout a maneuver\ninterval (e.g. intervals produced by the maximum maneuver duration / duty\ncycle strategies, and maneuver extraction). A zero-thrust state inside such\nan interval made extractManeuvers throw \"Negative mass flow rate at index N\nafter a zero mass flow rate\".\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\n\n* Apply suggestion from @vishwa2710\n\n* Apply batched suggestions from code review\n\nCo-authored-by: Pau Hebrero <65550121+phc1990@users.noreply.github.com>\n\n---------\n\nCo-authored-by: Claude Opus 5.5 <noreply@anthropic.com>\nCo-authored-by: Pau Hebrero <65550121+phc1990@users.noreply.github.com>",
          "timestamp": "2026-12-23T18:01:09Z",
          "tree_id": "223a37d90a60faa121efbc43484ef51b459f53ee",
          "url": "https://github.com/open-space-collective/open-space-toolkit-astrodynamics/commit/1270663b36ab67da1a94a44f313fde9bcb21cf5f"
        },
        "date": 1798050294098,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "Access | Ground Station <> TLE/iterations:10",
            "value": 370057752.90000427,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 178116604.90000004 ns\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (ITRF out) | 1 target | 2 weeks/iterations:3",
            "value": 248.6525573333438,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 248.6378483333332 ms\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (GCRF out) | 1 target | 2 weeks/iterations:3",
            "value": 1073.0252616666764,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 1072.5840059999998 ms\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (ITRF out) | 100 targets | 1 week | Elevation/iterations:3",
            "value": 43.39697066666304,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 43.39652766666665 ms\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (ITRF out) | 100 targets | 1 week | Elevation + state filter/iterations:3",
            "value": 68.62469133333586,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 68.62523366666669 ms\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | Spherical/iterations:10",
            "value": 1149136633.3000088,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 1149015763.000001 ns\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | EGM1984 {100, 100}/iterations:10",
            "value": 3194608350.300001,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 3194330192.3 ns\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | EGM1996 {100, 100}/iterations:10",
            "value": 3205791569.400003,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 3205618934.1 ns\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | EGM2008 {100, 100}/iterations:10",
            "value": 3193672254.199987,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 3193520092.4999976 ns\nthreads: 1"
          },
          {
            "name": "BM_Segment_ConstantThrust_Intrack_550_to_580/iterations:1",
            "value": 0.30470017199996846,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 0.3046952119999986 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_Analytical_SMA_550_to_580/iterations:1",
            "value": 1.0167484140000056,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 1.0166714340000027 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_FiniteDifference_SMA_550_to_580/iterations:1",
            "value": 1.0932507349999696,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 1.0932229649999954 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_Analytical_Frozen_550_to_580/iterations:1",
            "value": 1.4273442429999932,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 1.4272602729999875 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_ConstantThrust_Intrack_DutyCycle_550_to_580/iterations:1",
            "value": 2.923328199000025,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 2.923089993000005 s\nthreads: 1"
          },
          {
            "name": "BM_Sequence_QLaw_SSO_540_to_550_SMA_AoP/iterations:1",
            "value": 2.8304211189999933,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 2.830199800999992 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_SSO_540_to_550_SMA_AoP/iterations:1",
            "value": 2.816417578000028,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 2.8161946249999943 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_SSO_540_to_550_FullHorizon/iterations:1",
            "value": 54.38689946000005,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 54.382655682000006 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_SSO_540_to_550_ExtractManeuvers/iterations:1",
            "value": 0.007074348999992708,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 0.007072821999997814 s\nthreads: 1"
          },
          {
            "name": "BM_QLaw_CalculateThrustAccelerationAt",
            "value": 10.902853876327942,
            "unit": "us/iter",
            "extra": "iterations: 62714\ncpu: 10.902372101923183 us\nthreads: 1"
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
          "id": "5cea1b88715149cbecad27c12daa9923b2943258",
          "message": "fix: only thrust within accepted maneuvers in constrained segments (#783)\n\n* fix: only thrust within accepted maneuvers in constrained segments\n\nWhen solving a maneuver segment with maneuver constraints, gated thrust arcs\nthat were completed within a single integration step (i.e. whose solution had\ntwo states or less) were not extracted as candidate maneuvers, and their\nthrusting states were appended to the segment solution as is. The solution\ntherefore consumed propellant in arcs that bypassed the maneuver constraints\n(e.g. shorter than the minimum maneuver duration), and which were not part of\nthe extracted maneuvers.\n\n- Extract candidate maneuvers from short thrust arcs too, so that they are\n  subjected to the maneuver constraints (and coasted if rejected).\n- Coast through a thrust arc from which no maneuver can be extracted, rather\n  than adding its thrusting states.\n- Re-solve accepted candidate maneuvers with the ungated guidance law over\n  their interval, as the gated guidance law can switch the thrust off within an\n  integration step without being detected, making the solution consume less\n  propellant than its extracted maneuvers.\n- Skip non-thrusting blocks when extracting maneuvers.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\n\n* test: reference the fix in the thrust arcs regression test\n\nCo-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>\n\n---------\n\nCo-authored-by: Claude Opus 5.5 <noreply@anthropic.com>",
          "timestamp": "2026-12-23T19:15:30Z",
          "tree_id": "567c18b407bfce8e49e153681df831cc50ba8b09",
          "url": "https://github.com/open-space-collective/open-space-toolkit-astrodynamics/commit/5cea1b88715149cbecad27c12daa9923b2943258"
        },
        "date": 1798055334804,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "Access | Ground Station <> TLE/iterations:10",
            "value": 490734989.99999857,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 323487142.8 ns\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (ITRF out) | 1 target | 2 weeks/iterations:3",
            "value": 450.9488583333147,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 450.79721266666644 ms\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (GCRF out) | 1 target | 2 weeks/iterations:3",
            "value": 1912.7877346666462,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 1912.488489 ms\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (ITRF out) | 100 targets | 1 week | Elevation/iterations:3",
            "value": 72.12980333330658,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 72.11979333333336 ms\nthreads: 1"
          },
          {
            "name": "Access | Tabulated (ITRF out) | 100 targets | 1 week | Elevation + state filter/iterations:3",
            "value": 119.27598566668014,
            "unit": "ms/iter",
            "extra": "iterations: 3\ncpu: 119.26144833333414 ms\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | Spherical/iterations:10",
            "value": 2025066010.2999973,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 2024876514.7999992 ns\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | EGM1984 {100, 100}/iterations:10",
            "value": 4874053840.1999855,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 4873637755.900001 ns\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | EGM1996 {100, 100}/iterations:10",
            "value": 4879108915.900008,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 4878644573.6 ns\nthreads: 1"
          },
          {
            "name": "Propagation | Numerical | EGM2008 {100, 100}/iterations:10",
            "value": 4876332000.399986,
            "unit": "ns/iter",
            "extra": "iterations: 10\ncpu: 4875802633.199995 ns\nthreads: 1"
          },
          {
            "name": "BM_Segment_ConstantThrust_Intrack_550_to_580/iterations:1",
            "value": 0.6117302460000928,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 0.6116640049999944 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_Analytical_SMA_550_to_580/iterations:1",
            "value": 1.7782070920000024,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 1.778092966999992 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_FiniteDifference_SMA_550_to_580/iterations:1",
            "value": 1.9028972189998967,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 1.9027466269999707 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_Analytical_Frozen_550_to_580/iterations:1",
            "value": 2.6452962529999695,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 2.6450873650000233 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_ConstantThrust_Intrack_DutyCycle_550_to_580/iterations:1",
            "value": 5.316833493000104,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 5.316365519000016 s\nthreads: 1"
          },
          {
            "name": "BM_Sequence_QLaw_SSO_540_to_550_SMA_AoP/iterations:1",
            "value": 5.498937183999942,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 5.498325691000019 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_SSO_540_to_550_SMA_AoP/iterations:1",
            "value": 5.4818851219998805,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 5.481381628999998 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_SSO_540_to_550_FullHorizon/iterations:1",
            "value": 63.79577856699996,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 63.78916349899998 s\nthreads: 1"
          },
          {
            "name": "BM_Segment_QLaw_SSO_540_to_550_ExtractManeuvers/iterations:1",
            "value": 0.010314805000007254,
            "unit": "s/iter",
            "extra": "iterations: 1\ncpu: 0.010313498000016352 s\nthreads: 1"
          },
          {
            "name": "BM_QLaw_CalculateThrustAccelerationAt",
            "value": 17.173525355762578,
            "unit": "us/iter",
            "extra": "iterations: 40898\ncpu: 17.171875079466417 us\nthreads: 1"
          }
        ]
      }
    ]
  }
}