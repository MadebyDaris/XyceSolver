#!/bin/bash
###############################################################################
# build_xyce.sh - Build Xyce from source with shared library support
#
# Usage: ./build_xyce.sh [XYCE_SOURCE_DIR] [INSTALL_PREFIX] [shared|static] [TRILINOS_PREFIX]
#   XYCE_SOURCE_DIR: Path to Xyce source (default: ../Xyce)
#   INSTALL_PREFIX:  Installation path (default: $HOME/XyceInstall/Serial)
#   BUILD_MODE:      Build mode (default: shared)
#   TRILINOS_PREFIX: Trilinos install prefix used by Xyce configure (default: $HOME/XyceLibs/Serial)
#
# Shared mode enables a shareable executable and shared libraries.
# Static mode keeps the install static and is the recommended route for
# building a self-contained Xyce installation.
###############################################################################

set -e  # Exit on error

# Configuration
XYCE_SOURCE="${1:-../Xyce}"
INSTALL_PREFIX="${2:-$HOME/XyceInstall/Serial}"
BUILD_MODE="${3:-shared}"
TRILINOS_PREFIX="${4:-$HOME/XyceLibs/Serial}"
BUILD_DIR="./xyce_build"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

echo_info()    { echo -e "${GREEN}[INFO]${NC} $1"; }
echo_warn()    { echo -e "${YELLOW}[WARN]${NC} $1"; }
echo_error()   { echo -e "${RED}[ERROR]${NC} $1"; }

echo_info "========================================="
echo_info "  Xyce Shared Library Build Script"
echo_info "========================================="
echo ""
echo_info "Source directory:  ${XYCE_SOURCE}"
echo_info "Install prefix:    ${INSTALL_PREFIX}"
echo_info "Trilinos prefix:   ${TRILINOS_PREFIX}"
echo_info "Build mode:        ${BUILD_MODE}"
echo_info "Build directory:   ${BUILD_DIR}"
echo ""

case "${BUILD_MODE}" in
    shared|static) ;;
    *)
        echo_error "Invalid build mode: ${BUILD_MODE}"
        echo_info "Use shared or static"
        exit 1
        ;;
esac

# Verify Xyce source exists
if [ ! -d "${XYCE_SOURCE}" ]; then
    echo_error "Xyce source directory not found: ${XYCE_SOURCE}"
    echo_info "Please provide the correct path as first argument"
    exit 1
fi

# Normalize source path so later directory changes do not break script paths.
XYCE_SOURCE="$(cd "${XYCE_SOURCE}" && pwd)"
CONFIGURE_SCRIPT="${XYCE_SOURCE}/configure"

# Normalize Trilinos prefix and validate core dependency visibility early.
REQUESTED_TRILINOS_PREFIX="${TRILINOS_PREFIX}"
TRILINOS_PREFIX="$(cd "${TRILINOS_PREFIX}" 2>/dev/null && pwd || true)"

if [ -z "${TRILINOS_PREFIX}" ] || [ ! -d "${TRILINOS_PREFIX}" ]; then
    USER_FALLBACK_PREFIX="/home/${USER}/XyceLibs/Serial"
    SUDO_FALLBACK_PREFIX=""
    if [ -n "${SUDO_USER}" ]; then
        SUDO_FALLBACK_PREFIX="/home/${SUDO_USER}/XyceLibs/Serial"
    fi

    if [ -n "${SUDO_FALLBACK_PREFIX}" ] && [ -d "${SUDO_FALLBACK_PREFIX}" ]; then
        echo_warn "Trilinos prefix '${REQUESTED_TRILINOS_PREFIX}' not found; using ${SUDO_FALLBACK_PREFIX}"
        TRILINOS_PREFIX="${SUDO_FALLBACK_PREFIX}"
    elif [ -d "${USER_FALLBACK_PREFIX}" ]; then
        echo_warn "Trilinos prefix '${REQUESTED_TRILINOS_PREFIX}' not found; using ${USER_FALLBACK_PREFIX}"
        TRILINOS_PREFIX="${USER_FALLBACK_PREFIX}"
    else
        echo_error "Trilinos prefix not found: ${REQUESTED_TRILINOS_PREFIX}"
        echo_info "Build Trilinos first, e.g.:"
        echo_info "  ./scripts/build_trilinos.sh /path/to/Trilinos $HOME/XyceLibs/Serial shared"
        exit 1
    fi
fi

TRILINOS_LIBDIR=""
if ls "${TRILINOS_PREFIX}"/lib/libteuchoscore.* >/dev/null 2>&1; then
    TRILINOS_LIBDIR="${TRILINOS_PREFIX}/lib"
elif ls "${TRILINOS_PREFIX}"/lib64/libteuchoscore.* >/dev/null 2>&1; then
    TRILINOS_LIBDIR="${TRILINOS_PREFIX}/lib64"
fi

if [ -z "${TRILINOS_LIBDIR}" ]; then
    echo_error "Unable to find required Trilinos library: teuchoscore"
    echo_info "Expected at one of:"
    echo_info "  ${TRILINOS_PREFIX}/lib/libteuchoscore.*"
    echo_info "  ${TRILINOS_PREFIX}/lib64/libteuchoscore.*"
    echo_info "Verify Trilinos built and installed correctly, then retry."
    exit 1
fi

