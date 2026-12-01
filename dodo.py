import glob


def current_build_dir():
    return "build/"


def task_autorun_tests():
    build_dir = current_build_dir()
    cmake_cmd = f"cmake --build {build_dir} --target run_unit_tests"
    return {
        "file_dep": glob.glob("include/**/*.hpp", recursive=True)
        + glob.glob("examples/**/*.cpp", recursive=True)
        + glob.glob("tests/**/*.cpp", recursive=True),
        "actions": [cmake_cmd],
        # print the process stdout and stderr without wait
        "io": {"capture": False},
    }
