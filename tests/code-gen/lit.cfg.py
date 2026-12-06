import os
import shlex 
import tomllib
import lit.formats 

from typing import NoReturn, cast
from lit.TestingConfig import TestingConfig
from lit.LitConfig import LitConfig
from pathlib import Path

tools_file = Path(__file__).resolve().parent.parent / "tools.local.toml"

config = cast(TestingConfig, globals()["config"])

config.name = "Chagylgan"
config.test_format = lit.formats.ShTest(execute_external=False)
config.suffixes = {".test"}
config.excludes = {"inputs"}

config.test_source_root = os.path.dirname(__file__)
config.test_exec_root = os.path.join(config.test_source_root, ".lit")

lit_config = cast(LitConfig, globals()["lit_config"])


def fail(message: str) -> NoReturn:
    lit_config.fatal(f"{tools_file}: {message}")


try:
    with tools_file.open("rb") as stream:
        settings = tomllib.load(stream)
except FileNotFoundError:
    fail("file not found; create it with a [tools] table containing absolute paths for chag, opt, and filecheck")
except (tomllib.TOMLDecodeError, UnicodeDecodeError) as error:
    fail(f"invalid TOML: {error}")
except OSError as error:
    fail(f"cannot read configuration: {error}")

tools = settings.get("tools")
if not isinstance(tools, dict):
    fail("expected a [tools] table")

for substitution, key in [
    ("%chag", "chag"),
    ("%opt", "opt"),
    ("%FileCheck", "filecheck"),
]:
    value = tools.get(key)
    if not isinstance(value, str) or not value.strip():
        fail(f"tools.{key} must be a non-empty string containing an absolute executable path")
    if "\x00" in value:
        fail(f"tools.{key} contains a null character")
    executable = Path(value)
    if not executable.is_absolute():
        fail(f"tools.{key} must be an absolute path: {value!r}")
    try:
        is_file = executable.is_file()
    except OSError as error:
        fail(f"cannot inspect tools.{key} ({value!r}): {error}")
    if not is_file:
        fail(f"tools.{key} is not an existing regular file: {value!r}")
    if not os.access(executable, os.X_OK):
        fail(f"tools.{key} is not executable: {value!r}")
    config.substitutions.append((substitution, shlex.quote(value)))
