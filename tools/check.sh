#!/usr/bin/env bash
# Formatting, linters and tests. Run it before every commit.
#   tools/check.sh [--fix]      --fix formats the code first
set -euo pipefail
cd "$(dirname "$0")/.."

code=(./*.ino ./*.cpp ./*.h desktop/*.ino desktop/*.cpp desktop/*.h desktop/host/*.h)
if [[ "${1:-}" == --fix ]]; then
  clang-format -i "${code[@]}"
  ruff check --fix tools desktop
  ruff format tools desktop
fi
clang-format --dry-run --Werror "${code[@]}"
cppcheck --quiet --error-exitcode=1 --std=c++17 --language=c++ --check-level=exhaustive \
  --enable=warning,performance,portability \
  --suppress=missingInclude --suppress=missingIncludeSystem ./*.cpp ./*.ino desktop/*.cpp
ruff check tools desktop
ruff format --check tools desktop
python3 tools/test_i18n_formats.py
python3 test/test_tools.py
make -C test asan
