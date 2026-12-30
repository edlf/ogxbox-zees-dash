"""Where the emulator, its Xbox files and the dashboard are on this PC."""
import json
import os
from pathlib import Path

TESTS_FOLDER = Path(__file__).resolve().parent
REPOSITORY = TESTS_FOLDER.parent.parent
RESULTS_FOLDER = REPOSITORY / "build" / "emulator"
DASHBOARD = REPOSITORY / "build" / "Debug" / "ZeesDash.xbe"
SETTINGS_FILE = TESTS_FOLDER / "settings.json"
DISC_TOOL = Path(os.environ.get("RXDK_LIBS", "C:/Program Files (x86)/RXDK/xbox")) / "bin" / "xdvdfs.exe"


class SetupError(Exception):
    """Something the tests need isn't on this PC."""


def read_settings():
    if not SETTINGS_FILE.exists():
        raise SetupError(f"Copy settings.example.json to {SETTINGS_FILE} and fill in your own paths.")
    settings = {name: Path(path) for name, path in json.loads(SETTINGS_FILE.read_text("utf-8")).items()}
    for name, path in {**settings, "dashboard (build Debug first)": DASHBOARD, "xdvdfs": DISC_TOOL}.items():
        if not path.exists():
            raise SetupError(f"{name}: {path} isn't there.")
    return settings


def default_config():
    """The settings a new dashboard starts with."""
    source = (REPOSITORY / "src" / "core" / "default_config.cpp").read_text("utf-8")
    return json.loads(source.split('R"(')[1].split(')";')[0])
