cmake_minimum_required(VERSION 3.20)

project(asteroid-skedaddle
	VERSION 3.0.0
	DESCRIPTION "Runner's tracking app for AsteroidOS"
        )

include(GNUInstallDirs)
add_subdirectory(daemon)

option(DAEMON_ONLY "Build only the recorder, which needs nothing from AsteroidOS" OFF)
if(DAEMON_ONLY)
    return()
endif()

find_package(ECM REQUIRED NO_MODULE)
find_package(AsteroidApp6 REQUIRED)

set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH} ${ASTEROID_MODULE_PATH})

include(FeatureSummary)
include(ECMFindQmlModule)
include(Asteroid6CMakeSettings)
include(Asteroid6Translations)

find_package(Qt6 COMPONENTS Core DBus Qml Quick REQUIRED)

build_translations(i18n)
generate_desktop(${CMAKE_SOURCE_DIR} ${CMAKE_PROJECT_NAME})

add_subdirectory(src)

feature_summary(WHAT ALL FATAL_ON_MISSING_REQUIRED_PACKAGES)
