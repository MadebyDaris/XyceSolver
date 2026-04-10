#!/bin/bash
###############################################################################
# build_trilinos.sh - Build Trilinos from source (required Xyce dependency)
#
# Usage: ./build_trilinos.sh [TRILINOS_SOURCE_DIR] [INSTALL_PREFIX] [shared|static]
#   TRILINOS_SOURCE_DIR: Path to Trilinos source (default: ../Trilinos)
#   INSTALL_PREFIX:     Installation path (default: $HOME/XyceLibs/Serial)
#   BUILD_MODE:         Build mode (default: shared)
#
# Trilinos v12.12.1 is required by Xyce. This script builds it with CMake.
###############################################################################

set -e  # Exit on error

# Configuration
TRILINOS_SOURCE="${1:-../Trilinos}"
INSTALL_PREFIX="${2:-$HOME/XyceLibs/Serial}"
BUILD_MODE="${3:-shared}"
BUILD_DIR="./trilinos_build"
WORK_ROOT="$(pwd)"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

echo_info()    { echo -e "${GREEN}[INFO]${NC} $1"; }
echo_warn()    { echo -e "${YELLOW}[WARN]${NC} $1"; }
echo_error()   { echo -e "${RED}[ERROR]${NC} $1"; }

case "${BUILD_MODE}" in
    shared|static) ;;
    *)
        echo_error "Invalid build mode: ${BUILD_MODE}"
        echo_info "Use shared or static"
        exit 1
        ;;
esac

# Verify Trilinos source exists
if [ ! -d "${TRILINOS_SOURCE}" ]; then
    echo_error "Trilinos source directory not found: ${TRILINOS_SOURCE}"
    echo_info "Please download Trilinos v12.12.1 and provide the correct path"
    echo_info "Download from: https://github.com/trilinos/Trilinos/releases/tag/trilinos-release-12-12-1"
    exit 1
fi

# Normalize source path so later directory changes do not break cmake source path.
TRILINOS_SOURCE="$(cd "${TRILINOS_SOURCE}" && pwd)"

# Xyce requires legacy Trilinos packages that are not present in newer Trilinos
# branches (e.g., 17.x develop snapshots).
REQUIRED_SOURCE_PACKAGES=(epetraext triutils amesos aztecoo ifpack)
for pkg in "${REQUIRED_SOURCE_PACKAGES[@]}"; do
    if [ ! -d "${TRILINOS_SOURCE}/packages/${pkg}" ]; then
        echo_error "Incompatible Trilinos source: missing package '${pkg}' in ${TRILINOS_SOURCE}/packages"
        echo_error "This source tree cannot satisfy Xyce's required Trilinos stack."
        echo_info "Use Trilinos 12.12.1 source for Xyce builds."
        exit 1
    fi
done

