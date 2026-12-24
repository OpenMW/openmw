# SPDX-License-Identifier: GPL-3.0-or-later
set(CMAKE_CXX_CLANG_TIDY "")

# ensure our regular variables are used as values for option() and set(... CACHE ...) calls
set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
set(CMAKE_POLICY_DEFAULT_CMP0126 NEW)

if(CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
    add_compile_options(/w)
else()
    add_compile_options(-w)
endif()

if(NOT OPENMW_USE_SYSTEM_BULLET)
    block(PROPAGATE BULLET_INCLUDE_DIRS BULLET_LIBRARIES)
        set(BUILD_BULLET3 OFF)
        set(BUILD_EXTRAS OFF)
        set(BUILD_OPENGL3_DEMOS OFF)
        set(BUILD_UNIT_TESTS OFF)
        set(BUILD_BULLET2_DEMOS OFF)
        set(BUILD_CLSOCKET OFF)
        set(BUILD_ENET OFF)
        set(BUILD_CPU_DEMOS OFF)
        set(BUILD_EGL OFF)

        set(USE_DOUBLE_PRECISION ON)
        set(BULLET2_MULTITHREADING ON)

        if(BULLET_STATIC)
            set(BUILD_SHARED_LIBS OFF)
        else()
            set(BUILD_SHARED_LIBS ON)
        endif()

        if(MSVC)
            # this setting is badly named - having it off forces the static runtime library,
            # but having it on does nothing, letting the defaults get used.
            # OpenMW uses the defaults, and you can't mix and match.
            set(USE_MSVC_RUNTIME_LIBRARY_DLL ON)
        endif()

        include(FetchContent)
        FetchContent_Declare(bullet
            URL https://github.com/bulletphysics/bullet3/archive/refs/tags/3.25.tar.gz
            URL_HASH SHA512=7086e5fcf69635801bb311261173cb8d173b712ca1bd78be03df48fad884674e85512861190e45a1a62d5627aaad65cde08c175c44a3be9afa410d3dfd5358d4
            SOURCE_DIR fetched/bullet
            SYSTEM EXCLUDE_FROM_ALL
        )
        FetchContent_MakeAvailable(bullet)

        set(BULLET_INCLUDE_DIRS ${bullet_SOURCE_DIR}/src)

        # The order here is important to work around a bug in Bullet:
        # https://github.com/bulletphysics/bullet3/issues/3233
        set(BULLET_LIBRARIES BulletCollision LinearMath)
    endblock()

    set(BULLET_INCLUDE_DIRS "${BULLET_INCLUDE_DIRS}" PARENT_SCOPE)
    set(BULLET_LIBRARIES "${BULLET_LIBRARIES}" PARENT_SCOPE)
endif()


if(NOT OPENMW_USE_SYSTEM_MYGUI)
    block()
        set(MYGUI_RENDERSYSTEM 1)
        set(MYGUI_BUILD_DEMOS OFF)
        set(MYGUI_BUILD_TOOLS OFF)
        set(MYGUI_BUILD_UNITTESTS OFF)
        set(MYGUI_BUILD_TEST_APP OFF)
        set(MYGUI_BUILD_WRAPPER OFF)
        set(MYGUI_BUILD_DOCS OFF)
        set(MYGUI_BUILD_ADVANCED_DEMOS OFF)
        set(MYGUI_DONT_USE_OBSOLETE ON)
        set(MYGUI_MSDF_FONTS ON)

        if(OPENMW_MYGUI_STATIC)
            set(BUILD_SHARED_LIBS OFF)
            # MYGUI_STATIC is deprecated, but the backwards-compatibility mechanism writes it to the cache, so it needs to match
            set(MYGUI_STATIC ON)
        else()
            set(BUILD_SHARED_LIBS ON)
            set(MYGUI_STATIC OFF)
        endif()

        include(FetchContent)
        FetchContent_Declare(mygui
            URL https://github.com/MyGUI/mygui/archive/refs/tags/v3.5.4.zip
            URL_HASH SHA512=032c71a3856e768ee43a426b736d77b4ab652d19b1bcdefbc32f843f77b0d8b08ec1b0caf5531334bb7ca0d6952527d49d8a7175dd8cb1d5c93ec452b7db868e
            SOURCE_DIR fetched/mygui
            SYSTEM EXCLUDE_FROM_ALL
        )
        FetchContent_MakeAvailable(mygui)
    endblock()
endif()

if(NOT OPENMW_USE_SYSTEM_OSG)
    block(PROPAGATE OPENSCENEGRAPH_INCLUDE_DIRS)

        set(BUILD_OSG_APPLICATIONS OFF)
        set(BUILD_OSG_DEPRECATED_SERIALIZERS OFF)
        set(OSG_FIND_3RD_PARTY_DEPS OFF)

        set(BUILD_OSG_PLUGINS_BY_DEFAULT OFF)
        set(BUILD_OSG_PLUGIN_BMP ON)
        set(BUILD_OSG_PLUGIN_DAE ON)
        set(BUILD_OSG_PLUGIN_DDS ON)
        set(BUILD_OSG_PLUGIN_FREETYPE ON)
        set(BUILD_OSG_PLUGIN_JPEG ON)
        set(BUILD_OSG_PLUGIN_KTX ON)
        set(BUILD_OSG_PLUGIN_OSG ON)
        set(BUILD_OSG_PLUGIN_PNG ON)
        set(BUILD_OSG_PLUGIN_TGA ON)

        set(OSG_USE_FLOAT_MATRIX OFF)
        set(OSG_USE_FLOAT_PLANE OFF)
        set(OSG_USE_FLOAT_QUAT OFF)

        set(OPENGL_PROFILE "GL2")

        if(OSG_STATIC)
            set(BUILD_SHARED_LIBS OFF)
            set(DYNAMIC_OPENTHREADS OFF)
            set(DYNAMIC_OPENSCENEGRAPH OFF)
        else()
            set(BUILD_SHARED_LIBS ON)
            set(DYNAMIC_OPENTHREADS ON)
            set(DYNAMIC_OPENSCENEGRAPH ON)
        endif()
        mark_as_advanced(DYNAMIC_OPENTHREADS DYNAMIC_OPENSCENEGRAPH)

        if(MSVC)
            set(OSG_MSVC_VERSIONED_DLL OFF)
        endif()

        # OSGoS branch 3.6
        include(FetchContent)
        FetchContent_Declare(osg
            URL https://github.com/OpenMW/osg/archive/e568aace1e62de021df9955c62429cbe55516fd3.zip
            URL_HASH SHA512=d34ec0d4e09287d288f9b8d524604f44eecdcf41dc254ccf7566dfc8d387285c413864f72d0cadd722e0c251b5712691ccd84a1f5b74b632785380c14c059942
            SOURCE_DIR fetched/osg
            SYSTEM EXCLUDE_FROM_ALL
        )
        FetchContent_MakeAvailable(osg)

        set(OPENSCENEGRAPH_INCLUDE_DIRS ${osg_SOURCE_DIR}/include ${osg_BINARY_DIR}/include)
    endblock()

    set(OPENSCENEGRAPH_INCLUDE_DIRS "${OPENSCENEGRAPH_INCLUDE_DIRS}" PARENT_SCOPE)
    set(OSG_LIBRARIES OpenThreads osg PARENT_SCOPE)
    foreach(_name ${USED_OSG_COMPONENTS})
        string(TOUPPER ${_name} _name_uc)
        set(${_name_uc}_LIBRARIES ${_name} PARENT_SCOPE)
    endforeach()
endif()

if(NOT OPENMW_USE_SYSTEM_RECASTNAVIGATION)
    block()
        if(RECASTNAVIGATION_STATIC)
            set(BUILD_SHARED_LIBS OFF)
        else()
            set(BUILD_SHARED_LIBS ON)
        endif()

        set(RECASTNAVIGATION_DEMO OFF)
        set(RECASTNAVIGATION_TESTS OFF)
        set(RECASTNAVIGATION_EXAMPLES OFF)

        include(FetchContent)
        FetchContent_Declare(recastnavigation
            URL https://github.com/OpenMW/recastnavigation/archive/03259f3287ff8330f0d66fcd98d022edddffaa97.zip
            URL_HASH SHA512=63db2ac90904764d7f1466d3c95994ec51d777cddd870b70f8ef674c09ed166b3d16ffc4ac1d18d0eab865fda4bf51b6ea17049025b66a338d3cadd0f48dc712
            SOURCE_DIR fetched/recastnavigation
            SYSTEM EXCLUDE_FROM_ALL
        )
        FetchContent_MakeAvailable(recastnavigation)
    endblock()
endif()

if (NOT OPENMW_USE_SYSTEM_SQLITE3)
    block()
        include(FetchContent)
        FetchContent_Declare(sqlite3
            URL https://www.sqlite.org/2023/sqlite-amalgamation-3410100.zip
            URL_HASH SHA512=7de291709e88fffc693cf24ac675950cfc35c1bf7631cfea95167105720a05cf37fb943c57c5c985db2eeaa57b31894b3c0df98a7bd2939b5746fc5a24b5ae87
            SOURCE_DIR fetched/sqlite3
            SYSTEM EXCLUDE_FROM_ALL
        )
        FetchContent_MakeAvailable(sqlite3)

        add_library(sqlite3 STATIC ${sqlite3_SOURCE_DIR}/sqlite3.c)
        target_include_directories(sqlite3 INTERFACE ${sqlite3_SOURCE_DIR}/)
        if (UNIX)
            target_link_libraries(sqlite3 ${CMAKE_DL_LIBS})
        endif()

        add_library(SQLite3::SQLite3 ALIAS sqlite3)
    endblock()
endif()

add_subdirectory(smhasher)

if(NOT OPENMW_USE_SYSTEM_GLM)
    block()
        include(FetchContent)
        FetchContent_Declare(glm
            URL https://github.com/g-truc/glm/archive/refs/tags/1.0.1.tar.gz
            URL_HASH SHA512=c6c6fa1ea7a7e97820e36ee042a78be248ae828c99c1b1111080d9bf334a5160c9993a70312351c92a867cd49907c95f9f357c8dfe2bc29946da6e83e27ba20c
            SOURCE_DIR fetched/glm
            SYSTEM EXCLUDE_FROM_ALL
        )
        FetchContent_MakeAvailable(glm)
    endblock()
endif()

if (BUILD_BENCHMARKS AND NOT OPENMW_USE_SYSTEM_BENCHMARK)
    block()
        set(BENCHMARK_ENABLE_TESTING OFF)
        set(BENCHMARK_ENABLE_INSTALL OFF)
        set(BENCHMARK_ENABLE_GTEST_TESTS OFF)
        set(BENCHMARK_ENABLE_WERROR OFF)

        include(FetchContent)
        FetchContent_Declare(benchmark
            URL https://github.com/google/benchmark/archive/refs/tags/v1.8.3.zip
            URL_HASH SHA512=d73587ad9c49338749e1d117a6f8c7ff9c603a91a2ffa91a7355c7df7dea82710b9a810d34ddfef20973ecdc77092ec10fb2b4e4cc8d2e7810cbed79617b3828
            SOURCE_DIR fetched/benchmark
            SYSTEM EXCLUDE_FROM_ALL
        )
        FetchContent_MakeAvailable(benchmark)
    endblock()
endif()

if (NOT OPENMW_USE_SYSTEM_YAML_CPP)
    block()
        if(YAML_CPP_STATIC)
            set(YAML_BUILD_SHARED_LIBS OFF)
        else()
            set(YAML_BUILD_SHARED_LIBS ON)
        endif()

        include(FetchContent)
        # One commit after the 0.8.0 tag for CMake 4.x compatibility
        FetchContent_Declare(yaml-cpp
            URL https://github.com/jbeder/yaml-cpp/archive/c2680200486572baf8221ba052ef50b58ecd816e.zip
            URL_HASH SHA512=9eb328e37ff547e7f681d64e3a8f268a8a5645cb1c258106d1d9f959eec498dfc7c466690c56f210ad7d5fb95b806a30c87ccbb019cccf5c3c6135cfc3c13fe1
            SOURCE_DIR fetched/yaml-cpp
            SYSTEM EXCLUDE_FROM_ALL
        )
        FetchContent_MakeAvailable(yaml-cpp)

        if (MSVC AND PRECOMPILE_HEADERS_WITH_MSVC)
            target_precompile_headers(yaml-cpp PRIVATE <algorithm>)
        endif()
    endblock()
endif()

if (NOT OPENMW_USE_SYSTEM_ICU)
    block()
        set(ICU_ENV "ICU_DATA_FILTER_FILE=${CMAKE_CURRENT_SOURCE_DIR}/icufilters.json")
        if (ANDROID)
            # Note: Must be a build directory, not an install root, since the configure script
            # looks for a configuration file which does not get installed.
            set(OPENMW_ICU_HOST_BUILD_DIR "" CACHE STRING "A pre-built ICU build directory for the host system if cross-compiling")
            if (OPENMW_ICU_HOST_BUILD_DIR STREQUAL "")
                message(FATAL_ERROR "If cross-compiling on android you must set the \
                OPENMW_ICU_HOST_BUILD_DIR to the path of a pre-compiled build of \
                ICU 70.1 for the system doing the build, as ICU needs to be able \
                to run its own executables as part of the build process.")
            endif()
            # We need a host version of ICU so that the tools can be run when building the data library.
            set(NDK_STANDARD_ROOT ${CMAKE_ANDROID_NDK}/toolchains/llvm/prebuilt/linux-x86_64)
            string(REPLACE "android-" "" ANDROIDVER ${ANDROID_PLATFORM})
            # Wants a triple such as aarch64-linux-android, excluding a trailing
            # -clang etc.
            string(REGEX MATCH "^[^-]\+-[^-]+-[^-]+" ICU_TOOLCHAIN_NAME ${ANDROID_TOOLCHAIN_NAME})
            set(ICU_ENV
                ${ICU_ENV}
                "CC=${CMAKE_C_COMPILER_LAUNCHER} ${NDK_STANDARD_ROOT}/bin/${ICU_TOOLCHAIN_NAME}${ANDROIDVER}-clang"
                "CXX=${CMAKE_CXX_COMPILER_LAUNCHER} ${NDK_STANDARD_ROOT}/bin/${ICU_TOOLCHAIN_NAME}${ANDROIDVER}-clang"
                "RANLIB=${NDK_STANDARD_ROOT}/bin/${ICU_TOOLCHAIN_NAME}-ranlib"
                "AR=${NDK_STANDARD_ROOT}/bin/${ICU_TOOLCHAIN_NAME}-ar"
                "CPPFLAGS=${ANDROID_COMPILER_FLAGS}"
                "LDFLAGS=${ANDROID_LINKER_FLAGS} -lc -lstdc++"
                )
            set(ICU_ADDITIONAL_OPTS --disable-tools --host=${ICU_TOOLCHAIN_NAME}${ANDROIDVER} --with-cross-build=${OPENMW_ICU_HOST_BUILD_DIR})
        endif()
        include(ExternalProject)
        ExternalProject_Add(icu
            URL https://github.com/unicode-org/icu/archive/refs/tags/release-70-1.zip
            URL_HASH MD5=49d5e2e5bab93ae1a4b56e916150544c
            SOURCE_DIR fetched/icu
            CONFIGURE_COMMAND ${CMAKE_COMMAND} -E env ${ICU_ENV}
                <SOURCE_DIR>/icu4c/source/configure --enable-static --disable-shared
                --disable-tests --disable-samples --disable-icuio --disable-extras ${ICU_ADDITIONAL_OPTS}
            BUILD_COMMAND make
            INSTALL_COMMAND ""
        )
    endblock()

    ExternalProject_Get_Property(icu SOURCE_DIR BINARY_DIR)
    set(ICU_INCLUDE_DIRS
        ${SOURCE_DIR}/icu4c/source/common
        ${SOURCE_DIR}/icu4c/source/i18n
        PARENT_SCOPE
    )
    foreach(ICULIB data uc i18n)
        add_library(ICU::${ICULIB} STATIC IMPORTED GLOBAL)
        set_target_properties(ICU::${ICULIB} PROPERTIES IMPORTED_LOCATION
            ${BINARY_DIR}/lib/${CMAKE_STATIC_LIBRARY_PREFIX}icu${ICULIB}${CMAKE_STATIC_LIBRARY_SUFFIX})
        add_dependencies(ICU::${ICULIB} icu)
    endforeach()
    set(ICU_LIBRARIES ICU::i18n ICU::uc ICU::data PARENT_SCOPE)
endif()

if ((BUILD_COMPONENTS_TESTS OR BUILD_OPENCS_TESTS OR BUILD_OPENMW_TESTS) AND NOT OPENMW_USE_SYSTEM_GOOGLETEST)
    block()
        include(FetchContent)
        FetchContent_Declare(googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip
            URL_HASH SHA512=2712d6f6e7f38eb0c8d5ebba957588c70aff68ea433c7aa0b31bde8cacfbe47de908a6e5a99a021969da568f5075daa2c45fca602bbf56711d146d333b76562b
            SOURCE_DIR fetched/googletest
            SYSTEM EXCLUDE_FROM_ALL
        )
        if (MSVC)
            set(gtest_force_shared_crt ON)
        endif()
        FetchContent_MakeAvailable(googletest)

        add_library(GTest::GTest ALIAS gtest)
        add_library(GMock::GMock ALIAS gmock)
    endblock()
endif()
