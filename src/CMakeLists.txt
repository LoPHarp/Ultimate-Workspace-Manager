file(GLOB APP_SOURCES CONFIGURE_DEPENDS app/*.cpp app/*.h platform/AudioBackend.h platform/Desktop.* platform/Hotkeys.*)
if(UNIX)
    list(APPEND APP_SOURCES platform/AudioPulse.cpp)
elseif(WIN32)
    list(APPEND APP_SOURCES platform/AudioWasapi.cpp)
else()
    list(APPEND APP_SOURCES platform/AudioNone.cpp)
endif()

qt_add_executable(uwm ${APP_SOURCES})
if(WIN32)
    set_target_properties(uwm PROPERTIES WIN32_EXECUTABLE ON)
    target_sources(uwm PRIVATE ${PROJECT_SOURCE_DIR}/assets/windows/app.rc)
endif()

file(GLOB_RECURSE QML_FILES RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS qml/*.qml)
foreach(file ${QML_FILES})
    get_filename_component(name ${file} NAME)
    set_source_files_properties(${file} PROPERTIES QT_RESOURCE_ALIAS ${name})
endforeach()
set_source_files_properties(qml/ui/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(uwm
    URI Uwm
    VERSION 1.0
    QML_FILES ${QML_FILES}
    NO_PLUGIN
)

qt_add_shaders(uwm shaders
    PREFIX /
    BASE qml
    FILES qml/shaders/core.frag qml/shaders/room.frag
)

set(ASSETS ${PROJECT_SOURCE_DIR}/assets)
file(GLOB FONTS ${ASSETS}/fonts/*.ttf)
file(GLOB IMAGES ${ASSETS}/images/*.png)
qt_add_resources(uwm fonts PREFIX /fonts BASE ${ASSETS}/fonts FILES ${FONTS})
qt_add_resources(uwm images PREFIX /images BASE ${ASSETS}/images FILES ${IMAGES})
qt_add_resources(uwm data PREFIX /data BASE ${ASSETS}/data
    FILES ${ASSETS}/data/icons.json ${ASSETS}/data/i18n.json ${ASSETS}/data/reference.json ${ASSETS}/data/digits.nn)

target_include_directories(uwm PRIVATE app platform)
target_compile_definitions(uwm PRIVATE UWM_VERSION="${PROJECT_VERSION}" UWM_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
target_link_libraries(uwm PRIVATE uwm_core Qt6::Widgets Qt6::Quick Qt6::QuickControls2 Qt6::Qml Qt6::Network Qt6::Concurrent)
if(UNIX)
    target_link_libraries(uwm PRIVATE Qt6::DBus PkgConfig::PULSE)
    if(XTEST_FOUND)
        target_link_libraries(uwm PRIVATE PkgConfig::XTEST)
        target_compile_definitions(uwm PRIVATE UWM_X11)
    endif()
endif()

if(WIN32)
    target_link_libraries(uwm PRIVATE iphlpapi psapi ole32 uuid)
endif()

include(GNUInstallDirs)
install(TARGETS uwm RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY ${PROJECT_SOURCE_DIR}/scripts DESTINATION ${CMAKE_INSTALL_DATADIR}/uwm)
