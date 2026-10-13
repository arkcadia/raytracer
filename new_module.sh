#!/usr/bin/env bash
# new_module.sh — scaffold a new src/<category>/<module>/ with a stub .cpp/.hpp
# Usage: ./new_module.sh shapes circles

set -euo pipefail

CATEGORY=${1:?Usage: $0 <category> <module>}
MODULE=${2:?Usage: $0 <category> <module>}

DIR="src/${CATEGORY}/${MODULE}"
LIB="${CATEGORY}_${MODULE}"

mkdir -p "${DIR}"

# ── Header stub ─────────────────────────────────────────────────────────────
GUARD="$(echo "${LIB}" | tr '[:lower:]' '[:upper:]')_HPP"
cat > "${DIR}/${MODULE}.hpp" <<EOF
#pragma once

#include "../module_interface.hpp"

namespace ${CATEGORY}::${MODULE} {

class $(echo "${MODULE^}"): public CATEGORY_INTERFACE {
public:
    $(echo "${MODULE^}")() = default;
    ~$(echo "${MODULE^}")() = default;
};

} // namespace ${CATEGORY}::${MODULE}
EOF

# ── Source stub ──────────────────────────────────────────────────────────────
cat > "${DIR}/${MODULE}.cpp" <<EOF
#include "${MODULE}.hpp"

namespace ${CATEGORY}::${MODULE} {

// TODO: implement $(echo "${MODULE^}") methods here

} // namespace ${CATEGORY}::${MODULE}
EOF

echo "Created module: ${DIR}/"
echo "  ${DIR}/${MODULE}.hpp"
echo "  ${DIR}/${MODULE}.cpp"
echo ""
echo "Re-run CMake configure to pick it up:"
echo "  cmake -S . -B build -DCMAKE_BUILD_TYPE=Release"
echo "  cmake --build build"
