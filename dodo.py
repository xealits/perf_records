import glob
import json
from pathlib import Path
import logging
import os
import sys
from string import Template

logger = logging.getLogger("dodo")

_THEIA_GLOBAL_STATE = (
    Path.home() / ".theia-ide" / "plugin-storage" / "global-state.json"
)
_CMAKE_TOOLS_NAME = "ms-vscode.cmake-tools"
_CONFIGURE_PRESET_SUFFIX = "configurePresetName"
_PROJECT_DIR = Path(__file__).resolve().parent


def setup_dodo_logging():
    if logger.handlers:
        return

    level = os.environ.get("DOIT_LOGLEVEL", "WARNING").upper()
    handler = logging.StreamHandler(sys.stderr)
    logger.addHandler(handler)
    logger.setLevel(level)
    logger.propagate = False


setup_dodo_logging()


def current_config_preset_in_theia():
    try:
        global_state = json.loads(_THEIA_GLOBAL_STATE.read_text())

    except FileNotFoundError as err:
        raise RuntimeError(
            f"Theia global state not found: {_THEIA_GLOBAL_STATE}"
        ) from err

    cmake_tools_state = global_state.get(_CMAKE_TOOLS_NAME, {})
    if not cmake_tools_state:
        raise RuntimeError(f"No CMake Tools state in {_THEIA_GLOBAL_STATE}")

    preset_key = str(_PROJECT_DIR) + "configurePresetName"
    current_preset = cmake_tools_state.get(preset_key)
    if current_preset is None:
        raise RuntimeError("No current configure preset for the project: " + preset_key)

    return current_preset


def expand_cmake(cmake_string, sourceDir: Path):
    res = Template(cmake_string).substitute(
        sourceDir=sourceDir,
        sourceParentDir=str(sourceDir.parent),
        sourceDirName=sourceDir.name,
    )
    return res


def current_binary_dir():
    current_config_preset = current_config_preset_in_theia()

    try:
        presets_def_file = _PROJECT_DIR / "CMakePresets.json"
        presets_def = json.loads(presets_def_file.read_text())

    except FileNotFoundError as err:
        raise RuntimeError(f"CMakePresets file not found: {presets_def_file}") from err

    configure_presets = presets_def.get("configurePresets")
    if configure_presets is None:
        return None

    configure_def = None
    for ps in configure_presets:
        if ps["name"] == current_config_preset:
            configure_def = ps

    if configure_def is None:
        return None

    if "binaryDir" not in configure_def:
        binary_dir = "${sourceDir}/build"
        logger.warning(
            f"configure preset {current_config_preset} has no binaryDir; assuming build/"
        )

    else:
        binary_dir = configure_def.get("binaryDir")

    binary_dir = Path(expand_cmake(binary_dir, _PROJECT_DIR))
    binary_dir = binary_dir if binary_dir.is_absolute() else _PROJECT_DIR / binary_dir
    return binary_dir


def task_autorun_tests():
    binary_dir = current_binary_dir()
    # I only build the binary directory and do not re-run the config preset
    # in order to make the rebuild and retest loop faster in the steady state.
    # Theia runs the configuration preset when it is changed.
    cmd_build = f"cmake --build {binary_dir}"
    cmd_test = f"ctest --test-dir {binary_dir} -L unit --output-on-failure -j8"
    cmd_full = f"{cmd_build} && {cmd_test}"
    return {
        "file_dep": glob.glob("include/**/*.hpp", recursive=True)
        + glob.glob("examples/**/*.cpp", recursive=True)
        + glob.glob("tests/**/*.cpp", recursive=True),
        "actions": [cmd_full],
        # print the process stdout and stderr without wait
        "io": {"capture": False},
    }
