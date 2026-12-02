"""Exercise JUnit conversion without requiring firmware or an emulator."""

import runpy
import tempfile
import unittest
import xml.etree.ElementTree as ET
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path


runner = Path(__file__).with_name("run-xemu-tests.py")
convert_report = runpy.run_path(str(runner))["write_report"]


def write_report(transcript, output):
    with redirect_stdout(StringIO()):
        return convert_report(transcript, output)


class XemuReportTests(unittest.TestCase):
    def test_pass_and_skip(self):
        with tempfile.TemporaryDirectory() as scratch:
            report = Path(scratch) / "junit.xml"
            transcript = (
                "BIOS startup\r\n"
                "NXDK_CASE PASS Guest BasicCheck 5\r\n"
                "NXDK_CASE SKIP Guest OptionalCheck 1\r\n"
                "NXDK_RESULT 0 2\r\n"
            )
            self.assertEqual(write_report(transcript, report), 0)
            suite = ET.parse(report).getroot()
            self.assertEqual(suite.get("tests"), "2")
            self.assertEqual(suite.get("skipped"), "1")
            self.assertEqual(suite.find("testcase").get("time"), "0.005")
            self.assertIsNotNone(suite.find("testcase/skipped"))

    def test_failure_and_total_skip_return_error(self):
        for status, result in [("FAIL", "1"), ("FAIL", "0"), ("SKIP", "0")]:
            with self.subTest(status=status, result=result):
                with tempfile.TemporaryDirectory() as scratch:
                    report = Path(scratch) / "junit.xml"
                    transcript = (
                        f"NXDK_CASE {status} Guest BasicCheck 2\n"
                        f"NXDK_RESULT {result} 1\n"
                    )
                    self.assertEqual(write_report(transcript, report), 1)
                    suite = ET.parse(report).getroot()
                    failures = str(int(status == "FAIL"))
                    self.assertEqual(suite.get("failures"), failures)

    def test_rejects_missing_or_duplicate_results(self):
        record = "NXDK_CASE PASS Guest BasicCheck 5\n"
        for transcript in [record, record + "NXDK_RESULT 0 2\n",
                           record * 2 + "NXDK_RESULT 0 2\n"]:
            with self.subTest(transcript=transcript):
                with tempfile.TemporaryDirectory() as scratch:
                    report = Path(scratch) / "junit.xml"
                    with self.assertRaises(ValueError):
                        write_report(transcript, report)
                    self.assertFalse(report.exists())


if __name__ == "__main__":
    unittest.main()