# Validate key Trilinos libraries needed by Xyce before running configure.
REQUIRED_TRILINOS_LIBS=(libteuchoscore libepetra libepetraext libtriutils)
for lib in "${REQUIRED_TRILINOS_LIBS[@]}"; do
    if ! ls "${TRILINOS_LIBDIR}/${lib}".* >/dev/null 2>&1; then
        echo_error "Missing required Trilinos library for Xyce: ${TRILINOS_LIBDIR}/${lib}.*"
        echo_info "Rebuild Trilinos and ensure legacy Epetra stack libraries are installed."
        echo_info "Example: ./scripts/build_trilinos.sh /path/to/Trilinos-12.12.1 ${TRILINOS_PREFIX} ${BUILD_MODE}"
        exit 1
    fi
done

TRILINOS_INCDIR="${TRILINOS_PREFIX}/include"
if [ -d "${TRILINOS_PREFIX}/include/trilinos" ]; then
    TRILINOS_INCDIR="${TRILINOS_PREFIX}/include/trilinos"
fi

# Check if bootstrap is needed (cloned from git)
if [ ! -f "${CONFIGURE_SCRIPT}" ]; then
    echo_info "configure script not found, running bootstrap..."
    cd "${XYCE_SOURCE}"
    ./bootstrap
    cd -
fi

if [ ! -f "${CONFIGURE_SCRIPT}" ]; then
    echo_error "configure script still missing after bootstrap: ${CONFIGURE_SCRIPT}"
    exit 1
fi

# Create build directory
mkdir -p "${BUILD_DIR}"
cd "${BUILD_DIR}"

if [ "${BUILD_MODE}" = "static" ]; then
    echo_info "Configuring Xyce with static library support..."
else
    echo_info "Configuring Xyce with shared library support..."
fi
echo_info "This may take a few minutes..."
echo ""

if [ "${BUILD_MODE}" = "static" ]; then
    CONFIGURE_RUNNER=("${CONFIGURE_SCRIPT}")
    if [ ! -x "${CONFIGURE_SCRIPT}" ]; then
        CONFIGURE_RUNNER=(bash "${CONFIGURE_SCRIPT}")
    fi

    env \
        CXXFLAGS="-O3 -fPIC" \
        CPPFLAGS="-I${TRILINOS_INCDIR} -I${TRILINOS_PREFIX}/include" \
        LDFLAGS="-L${TRILINOS_LIBDIR}" \
        ARCHDIR="${TRILINOS_PREFIX}" \
        "${CONFIGURE_RUNNER[@]}" \
        --disable-shared \
        --enable-static \
        --prefix="${INSTALL_PREFIX}"
else
    CONFIGURE_RUNNER=("${CONFIGURE_SCRIPT}")
    if [ ! -x "${CONFIGURE_SCRIPT}" ]; then
        CONFIGURE_RUNNER=(bash "${CONFIGURE_SCRIPT}")
    fi

    env \
        CXXFLAGS="-O3 -fPIC" \
        CPPFLAGS="-I${TRILINOS_INCDIR} -I${TRILINOS_PREFIX}/include" \
        LDFLAGS="-L${TRILINOS_LIBDIR}" \
        ARCHDIR="${TRILINOS_PREFIX}" \
        "${CONFIGURE_RUNNER[@]}" \
        --enable-shared \
        --enable-xyce-shareable \
        --prefix="${INSTALL_PREFIX}"
fi

echo ""
echo_info "Configuration complete!"
echo_info "Now building Xyce (this may take 10-30 minutes)..."
echo ""

# Build Xyce
# Use -j1 for ADMS module to avoid memory issues
make -j$(nproc) ADMS_CXXFLAGS="-O1"

echo ""
echo_info "Build complete! Installing to ${INSTALL_PREFIX}..."

# Install
make install

echo ""
echo_info "========================================="
echo_info "  Xyce Build Successful!"
echo_info "========================================="
echo ""
echo_info "Installation location: ${INSTALL_PREFIX}"
echo_info ""
echo_info "Library files should be in:"
if [ "${BUILD_MODE}" = "static" ]; then
    echo_info "  ${INSTALL_PREFIX}/lib/libxyce.a"
    echo_info "  ${INSTALL_PREFIX}/lib/libXyce*.a"
else
    echo_info "  ${INSTALL_PREFIX}/lib/libxyce.so"
    echo_info "  ${INSTALL_PREFIX}/lib/libXyce*.so"
fi
echo_info ""
echo_info "Header files in:"
echo_info "  ${INSTALL_PREFIX}/include/"
echo_info ""
echo_info "To use in your project, set:"
echo_info "  -DXYCE_ROOT=${INSTALL_PREFIX}"
if [ "${BUILD_MODE}" = "static" ]; then
    echo_info "  -DXYCE_LINK_STATIC=ON"
fi
echo ""
if [ "${BUILD_MODE}" = "shared" ]; then
    echo_warn "IMPORTANT: Add library path to LD_LIBRARY_PATH"
    echo_warn "  export LD_LIBRARY_PATH=${INSTALL_PREFIX}/lib:\$LD_LIBRARY_PATH"
fi
echo ""
echo_info "Next steps:"
echo_info "  1. Reconfigure your project with: cmake -DXYCE_ROOT=${INSTALL_PREFIX} .."
if [ "${BUILD_MODE}" = "static" ]; then
    echo_info "  2. For manual fallback, add: -DXYCE_LINK_STATIC=ON"
else
    echo_info "  2. For shared builds, keep LD_LIBRARY_PATH set or install to a standard prefix"
fi
echo_info "  3. Run your application"
echo ""
