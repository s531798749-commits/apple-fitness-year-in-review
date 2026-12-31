"""Exercise the compiled CLI against tiny, synthetic Apple Health exports."""
from pathlib import Path
import subprocess
import tempfile
import unittest
import zipfile

ROOT = Path(__file__).resolve().parent.parent
RENDER = ROOT / "build" / "Render"


def record(kind, value, unit, date="2024-01-01", start="10:00", end="11:00",
           source="Test Watch"):
    return (f'<Record type="HKQuantityTypeIdentifier{kind}" sourceName="{source}" '
            f'unit="{unit}" value="{value}" startDate="{date} {start}:00 +0800" '
            f'endDate="{date} {end}:00 +0800"/>')


def workout(kind, start, end, minutes):
    return (f'<Workout workoutActivityType="HKWorkoutActivityType{kind}" '
            f'startDate="2024-01-01 {start}:00 +0800" '
            f'endDate="2024-01-01 {end}:00 +0800" '
            f'duration="{minutes}" durationUnit="min"/>')


class ReportTests(unittest.TestCase):
    def run_report(self, body, mode="check", success=True, year=None, prefix="", lang=None):
        with tempfile.TemporaryDirectory() as directory:
            z = Path(directory) / "模拟 记录.zip"
            with zipfile.ZipFile(z, "w") as archive:
                archive.writestr("apple_health_export/export_cda.xml", "<ignored/>")
                archive.writestr("apple_health_export/export.xml",
                                 prefix + '<HealthData><ExportDate value="2024-02-29 20:00:00 +0800"/>'
                                 + body + "</HealthData>")
            args = [str(RENDER), z.name, directory, mode]
            if year:
                args.extend(["", str(year)])
            if lang:
                args.extend(["--lang", lang])
            result = subprocess.run(args, cwd=directory, text=True,
                                    capture_output=True, timeout=20)
            self.assertEqual(result.returncode == 0, success, result.stderr + result.stdout)
            return result.stdout if success else result.stderr

    def test_four_groups_and_time_rounding(self):
        text = self.run_report(
            workout("TraditionalStrengthTraining", "07:00", "07:31", 30.6)
            + workout("Walking", "08:00", "08:11", 10.6)
            + workout("Stairs", "09:00", "09:06", 5.3)
            + workout("Cycling", "10:00", "10:09", 8.3)
            + workout("Swimming", "11:00", "11:55", 55))
        self.assertIn("合计 4 次，0 小时 55 分钟，1 天", text)
        self.assertIn("排除 1 条", text)
        self.assertNotIn("其他训练", text)
        for name, length in zip(["传统力量训练", "爬坡", "爬楼", "骑行"], [31, 11, 5, 8]):
            self.assertIn(f"{name}  1 次，0 小时 {length} 分钟", text)

    def test_overlapping_and_adjacent(self):
        text = self.run_report(workout("Running", "08:00", "08:30", 30)
                               + workout("Walking", "08:20", "08:50", 30)
                               + workout("Walking", "08:50", "09:00", 10))
        self.assertIn("合计 2 次，1 小时 0 分钟，1 天", text)

    def test_overlap_across_sources(self):
        text = self.run_report(record("StepCount", 900, "count")
                               + record("StepCount", 800, "count", start="10:30",
                                        end="11:30", source="iPhone")
                               + record("DistanceWalkingRunning", 42195, "m"))
        self.assertIn("1300 步", text)
        self.assertIn("约 42 公里，折合 1.0 个全马", text)

    def test_energy_summary_wins_and_fallback(self):
        text = self.run_report(
            '<ActivitySummary dateComponents="2024-01-01" activeEnergyBurned="300" '
            'activeEnergyBurnedUnit="kcal"/>'
            + record("ActiveEnergyBurned", 500, "kcal")
            + record("ActiveEnergyBurned", 1673.6, "kJ", date="2024-02-29"))
        self.assertIn("活动 700 千卡，最高日 2 月 29 日，400 千卡", text)
        self.assertIn("59 天缺少活动摘要", text)

    def test_annual_endpoints_and_units(self):
        text = self.run_report(record("BodyMass", 70000, "g")
                               + record("BodyMass", 68, "kg", "2024-02-29")
                               + record("BodyFatPercentage", 0.215, "%")
                               + record("BodyFatPercentage", 19.5, "%", "2024-02-29"))
        self.assertIn("变化 -2.0 公斤", text)
        self.assertIn("变化 -2.0 个百分点", text)

    def test_single_day_no_change(self):
        text = self.run_report(record("BodyMass", 55, "kg"))
        self.assertNotIn("变化", text)
        self.assertIn("体脂率无记录", text)

    def test_previous_year(self):
        text = self.run_report(record("StepCount", 7, "count", "2023-02-28"), year=2023)
        self.assertIn("2023.01.01 — 2023.12.31", text)
        self.assertIn("7 步", text)

    def test_incomplete_full_year(self):
        error = self.run_report(record("StepCount", 1, "count"), "full", success=False)
        self.assertIn("12 月 31 日", error)

    def test_english_totals_match_chinese(self):
        body = (record("BodyMass", 70, "kg")
                + record("BodyFatPercentage", 0.22, "%")
                + record("BodyFatPercentage", 0.18, "%", "2024-02-29")
                + record("StepCount", 10001, "count")
                + record("DistanceWalkingRunning", 42195, "m")
                + workout("Walking", "08:00", "09:05", 65))
        zh = self.run_report(body, lang="zh")
        en = self.run_report(body, lang="en")
        self.assertIn("合计 1 次，1 小时 5 分钟，1 天", zh)
        self.assertIn("Workouts: 1 · 1 hr 5 min · Active days: 1", en)
        self.assertIn("Walks & Runs · 1×", en)
        self.assertIn("Jan 1 — Feb 29", en)
        self.assertIn("Change -4.0 percentage points", en)
        self.assertIn("Estimated steps: 10001", en)
        self.assertIn("Marathon equivalents: 1.0", en)
        self.assertNotRegex(en, r"[一-鿿]")

    def test_english_errors(self):
        self.assertIn("No usable", self.run_report("", lang="en", success=False))
        self.assertIn("expects zh or en", self.run_report("", lang="fr", success=False))

    def test_default_language(self):
        body = record("StepCount", 40, "count")
        self.assertEqual(self.run_report(body), self.run_report(body, lang="zh"))

    def test_zero_is_distinct_from_missing(self):
        text = self.run_report(record("StepCount", 0, "count")
                               + record("DistanceWalkingRunning", 0, "m")
                               + record("ActiveEnergyBurned", 0, "kcal"))
        self.assertIn("估算步数 0 步", text)
        self.assertIn("约 0 公里", text)
        self.assertIn("活动 0 千卡", text)

    def test_reject_future_samples_in_same_year(self):
        text = self.run_report(record("StepCount", 321, "count")
                               + record("DistanceWalkingRunning", 1200, "m", "2024-03-01"))
        self.assertNotIn("公里", text)

    def test_ignore_extra_xml(self):
        with tempfile.TemporaryDirectory() as directory:
            z = Path(directory) / "archive.zip"
            with zipfile.ZipFile(z, "w") as archive:
                archive.writestr("apple_health_export/metadata.xml", "<metadata/>")
                archive.writestr("apple_health_export/export.xml",
                                 '<HealthData><ExportDate value="2024-03-02"/>'
                                 + record("StepCount", 333, "count") + "</HealthData>")
            text = subprocess.run([RENDER, z, directory, "check"], text=True, capture_output=True)
            self.assertIn("333 步", text.stdout)

    def test_empty_export(self):
        self.assertIn("没有可用", self.run_report("", success=False))

    def test_entity_declarations_rejected(self):
        header = '<!DOCTYPE HealthData [<!ENTITY test "ignored">]>'
        self.assertIn("实体", self.run_report("", prefix=header, success=False))


if __name__ == "__main__":
    unittest.main(verbosity=2)
