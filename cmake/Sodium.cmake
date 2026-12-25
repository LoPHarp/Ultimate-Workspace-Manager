# libsodium: the one of the system, or, where there is none (Windows), built from its sources.
# Gives the target uwm_sodium.
add_library(uwm_sodium INTERFACE)
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(SODIUM QUIET IMPORTED_TARGET "libsodium>=1.0.19")
endif()
if(SODIUM_FOUND)
    target_link_libraries(uwm_sodium INTERFACE PkgConfig::SODIUM)
else()
    message(STATUS "libsodium 1.0.19 or newer is not installed: building it from the sources")
    include(FetchContent)
    set(SODIUM_DISABLE_TESTS ON CACHE BOOL "" FORCE)
    FetchContent_Declare(Sodium
        GIT_REPOSITORY https://github.com/robinlinden/libsodium-cmake.git
        GIT_TAG 9b2848dfc1b917a9410f0de9d81059b26cbfaa8d
        GIT_SUBMODULES_RECURSE ON)
    FetchContent_MakeAvailable(Sodium)
    target_link_libraries(uwm_sodium INTERFACE sodium)
endif()
