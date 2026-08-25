# -*- Python -*-
#
# Configuration for the "lit" test runner. lit finds every .mlir file in this
# directory, reads the "// RUN:" lines inside it, and runs them as shell
# commands. A test passes if every RUN command exits successfully.

import os

import lit.formats
from lit.llvm import llvm_config

# Name shown in the test output.
config.name = "MLIR_TUTORIAL"

# ShTest = the "// RUN:" line format.
config.test_format = lit.formats.ShTest(not llvm_config.use_lit_shell)

# Only .mlir files are treated as tests.
config.suffixes = [".mlir"]

# Where the test files live, and where lit may write scratch files (%t).
config.test_source_root = os.path.dirname(__file__)
config.test_exec_root = os.path.join(config.project_binary_dir, "tests")

# Provides the standard substitutions such as %s (this file) and %t (a temp file).
llvm_config.use_default_substitutions()

# Files in tests/ that are not tests.
config.excludes = ["CMakeLists.txt", "lit.cfg.py", "lit.site.cfg.py.in"]

# Let the RUN lines call these tools by bare name. lit looks for each one in
# our own build/tools directory first, then in LLVM's bin directory.
tool_dirs = [
    os.path.join(config.project_binary_dir, "tools"),
    config.llvm_tools_dir,
]
tools = [
    "tutorial-opt",
    "mlir-opt",
    "mlir-runner",
]
llvm_config.add_tool_substitutions(tools, tool_dirs)
