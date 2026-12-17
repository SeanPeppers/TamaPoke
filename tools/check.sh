#!/usr/bin/env bash
# Formatting, linters and tests. Run it before every commit.
#   tools/check.sh [--fix]      --fix formats the code first
set -euo pipefail
cd "$(dirname "$0")/.."

if [[ "${1:-}" == --fix ]]; then
  clang-format -i ./*.ino ./*.cpp ./*.h
  ruff check --fix tools
  ruff format tools
fi
clang-format --dry-run --Werror ./*.ino ./*.cpp ./*.h
cppcheck --quiet --error-exitcode=1 --std=c++17 --language=c++ --check-level=exhaustive \
  --enable=warning,performance,portability \
  --suppress=missingInclude --suppress=missingIncludeSystem ./*.cpp ./*.ino
ruff check tools
ruff format --check tools
python3 tools/test_i18n_formats.py
python3 test/test_tools.py
make -C test asan
