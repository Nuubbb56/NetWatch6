"""Serve and monitor a temporary NetWatch6 demo on a loopback interface."""

import argparse
from datetime import datetime, timezone
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
import json
from pathlib import Path
import subprocess
import tarfile
from tempfile import TemporaryDirectory
from threading import Thread
from time import monotonic, sleep
from urllib.error import HTTPError, URLError
from urllib.request import urlopen


def collect_samples(base_url, process, report):
    last_timestamp = None
    samples = 0
    deadline = monotonic() + 25
    while samples < 3 and monotonic() < deadline:
        if process.poll() is not None:
            raise RuntimeError(f"NetWatch6 exited before monitoring finished: {process.returncode}")
        try:
            with urlopen(f"{base_url}/status.json", timeout=2) as response:
                if response.headers.get_content_type() != "application/json":
                    raise ValueError("Unexpected status media type")
                status = json.load(response)
        except HTTPError as error:
            if error.code != 404 or samples > 0:
                raise
            sleep(0.25)
            continue
        except URLError:
            if samples > 0:
                raise
            sleep(0.25)
            continue

        if status["schema_version"] != 1 or status["simulated"] is not True or not status["devices"]:
            raise ValueError("Unexpected status data")
        timestamp = datetime.fromisoformat(status["collected_at"].replace("Z", "+00:00"))
        age = (datetime.now(timezone.utc) - timestamp).total_seconds()
        if not 0 <= age <= 8:
            raise RuntimeError(f"Stale or invalid status timestamp, age {age:.1f}s")
        if last_timestamp is not None and timestamp < last_timestamp:
            raise RuntimeError("Status timestamp moved backwards")
        if timestamp != last_timestamp:
            with urlopen(f"{base_url}/index.html", timeout=2) as response:
                if response.headers.get_content_type() != "text/html":
                    raise ValueError("Unexpected dashboard media type")
                if b"NetWatch" not in response.read():
                    raise ValueError("Dashboard content is missing")
            row = {
                "collected_at": status["collected_at"],
                "observed_at": datetime.now(timezone.utc).isoformat(),
                "devices": len(status["devices"]),
                "result": "ok",
            }
            print(json.dumps(row), flush=True)
            report.write(json.dumps(row) + "\n")
            report.flush()
            last_timestamp = timestamp
            samples += 1
        sleep(0.25)
    if samples < 3:
        raise RuntimeError(f"Only {samples}/3 fresh measurements observed")


def run_demo(executable, output):
    dashboard = output / "dashboard"
    output.mkdir(parents=True, exist_ok=False)
    dashboard.mkdir()
    handler = partial(SimpleHTTPRequestHandler, directory=str(dashboard))

    with ThreadingHTTPServer(("127.0.0.1", 0), handler) as server:
        thread = Thread(target=server.serve_forever, daemon=True)
        thread.start()
        try:
            with (output / "health.jsonl").open("x", encoding="utf-8") as report:
                with subprocess.Popen(
                    [str(executable), "--simulate", "--interval", "2", "--iterations", "5",
                     "--status-json", "dashboard/status.json"],
                    cwd=output,
                ) as process:
                    try:
                        collect_samples(f"http://127.0.0.1:{server.server_port}", process, report)
                        if process.wait(timeout=15) != 0:
                            raise RuntimeError(f"NetWatch6 exited with {process.returncode}")
                    except BaseException:
                        if process.poll() is None:
                            process.kill()
                        raise
        finally:
            server.shutdown()
            thread.join()


def deploy_demo(archive, output):
    with TemporaryDirectory(prefix="netwatch6-demo-") as deployment:
        with tarfile.open(archive, "r:gz") as package:
            package.extractall(deployment, filter="data")
        executable = Path(deployment) / "netwatch6" / "bin" / "netwatch6"
        run_demo(executable.resolve(strict=True), output)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--archive", action="store_true", help="deploy a NetWatch6 Linux tar.gz package")
    parser.add_argument("source", type=Path, help="installed executable or package with --archive")
    parser.add_argument("output", type=Path, help="new directory for the monitoring report")
    args = parser.parse_args()
    source = args.source.resolve(strict=True)
    output = args.output.resolve()
    if args.archive:
        deploy_demo(source, output)
    else:
        run_demo(source, output)
