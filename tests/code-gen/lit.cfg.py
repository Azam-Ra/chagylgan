import os
import shlex 
import lit.formats 

from typing import cast
from lit.TestingConfig import TestingConfig

config = cast(TestingConfig, globals()["config"])

config.name = "Chagylgan"
config.test_format = lit.formats.ShTest(execute_external=False)
config.suffixes = {".test"}
config.excludes = {"inputs"}

config.test_source_root = os.path.dirname(__file__)
config.test_exec_root = os.path.join(config.test_source_root, ".lit")

compiler = os.path.abspath(os.environ["CHAG"])
config.substitutions.append(("%chag", shlex.quote(compiler)))
