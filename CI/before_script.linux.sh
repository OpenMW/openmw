#!/bin/bash

set -xeo pipefail

BUILD_DIR_SUFFIX=""
USE_CCACHE=""
GENERATOR=""
OPENMW_BUILD_BULLET=""
OPENMW_BUILD_OSG=""
OPENMW_BUILD_MYGUI=""
OPENMW_BUILD_RECASTNAVIGATION=""
OPENMW_USE_SYSTEM_GLM=""

usage() {
    cat <<EOF
Usage: $0 [options]
Options:
    -C, --ccache
            Use ccache.
    -B, --build-dir-suffix <string>
            Suffix for build directory.
    -G, --generator <string>
            What generator to use, e.g. Ninja.
        --build-bullet
            Build Bullet from source.
        --build-osg
            Build OSG from source.
        --build-recastnavigation
            Build recastnavigation from source.
        --build-mygui
            Build MyGUI from source.
        --system-glm
            Use System GLM
    -h, --help
            Show this help.
EOF
}

exit_with_error() { echo "$*" >&2; usage >&2; exit 1; }

while getopts ':CB:G:h-:' opt; do
    if [[ $opt == - ]]; then
        long=${OPTARG%%=*}
        if [[ $OPTARG == *=* ]]; then
            OPTARG=${OPTARG#*=}; has_val=1
        else
            OPTARG=; has_val=0
        fi

        case $long in
            ccache)                 opt=C ;;
            build-dir-suffix)       opt=B ;;
            generator)              opt=G ;;
            help)                   opt=h ;;
            build-bullet|build-osg|build-mygui|build-recastnavigation|system-glm)
                                    opt=$long ;;
            *) exit_with_error "Unknown option: --$long" ;;
        esac

        if [[ $opt == [BG] ]]; then
            if (( has_val == 0 )); then
                (( OPTIND <= $# )) || exit_with_error "--$long requires an argument"
                OPTARG=${!OPTIND}
                OPTIND=$((OPTIND + 1))
            fi
        elif (( has_val )); then
            exit_with_error "--$long does not take an argument"
        fi
    fi

    case $opt in
        C)  USE_CCACHE=true ;;
        B)  BUILD_DIR_SUFFIX=$OPTARG ;;
        G)  GENERATOR=$OPTARG ;;
        build-bullet)           OPENMW_BUILD_BULLET=true ;;
        build-osg)              OPENMW_BUILD_OSG=true ;;
        build-mygui)            OPENMW_BUILD_MYGUI=true ;;
        build-recastnavigation) OPENMW_BUILD_RECASTNAVIGATION=true ;;
        system-glm) OPENMW_USE_SYSTEM_GLM=true ;;
        h)  usage; exit 0 ;;
        :)  exit_with_error "-$OPTARG requires an argument" ;;   # silent-mode missing arg
        \?) exit_with_error "Unknown option: -$OPTARG" ;;
    esac
done
shift $((OPTIND - 1))

# setup our basic cmake build options
declare -a CMAKE_CONF_OPTS=(
    -DCMAKE_C_COMPILER="${CC:-/usr/bin/cc}"
    -DCMAKE_CXX_COMPILER="${CXX:-/usr/bin/c++}"
    -DCMAKE_INSTALL_PREFIX=install
    -DOPENMW_CXX_FLAGS="${OPENMW_CXX_FLAGS}"  # flags specific to OpenMW project
)

if [[ "${CMAKE_EXE_LINKER_FLAGS}" ]]; then
    CMAKE_CONF_OPTS+=(
        -DCMAKE_EXE_LINKER_FLAGS="${CMAKE_EXE_LINKER_FLAGS}"
    )
fi

if [[ $OPENMW_LOCAL_INSTALL ]]; then
    CMAKE_CONF_OPTS+=(
        -DOPENMW_LOCAL_INSTALL=ON
    )
fi

if [[ $CI_OPENMW_USE_VCPKG ]]; then
    . ./CI/linux/deps_versions.sh

    VCPKG_TARGET_TRIPLET="x64-linux-dynamic"
    DEPENDENCIES_ROOT_PATH="${DEPENDENCIES_ROOT_PATH:-deps/vcpkg-${VCPKG_TARGET_TRIPLET}-${VCPKG_TAG}}"
    QT_PATH="deps/Qt/$QT_VER/gcc_64"

    DEPENDENCIES_INSTALLED_PATH="$DEPENDENCIES_ROOT_PATH/installed/$VCPKG_TARGET_TRIPLET"

    CMAKE_CONF_OPTS+=(
        -D CMAKE_PREFIX_PATH="$DEPENDENCIES_INSTALLED_PATH;$QT_PATH"
        -DOPENMW_USE_SYSTEM_RECASTNAVIGATION=OFF
        -DOPENMW_USE_SYSTEM_SQLITE3=OFF
        -DOPENMW_USE_SYSTEM_YAML_CPP=OFF
        -DDEPLOY_QT_TRANSLATIONS=ON
        -DOPENMW_DEPLOY_RUNTIME_DEPENDENCIES=ON
        -DVCPKG_HOST_TRIPLET="$VCPKG_TARGET_TRIPLET"
        -DVCPKG_TARGET_TRIPLET="$VCPKG_TARGET_TRIPLET"
        -DCMAKE_TOOLCHAIN_FILE="$DEPENDENCIES_ROOT_PATH/scripts/buildsystems/vcpkg.cmake"
        -DEXTRA_DEBUGINFOD_URLS="https://openmw-sym.rgw.ctrl-c.liu.se"
    )
