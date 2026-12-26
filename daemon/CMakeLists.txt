find_package(Qt6 COMPONENTS Core DBus Positioning REQUIRED)
if(NOT DAEMON_ONLY)
    find_package(Qt6 COMPONENTS Sensors REQUIRED)
endif()

add_executable(
    skedaddled
    main.cpp
    Announcer.cpp
    GpxLog.cpp
    Mce.cpp
    RunRecorder.cpp
    Voice.cpp
)

set_target_properties(skedaddled PROPERTIES AUTOMOC ON)

target_compile_definitions(
    skedaddled
    PRIVATE
        SKEDADDLE_VERSION="${PROJECT_VERSION}"
        TRANSLATIONS_DIR="${CMAKE_INSTALL_FULL_DATADIR}/translations"
)

target_link_libraries(
    skedaddled
    PRIVATE
        Qt6::Core
        Qt6::DBus
        Qt6::Positioning
        espeak
)

if(DAEMON_ONLY)
    target_compile_definitions(skedaddled PRIVATE WITHOUT_HRM)
else()
    target_link_libraries(skedaddled PRIVATE Qt6::Sensors)
endif()

target_compile_features(skedaddled PRIVATE cxx_std_20)

configure_file(skedaddled.service.in skedaddled.service @ONLY)
configure_file(org.asteroid.Skedaddle.service.in org.asteroid.Skedaddle.service @ONLY)

install(TARGETS skedaddled DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/skedaddled.service
    DESTINATION ${CMAKE_INSTALL_PREFIX}/lib/systemd/user)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/org.asteroid.Skedaddle.service
    DESTINATION ${CMAKE_INSTALL_DATADIR}/dbus-1/services)
