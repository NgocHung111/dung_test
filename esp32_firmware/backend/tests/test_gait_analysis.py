import unittest

from app.services.gait_analysis import analyze_gait


class GaitAnalysisTests(unittest.TestCase):
    def test_calculates_cadence_interval_and_coefficient_of_variation(self) -> None:
        metrics = analyze_gait(step_timestamps_ms=[1000, 2000, 3000, 4000])

        self.assertEqual(metrics.step_intervals_ms, [1000.0, 1000.0, 1000.0])
        self.assertEqual(metrics.cadence_steps_per_minute, 60.0)
        self.assertEqual(metrics.mean_step_interval_ms, 1000.0)
        self.assertEqual(metrics.variability_cv_percent, 0.0)

    def test_returns_unavailable_metrics_without_step_timing(self) -> None:
        metrics = analyze_gait()

        self.assertIsNone(metrics.cadence_steps_per_minute)
        self.assertIsNone(metrics.mean_step_interval_ms)
        self.assertIsNone(metrics.variability_cv_percent)

    def test_rejects_non_increasing_timestamps(self) -> None:
        with self.assertRaises(ValueError):
            analyze_gait(step_timestamps_ms=[1000, 1000])

    def test_rejects_both_timing_inputs(self) -> None:
        with self.assertRaises(ValueError):
            analyze_gait(
                step_timestamps_ms=[1000, 2000],
                step_intervals_ms=[1000],
            )

    def test_discards_pause_and_uses_only_the_latest_walking_bout(self) -> None:
        metrics = analyze_gait(
            step_intervals_ms=[900, 1000, 1100, 300000, 700, 800, 900]
        )

        self.assertEqual(metrics.step_intervals_ms, [700.0, 800.0, 900.0])
        self.assertEqual(metrics.mean_step_interval_ms, 800.0)
        self.assertEqual(metrics.cadence_steps_per_minute, 75.0)
        self.assertEqual(metrics.ignored_pause_count, 1)

    def test_returns_no_gait_metrics_after_a_pause_until_walking_resumes(self) -> None:
        metrics = analyze_gait(step_intervals_ms=[900, 1000, 300000])

        self.assertEqual(metrics.step_intervals_ms, [])
        self.assertIsNone(metrics.cadence_steps_per_minute)
        self.assertIsNone(metrics.mean_step_interval_ms)
        self.assertIsNone(metrics.variability_cv_percent)
        self.assertEqual(metrics.ignored_pause_count, 1)


if __name__ == "__main__":
    unittest.main()