# Normalize install prefix as an absolute path before changing directories.
if [[ "${INSTALL_PREFIX}" != /* ]]; then
    INSTALL_PREFIX="${WORK_ROOT}/${INSTALL_PREFIX}"
fi

BUILD_DIR_ABS="${WORK_ROOT}/${BUILD_DIR#./}"
if [[ "${INSTALL_PREFIX}" == "${BUILD_DIR_ABS}"* ]]; then
    echo_warn "Install prefix is inside build directory: ${INSTALL_PREFIX}"
    echo_warn "Use a separate install prefix (recommended: ${HOME}/XyceLibs/Serial)"
fi

echo_info "========================================="
echo_info "  Trilinos Build Script for Xyce"
echo_info "========================================="
echo ""
echo_info "Source directory:  ${TRILINOS_SOURCE}"
echo_info "Install prefix:    ${INSTALL_PREFIX}"
echo_info "Build mode:        ${BUILD_MODE}"
echo_info "Build directory:   ${BUILD_DIR}"
echo ""

# Create build directory
mkdir -p "${BUILD_DIR}"

# Ensure we don't reuse a stale CMake cache with previously-enabled packages.
if [ -f "${BUILD_DIR}/CMakeCache.txt" ]; then
    echo_warn "Existing CMake cache detected in ${BUILD_DIR}; clearing stale configure state"
    rm -rf "${BUILD_DIR}/CMakeCache.txt" "${BUILD_DIR}/CMakeFiles"
fi

cd "${BUILD_DIR}"

echo_info "Configuring Trilinos with CMake..."
echo_info "This may take a few minutes..."
echo ""

if [ "${BUILD_MODE}" = "static" ]; then
    BUILD_SHARED_LIBS_FLAG=OFF
else
    BUILD_SHARED_LIBS_FLAG=ON
fi

# Detect SuiteSparse AMD locations so Trilinos can resolve TPL_AMD reliably.
AMD_INCLUDE_DIR=""
for d in /usr/include/suitesparse /usr/include /usr/local/include/suitesparse /usr/local/include; do
    if [ -f "${d}/amd.h" ]; then
        AMD_INCLUDE_DIR="${d}"
        break
    fi
done

AMD_LIBRARY_DIR=""
for d in /usr/lib64 /usr/lib /usr/lib/x86_64-linux-gnu /usr/local/lib64 /usr/local/lib; do
    if [ -f "${d}/libamd.so" ] || [ -f "${d}/libamd.a" ]; then
        AMD_LIBRARY_DIR="${d}"
        break
    fi
done

if [ -z "${AMD_INCLUDE_DIR}" ] || [ -z "${AMD_LIBRARY_DIR}" ]; then
    echo_error "SuiteSparse AMD not found (required by Xyce via Trilinos EpetraExt)."
    echo_info "Install SuiteSparse development headers/libraries and retry."
    echo_info "Fedora/RHEL: sudo dnf install suitesparse-devel"
    echo_info "Debian/Ubuntu: sudo apt-get install libsuitesparse-dev"
    exit 1
fi

echo_info "Detected AMD include dir: ${AMD_INCLUDE_DIR}"
echo_info "Detected AMD library dir: ${AMD_LIBRARY_DIR}"

# Configure Trilinos with CMake
# Xyce-oriented Trilinos package set (legacy Epetra stack).
# Keep optional and secondary packages off to avoid pulling in large
# Tpetra/ML dependency trees that are not required for Xyce serial builds.
cmake \
    -DCMAKE_INSTALL_PREFIX="${INSTALL_PREFIX}" \
    -DCMAKE_INSTALL_LIBDIR=lib \
    -DCMAKE_C_COMPILER=gcc \
    -DCMAKE_CXX_COMPILER=g++ \
    -DCMAKE_Fortran_COMPILER=gfortran \
    -DCMAKE_POSITION_INDEPENDENT_CODE=ON \
    -DCMAKE_CXX_FLAGS="-O3 -fPIC" \
    -DCMAKE_C_FLAGS="-O3 -fPIC" \
    -DCMAKE_Fortran_FLAGS="-O3 -fPIC" \
    -DBUILD_SHARED_LIBS=${BUILD_SHARED_LIBS_FLAG} \
    -DTrilinos_ENABLE_CXX11=ON \
    -DTrilinos_ENABLE_COMPLEX=ON \
    -DTrilinos_ENABLE_COMPLEX_DOUBLE=ON \
    -DTeuchos_ENABLE_COMPLEX=ON \
    -DTrilinos_ENABLE_ALL_PACKAGES=OFF \
    -DTrilinos_ENABLE_ALL_OPTIONAL_PACKAGES=OFF \
    -DTrilinos_ENABLE_SECONDARY_STABLE_CODE=OFF \
    -DTrilinos_ENABLE_NOX=ON \
    -DNOX_ENABLE_LOCA=ON \
    -DTrilinos_ENABLE_Epetra=ON \
    -DTrilinos_ENABLE_EpetraExt=ON \
    -DEpetraExt_BUILD_BTF=ON \
    -DEpetraExt_BUILD_GRAPH_REORDERINGS=ON \
    -DEpetraExt_BUILD_EXPERIMENTAL=ON \
    -DTrilinos_ENABLE_TrilinosCouplings=ON \
    -DTrilinos_ENABLE_Amesos=ON \
    -DAmesos_ENABLE_KLU=ON \
    -DTrilinos_ENABLE_Ifpack=ON \
    -DTrilinos_ENABLE_AztecOO=ON \
    -DTrilinos_ENABLE_Belos=ON \
    -DTrilinos_ENABLE_Teuchos=ON \
    -DTrilinos_ENABLE_Sacado=ON \
    -DTrilinos_ENABLE_Zoltan=ON \
    -DTrilinos_ENABLE_Triutils=ON \
    -DTPL_ENABLE_AMD=ON \
    -DTPL_AMD_INCLUDE_DIRS="${AMD_INCLUDE_DIR}" \
    -DTPL_AMD_LIBRARY_DIRS="${AMD_LIBRARY_DIR}" \
    -DTPL_AMD_LIBRARY_NAMES="amd" \
    -DTPL_ENABLE_BLAS=ON \
    -DTPL_ENABLE_LAPACK=ON \
    -DTrilinos_ENABLE_Stokhos=OFF \
    -DTrilinos_ENABLE_Amesos2=OFF \
    -DTrilinos_ENABLE_Tpetra=OFF \
    -DTrilinos_ENABLE_Xpetra=OFF \
    -DTrilinos_ENABLE_MueLu=OFF \
    -DTrilinos_ENABLE_ML=OFF \
    -DTrilinos_ENABLE_Ifpack2=OFF \
    -DTrilinos_ENABLE_Zoltan2=OFF \
    -DTrilinos_ENABLE_Anasazi=OFF \
    -DTrilinos_ENABLE_Galeri=OFF \
    -DTrilinos_ENABLE_Stratimikos=OFF \
    -DTrilinos_ENABLE_Teko=OFF \
    -DTrilinos_ENABLE_ROL=OFF \
    -DTrilinos_ENABLE_Isorropia=OFF \
    -DTrilinos_ENABLE_TESTS=OFF \
    -DTPL_ENABLE_MPI=OFF \
    "${TRILINOS_SOURCE}"

echo ""
echo_info "Configuration complete!"
echo_info "Now building Trilinos (this may take 20-60 minutes)..."
echo ""

# Build and install
make -j$(nproc)
make install

# Validate that key Trilinos libraries required by Xyce were installed.
TRILINOS_LIBDIR=""
if [ -d "${INSTALL_PREFIX}/lib" ]; then
    TRILINOS_LIBDIR="${INSTALL_PREFIX}/lib"
elif [ -d "${INSTALL_PREFIX}/lib64" ]; then
    TRILINOS_LIBDIR="${INSTALL_PREFIX}/lib64"
fi

if [ -z "${TRILINOS_LIBDIR}" ]; then
    echo_error "No library directory found under ${INSTALL_PREFIX} (expected lib or lib64)"
    exit 1
fi

REQUIRED_LIBS=(
    libteuchoscore libepetra libepetraext libtriutils libamesos 
    libtrilinoscouplings libifpack libaztecoo libbelos libnox 
    libloca libsacado libzoltan
)
for lib in "${REQUIRED_LIBS[@]}"; do
    if ! ls "${TRILINOS_LIBDIR}/${lib}".* >/dev/null 2>&1; then
        echo_error "Missing expected Trilinos library: ${TRILINOS_LIBDIR}/${lib}.*"
        echo_error "Rebuild from a clean build directory and verify package enables."
        exit 1
    fi
done

if [ ! -f "${INSTALL_PREFIX}/include/EpetraExt_AMD_CrsGraph.h" ] && [ ! -f "${INSTALL_PREFIX}/include/trilinos/EpetraExt_AMD_CrsGraph.h" ]; then
    echo_error "Missing EpetraExt AMD header: EpetraExt_AMD_CrsGraph.h"
    echo_error "Trilinos was not built with AMD support required by Xyce."
    echo_info "Install SuiteSparse AMD development package and rebuild Trilinos."
    echo_info "Example (Fedora): sudo dnf install suitesparse-devel"
    exit 1
fi

echo ""
echo_info "========================================="
echo_info "  Trilinos Build Successful!"
echo_info "========================================="
echo ""
echo_info "Installation location: ${INSTALL_PREFIX}"
echo_info "Detected lib directory: ${TRILINOS_LIBDIR}"
echo_info ""
echo_info "Next: Build Xyce using build_xyce.sh"
echo_info "  ./build_xyce.sh /path/to/Xyce /path/to/install [shared|static]"
echo ""