else
    CMAKE_CONF_OPTS+=(
        -DBUILD_SHARED_LIBS="${BUILD_SHARED_LIBS:-OFF}"
        -DUSE_SYSTEM_TINYXML=ON
        -DOPENMW_USE_SYSTEM_MYGUI=OFF
        -DOPENMW_USE_SYSTEM_RECASTNAVIGATION=ON
    )
fi

if [[ $OPENMW_BUILD_RECASTNAVIGATION ]]; then
    CMAKE_CONF_OPTS+=(
        -DOPENMW_USE_SYSTEM_RECASTNAVIGATION=OFF
    )
fi

if [[ $OPENMW_BUILD_MYGUI ]]; then
    CMAKE_CONF_OPTS+=(
        -DOPENMW_USE_SYSTEM_MYGUI=OFF
    )
fi

if [[ $OPENMW_BUILD_OSG ]]; then
    CMAKE_CONF_OPTS+=(
        -DOPENMW_USE_SYSTEM_OSG=OFF
    )
fi

if [[ $OPENMW_BUILD_BULLET ]]; then
    CMAKE_CONF_OPTS+=(
        -DOPENMW_USE_SYSTEM_BULLET=OFF
    )
fi

if [[ $OPENMW_USE_SYSTEM_GLM ]]; then
    CMAKE_CONF_OPTS+=(
        -DOPENMW_USE_SYSTEM_GLM=ON
    )
fi

if [[ -n $USE_CCACHE ]]; then
    CMAKE_CONF_OPTS+=(
        -D CMAKE_C_COMPILER_LAUNCHER="ccache"
        -D CMAKE_CXX_COMPILER_LAUNCHER="ccache"
    )
fi

if [[ $CI_CLANG_TIDY ]]; then
    CMAKE_CONF_OPTS+=(
        -DCMAKE_CXX_CLANG_TIDY=${CMAKE_CXX_CLANG_TIDY}
        -DBUILD_COMPONENTS_TESTS=ON
        -DBUILD_OPENMW_TESTS=ON
        -DBUILD_OPENCS_TESTS=ON
        -DBUILD_BENCHMARKS=ON
    )
fi

if [[ "${CMAKE_BUILD_TYPE}" ]]; then
    CMAKE_CONF_OPTS+=(
        -DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}
    )
else
    CMAKE_CONF_OPTS+=(
        -DCMAKE_BUILD_TYPE=RelWithDebInfo
    )
fi

if [[ "${CMAKE_CXX_FLAGS_DEBUG}" ]]; then
    CMAKE_CONF_OPTS+=(
        -DCMAKE_CXX_FLAGS_DEBUG="${CMAKE_CXX_FLAGS_DEBUG}"
    )
fi

if [[ "${BUILD_WITH_CODE_COVERAGE}" ]]; then
    CMAKE_CONF_OPTS+=(
        -DBUILD_WITH_CODE_COVERAGE="${BUILD_WITH_CODE_COVERAGE}"
    )
fi

if [[ "${CUSTOM_CPACK_LABEL}" ]]; then
    CMAKE_CONF_OPTS+=(
        -DCUSTOM_CPACK_LABEL="${CUSTOM_CPACK_LABEL}"
    )
fi

if [[ "${GENERATOR}" ]]; then
    CMAKE_CONF_OPTS+=(
        -G "${GENERATOR}"
    )
fi

mkdir -p "build${BUILD_DIR_SUFFIX}"
cd "build${BUILD_DIR_SUFFIX}"

if [[ "${BUILD_TESTS_ONLY}" ]]; then

    # flags specific to our test suite
    CXX_FLAGS="-Wno-error=deprecated-declarations -Wno-error=nonnull -Wno-error=deprecated-copy"
    if [[ "${CXX}" == 'clang++' ]]; then
        CXX_FLAGS="${CXX_FLAGS} -Wno-error=unused-lambda-capture -Wno-error=gnu-zero-variadic-macro-arguments"
    fi
    CMAKE_CONF_OPTS+=(
        -DCMAKE_CXX_FLAGS="${CXX_FLAGS}"
    )

    ${ANALYZE} cmake \
        "${CMAKE_CONF_OPTS[@]}" \
        -DBUILD_OPENMW=OFF \
        -DBUILD_BSATOOL=OFF \
        -DBUILD_ESMTOOL=OFF \
        -DBUILD_LAUNCHER=OFF \
        -DBUILD_MWINIIMPORTER=OFF \
        -DBUILD_ESSIMPORTER=OFF \
        -DBUILD_OPENCS=OFF \
        -DBUILD_WIZARD=OFF \
        -DBUILD_NAVMESHTOOL=OFF \
        -DBUILD_BULLETOBJECTTOOL=OFF \
        -DBUILD_NIFTEST=OFF \
        -DBUILD_COMPONENTS_TESTS=ON \
        -DBUILD_OPENMW_TESTS=ON \
        -DBUILD_OPENCS_TESTS=ON \
        -DBUILD_BENCHMARKS=ON \
        ..
elif [[ "${BUILD_OPENMW_ONLY}" ]]; then
    ${ANALYZE} cmake \
        "${CMAKE_CONF_OPTS[@]}" \
        -DBUILD_OPENMW=ON \
        -DBUILD_BSATOOL=OFF \
        -DBUILD_ESMTOOL=OFF \
        -DBUILD_LAUNCHER=OFF \
        -DBUILD_MWINIIMPORTER=OFF \
        -DBUILD_ESSIMPORTER=OFF \
        -DBUILD_OPENCS=OFF \
        -DBUILD_WIZARD=OFF \
        -DBUILD_NAVMESHTOOL=OFF \
        -DBUILD_BULLETOBJECTTOOL=OFF \
        -DBUILD_NIFTEST=OFF \
        ..
else
    ${ANALYZE} cmake \
        "${CMAKE_CONF_OPTS[@]}" \
        ..
fi
