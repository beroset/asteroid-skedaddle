add_executable(
    ${CMAKE_PROJECT_NAME}
    main.cpp
    resources.qrc
    Recorder.cpp
)

set_target_properties(${CMAKE_PROJECT_NAME} PROPERTIES AUTOMOC ON)

target_link_libraries(
    ${CMAKE_PROJECT_NAME}
    PRIVATE
	Asteroid::AsteroidApp6
        Qt6::DBus
)

target_compile_features(
    ${CMAKE_PROJECT_NAME}
    PUBLIC
        cxx_std_20)

install(
    TARGETS
        ${CMAKE_PROJECT_NAME}
    DESTINATION
        ${CMAKE_INSTALL_BINDIR}
)
