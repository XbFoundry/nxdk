#!/usr/bin/env python3
"""Run an XBDK package test ISO in xemu and write JUnit from the serial log."""

import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import threading
import time
import xml.etree.ElementTree as ET
from pathlib import Path


CASE = re.compile(
    r"^NXDK_CASE (PASS|FAIL|SKIP) ([\w/]+) ([\w/]+) (\d+)\r?$", re.MULTILINE
)
RESULT = re.compile(r"^NXDK_RESULT ([01]) (\d+)\r?\n", re.MULTILINE)


def write_report(transcript, report):
    completion = RESULT.search(transcript)
    if completion is None:
        raise ValueError("Guest did not report that the tests finished")
    status, expected = map(int, completion.groups())
    cases = CASE.findall(transcript[: completion.start()])
    case_names = {case[1:3] for case in cases}
    if not cases or len(cases) != expected or len(case_names) != expected:
        raise ValueError(
            f"Expected {expected} unique guest results and "
            f"received {len(cases)}"
        )

    failed = sum(result == "FAIL" for result, *_ in cases)
    skipped = sum(result == "SKIP" for result, *_ in cases)
    suite = ET.Element("testsuite", name="XBDK on xemu", tests=str(expected),
                       failures=str(failed), skipped=str(skipped))
    for result, name, test, duration in cases:
        case = ET.SubElement(suite, "testcase", classname=name, name=test,
                             time=f"{int(duration) / 1000:.3f}")
        if result == "FAIL":
            ET.SubElement(
                case, "failure", message="See guest.log for the assertion"
            )
        elif result == "SKIP":
            ET.SubElement(case, "skipped")

    ET.indent(suite)
    ET.ElementTree(suite).write(report, encoding="utf-8", xml_declaration=True)
    print(f"{expected} guest tests, {failed} failed, {skipped} skipped")
    return int(status != 0 or failed != 0 or skipped == expected)


def wait_for_guest(process, log, timeout):
    deadline = time.monotonic() + timeout
    gamepad_pressed = False
    gamepad_released = False
    while time.monotonic() < deadline:
        transcript = (
            log.read_text(encoding="utf-8", errors="replace")
            if log.exists()
            else ""
        )
        if RESULT.search(transcript):
            return transcript
        if process.poll() is not None:
            raise RuntimeError(
                f"xemu exited with status {process.returncode} "
                "before guest tests finished"
            )
        if not gamepad_pressed and "NXDK_GAMEPAD_READY\n" in transcript:
            # Xemu maps the A key to the emulated gamepad's A button.
            subprocess.run(
                ["xdotool", "search", "--onlyvisible", "--limit", "1",
                 "--name", "^xemu", "windowfocus", "--sync", "keydown", "a"],
                check=True, timeout=5,
            )
            gamepad_pressed = True
        if not gamepad_released and "NXDK_GAMEPAD_PRESSED\n" in transcript:
            subprocess.run(["xdotool", "keyup", "a"], check=True, timeout=5)
            gamepad_released = True
        time.sleep(0.25)
    raise RuntimeError(f"Guest tests did not finish within {timeout} seconds")


def copy_emulator_output(stream, host_log):
    terminal = sys.stdout.buffer
    for line in stream:
        host_log.write(line)
        if terminal is not None:
            try:
                terminal.write(line)
                terminal.flush()
            except BrokenPipeError:
                terminal = None


def run_emulator(args):
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    guest_log = output / "guest.log"
    report = output / "junit.xml"
    guest_log.unlink(missing_ok=True)
    report.unlink(missing_ok=True)

    with tempfile.TemporaryDirectory(prefix="xemu-", dir=output) as scratch:
        scratch_path = Path(scratch)
        config = scratch_path / "xemu.toml"
        files = {
            "bootrom_path": args.boot_rom,
            "flashrom_path": args.bios,
            "hdd_path": args.disk,
            "eeprom_path": scratch_path / "eeprom.bin",
        }
        config.write_text(
            "[general]\nshow_welcome = false\nskip_boot_anim = true\n"
            '[input.bindings]\nport1 = "keyboard"\n'
            "[net]\nenable = false\n[sys.files]\n"
            + "".join(
                f"{key} = {json.dumps(value.as_posix(), ensure_ascii=False)}\n"
                for key, value in files.items() if value is not None
            ),
            encoding="utf-8",
        )
        # QEMU uses a doubled comma for a literal comma in an option value.
        serial_log = guest_log.as_posix().replace(",", ",,")
        command = [
            args.xemu, "-config_path", str(config), "-dvd_path", str(args.iso),
            "-no-user-config", "-snapshot", "-nic", "none",
            "-device", "lpc47m157",
            "-chardev", f"stdio,id=guest,logfile={serial_log}",
            "-serial", "chardev:guest",
        ]
        env = os.environ.copy()
        env.setdefault("SDL_AUDIODRIVER", "dummy")
        env.setdefault("SDL_AUDIO_DRIVER", "dummy")
        env.update(
            XDG_CONFIG_HOME=scratch, XDG_DATA_HOME=scratch,
            XDG_CACHE_HOME=scratch, TMPDIR=scratch,
        )
        options = {}
        if os.name == "nt":
            env.update(
                APPDATA=scratch, LOCALAPPDATA=scratch,
                TEMP=scratch, TMP=scratch,
            )
            startup = subprocess.STARTUPINFO()
            startup.dwFlags |= subprocess.STARTF_USESHOWWINDOW
            startup.wShowWindow = subprocess.SW_HIDE
            options = {
                "startupinfo": startup,
                "creationflags": subprocess.CREATE_NO_WINDOW,
            }

        with (output / "host.log").open("wb") as host_log:
            with subprocess.Popen(
                command, env=env, stdin=subprocess.DEVNULL,
                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, **options,
            ) as process:
                console = threading.Thread(
                    target=copy_emulator_output,
                    args=(process.stdout, host_log),
                )
                console.start()
                try:
                    transcript = wait_for_guest(
                        process, guest_log, args.timeout
                    )
                finally:
                    if process.poll() is None:
                        process.terminate()
                        try:
                            process.wait(timeout=5)
                        except subprocess.TimeoutExpired:
                            process.kill()
                            process.wait()
                    console.join()
    return write_report(transcript, report)


def existing_file(path):
    candidate = Path(path).resolve()
    if not candidate.is_file():
        raise argparse.ArgumentTypeError(f"File does not exist: {path}")
    return candidate


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--xemu", default="xemu", help="xemu executable or command on PATH"
    )
    parser.add_argument("--iso", required=True, type=existing_file)
    parser.add_argument(
        "--boot-rom", type=existing_file, help="optional MCPX boot ROM"
    )
    parser.add_argument("--bios", required=True, type=existing_file)
    parser.add_argument("--disk", required=True, type=existing_file)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--timeout", type=int, default=120)
    args = parser.parse_args()
    if args.timeout <= 0:
        parser.error("--timeout must be positive")
    executable = shutil.which(args.xemu)
    if not executable:
        parser.error(f"xemu executable was not found: {args.xemu}")
    args.xemu = str(Path(executable).resolve())
    try:
        return run_emulator(args)
    except (
        OSError, RuntimeError, ValueError, subprocess.SubprocessError
    ) as error:
        parser.exit(
            1, f"{error}. See host.log and guest.log in {args.output}.\n"
        )


if __name__ == "__main__":
    raise SystemExit(main())
