find_package(
        Qt${QT_VERSION_MAJOR}
        CONFIG
        REQUIRED
        Core
        Gui
        Widgets
        Network
        Svg
)

# Translations need the Qt Linguist tools; make them optional on hosts where
# the package is not installed (e.g. qt6-tools on Arch-based distros)
find_package(Qt${QT_VERSION_MAJOR} COMPONENTS LinguistTools QUIET)

# DBus is used for daemon IPC and desktop notifications on Linux
if(UNIX AND NOT APPLE)
    find_package(Qt${QT_VERSION_MAJOR} CONFIG REQUIRED DBus)
endif()

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

add_executable(cachecx)

add_executable(CacheCX::cachecx ALIAS cachecx)

if(FLAMESHOT_ICON)
  target_compile_definitions(cachecx PUBLIC FLAMESHOT_ICON="${FLAMESHOT_ICON}")
endif()

set_target_properties(cachecx PROPERTIES OUTPUT_NAME "prntf")

# Windows-specific CLI wrapper: only needed because a GUI executable on
# Windows has no console. On other platforms the main binary prints directly.
if(WIN32)
    add_executable(cachecx-cli)
    target_sources(
        cachecx-cli
        PRIVATE
        windows-cli.cpp)
    set_target_properties(cachecx-cli PROPERTIES OUTPUT_NAME "prntf-cli")
    target_link_options(cachecx-cli PRIVATE /SUBSYSTEM:CONSOLE)
    set_property(TARGET cachecx PROPERTY WIN32_EXECUTABLE true)
endif()

if(MSVC)
    OPTION(USE_MP "use multiple" ON)
    OPTION(ProjectConfig_Global_COMPILE_FLAGS_WITH_MP
            "Set The Global Option COMPILE_FLAGS /MP to target." ON)
    if(ProjectConfig_Global_COMPILE_FLAGS_WITH_MP OR USE_MP)
        set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} /MP")
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /MP")
    endif()
endif()

add_subdirectory(cli)
add_subdirectory(config)
add_subdirectory(core)
add_subdirectory(utils)
add_subdirectory(widgets)
add_subdirectory(tools)


set(FLAMESHOT_TS_FILES
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_bg.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_ca.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_cs.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_da.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_de_DE.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_el.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_en.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_es.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_et.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_eu.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_fa.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_fi.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_fr.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_ga.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_gl.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_grc.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_he.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_hu.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_id.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_it_IT.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_ja.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_ka.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_ko.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_nb_NO.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_nl_NL.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_nl.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_pt.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_pl.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_pt_BR.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_ro.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_ru.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_sk.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_sr_SP.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_sv_SE.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_sw.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_ta.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_th.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_tr.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_uk.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_vi.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_zh_CN.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_zh_HK.ts
      ${CMAKE_SOURCE_DIR}/data/translations/Internationalization_zh_TW.ts
         )

if(Qt${QT_VERSION_MAJOR}LinguistTools_FOUND)
  if (GENERATE_TS)
    qt6_create_translation(QM_FILES ${CMAKE_SOURCE_DIR} ${FLAMESHOT_TS_FILES})
  else ()
    qt6_add_translation(QM_FILES ${FLAMESHOT_TS_FILES})
  endif ()
else()
  message(WARNING "Qt LinguistTools not found - building without translations. Install qt6-tools to enable them.")
endif()

target_sources(
        cachecx
        PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../data/graphics.qrc
        ${CMAKE_CURRENT_SOURCE_DIR}/../data/styles.qrc
        ${QM_FILES}
        main.cpp)

if(WIN32)
    # windows binary icon resource file
    target_sources(cachecx PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../data/flameshot.rc)
endif()

target_include_directories(
  cachecx
  PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../>
         $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/>
         $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../dbus/>
         $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/cli>
         $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/config>
         $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/core>
         $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/tools>
         $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/tools/arrow>
         $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/tools/pixelate>
         $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/tools/circle>
         $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/tools/circlecount>
         $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/tools/copy>
         $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/tools/exit>
        if(ENABLE_IMGUR)
         $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/tools/imgur>
        endif()
         $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/tools/launcher>
         $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/tools/line>
         $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/tools/marker>
         $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/tools/move>
         $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/tools/pencil>
         $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/tools/pin>
         $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/tools/rectangle>
         $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/tools/redo>
         $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/tools/save>
         $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/tools/invert>
         $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/tools/selection>
         $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/tools/sizeindicator>
         $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/tools/text>
         $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/tools/undo>
         $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/tools/sizeincrease>
         $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/tools/sizedecrease>
         $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/utils>
         $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/widgets>
         $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/widgets/panel>
         $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/widgets/capture>
         $<INSTALL_INTERFACE:include/mylib>)
target_include_directories(
    cachecx
    PUBLIC
         $<BUILD_INTERFACE:${CMAKE_BINARY_DIR}/>
         )

target_link_libraries(
        cachecx
        project_warnings
        project_options
        Qt${QT_VERSION_MAJOR}::Svg
        Qt${QT_VERSION_MAJOR}::Network
        Qt${QT_VERSION_MAJOR}::Widgets
        QtColorWidgets
)

if(UNIX AND NOT APPLE)
    target_link_libraries(cachecx Qt${QT_VERSION_MAJOR}::DBus)
endif()

if (USE_KDSINGLEAPPLICATION)
  message(STATUS "KDSingleApplication is used!")
  add_compile_definitions(USE_KDSINGLEAPPLICATION=1)

  if (USE_BUNDLED_KDSINGLEAPPLICATION)
    target_include_directories(cachecx PRIVATE ${kdsingleapplication_SOURCE_DIR} ${kdsingleapplication_BINARY_DIR})
  endif()

  target_link_libraries(
          cachecx
          KDAB::kdsingleapplication
  )
endif()

if(NOT WIN32)
  # QHotkey provides the global shortcuts on X11/Linux (and macOS)
  target_link_libraries(cachecx QHotkey::QHotkey)
endif()


set(_src_root_path ${CMAKE_CURRENT_SOURCE_DIR})
file(GLOB_RECURSE _source_list LIST_DIRECTORIES false
    "${_src_root_path}/*.cpp"
    "${_src_root_path}/*.h")

#  will be organized according to the actual directory structure, .h.cpp is put together
source_group(TREE ${_src_root_path} FILES ${_source_list})

# OpenSSL support for Windows
set(USE_OPENSSL FALSE)
if (ENABLE_OPENSSL)
    find_package(OpenSSL)
    if (OPENSSL_FOUND)
        message(STATUS "OpenSSL support enabled.")
        set(USE_OPENSSL TRUE)
    endif ()
else ()
    mark_as_advanced(CLEAR OPENSSL_LIBRARIES OPENSSL_INCLUDE_DIR)
endif ()

if (NOT USE_OPENSSL)
    message(WARNING "OpenSSL is required to upload screenshots")
endif ()

# Choose default color palette (small or large)
if($ENV{FLAMESHOT_PREDEFINED_COLOR_PALETTE_LARGE})
    set(FLAMESHOT_PREDEFINED_COLOR_PALETTE_LARGE true)
else()
    set(FLAMESHOT_PREDEFINED_COLOR_PALETTE_LARGE false)
endif()
message("cachecx predefined color palette large: " ${FLAMESHOT_PREDEFINED_COLOR_PALETTE_LARGE})
target_compile_definitions(cachecx PRIVATE PREDEFINED_COLOR_PALETTE_LARGE=${FLAMESHOT_PREDEFINED_COLOR_PALETTE_LARGE})


find_package (Git)
if( DEFINED ENV{GIT_HASH})
    message("Using provided git_commit_hash: $ENV{GIT_HASH}")
    set(FLAMESHOT_GIT_HASH $ENV{GIT_HASH})
    target_compile_definitions(cachecx PRIVATE FLAMESHOT_GIT_HASH="${FLAMESHOT_GIT_HASH}")
elseif (GIT_FOUND)
    message("git found: ${GIT_EXECUTABLE} in version     ${GIT_VERSION_STRING}")
    execute_process(COMMAND ${GIT_EXECUTABLE} rev-parse --short HEAD OUTPUT_VARIABLE FLAMESHOT_GIT_HASH)
    string(REGEX REPLACE "\r*\n$" "" FLAMESHOT_GIT_HASH "${FLAMESHOT_GIT_HASH}")
    target_compile_definitions(cachecx PRIVATE FLAMESHOT_GIT_HASH="${FLAMESHOT_GIT_HASH}")
    message("FLAMESHOT_GIT_HASH: ${FLAMESHOT_GIT_HASH}")
else()
    target_compile_definitions(cachecx PRIVATE FLAMESHOT_GIT_HASH="-")
    message(WARNING "Compiling without git commit hash")
endif ()

target_compile_definitions(cachecx PRIVATE APP_PREFIX="${CMAKE_INSTALL_PREFIX}")
target_compile_definitions(cachecx PRIVATE APP_VERSION="v${PROJECT_VERSION}")
#target_compile_definitions(cachecx PRIVATE QAPPLICATION_CLASS=QApplication)
target_compile_definitions(cachecx PRIVATE FLAMESHOT_APP_VERSION_URL="${UPDATE_API_URL}")
# Enable easier debugging of screenshot capture mode
if (FLAMESHOT_DEBUG_CAPTURE)
    target_compile_definitions(cachecx PRIVATE FLAMESHOT_DEBUG_CAPTURE)
endif ()

if (USE_MONOCHROME_ICON)
    target_compile_definitions(cachecx PRIVATE USE_MONOCHROME_ICON)
endif ()

foreach (FILE ${QM_FILES})
    get_filename_component(F_NAME ${FILE} NAME)
    add_custom_command(
            TARGET cachecx
            POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_BINARY_DIR}/${F_NAME}
            ${CMAKE_CURRENT_BINARY_DIR}/translations/${F_NAME})
endforeach ()

# ######################################################################################################################
# Installation instructions

include(GNUInstallDirs)
set(INSTALL_CONFIGDIR ${CMAKE_INSTALL_LIBDIR}/cmake/cachecx)

if(USE_LAUNCHER_ABSOLUTE_PATH)
    set(LAUNCHER_EXECUTABLE "${CMAKE_INSTALL_FULL_BINDIR}/cachecx")
else()
    set(LAUNCHER_EXECUTABLE "cachecx")
endif()

# Install binary
install(TARGETS cachecx
        EXPORT cachecx-targets
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

if(WIN32)
    install(TARGETS cachecx-cli
            RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()

if(WIN32)
# windeployqt - Windows deployment tool
# Add CMAKE_PREFIX_PATH to search paths
foreach(prefix ${CMAKE_PREFIX_PATH})
    list(APPEND WINDEPLOYQT_SEARCH_PATHS "${prefix}/bin")
endforeach()
list(APPEND WINDEPLOYQT_SEARCH_PATHS "$ENV{QTDIR}/bin")

find_program(WINDEPLOYQT_EXE windeployqt.exe
    PATHS ${WINDEPLOYQT_SEARCH_PATHS}
)

if(WINDEPLOYQT_EXE)
    message(STATUS "windeployqt found: ${WINDEPLOYQT_EXE}")

    if (CMAKE_BUILD_TYPE MATCHES Release)
        set(BINARIES_TYPE --release)
    else ()
        set(BINARIES_TYPE --debug)
    endif ()

    add_custom_command(
            TARGET cachecx
            POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E remove_directory ${CMAKE_BINARY_DIR}/windeployqt_stuff
            COMMAND
            ${WINDEPLOYQT_EXE} ${BINARIES_TYPE} --no-translations --compiler-runtime --no-system-d3d-compiler
            --no-quick-import --dir ${CMAKE_BINARY_DIR}/windeployqt_stuff $<TARGET_FILE:cachecx>
            # copy translations manually QM_FILES
            COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/windeployqt_stuff/translations
            COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_BINARY_DIR}/src/translations
            ${CMAKE_BINARY_DIR}/windeployqt_stuff/translations)

    install(DIRECTORY ${CMAKE_BINARY_DIR}/windeployqt_stuff/ DESTINATION bin)

    STRING(REGEX REPLACE "\\\\" "/" OPENSSL_ROOT_DIR "$ENV{OPENSSL_ROOT_DIR}" )

    if (ENABLE_OPENSSL)
        if (EXISTS ${OPENSSL_ROOT_DIR}/bin)
            install(
                    DIRECTORY ${OPENSSL_ROOT_DIR}/bin/
                    DESTINATION bin
                    FILES_MATCHING
                    PATTERN "*.dll")
        else ()
            message(WARNING "Unable to find OpenSSL dlls.")
        endif ()
    endif ()

else ()
    message(WARNING "Unable to find executable windeployqt.")
endif ()
endif(WIN32)

if(${Qt6Core_VERSION} VERSION_GREATER_EQUAL 6.7)
    target_compile_definitions(cachecx PRIVATE QT_STATE_DIR_SUPPORTED=1)
endif()

# Auto-updater
add_executable(autoupdater WIN32 utils/autoupdater/main.cpp)
target_link_libraries(autoupdater PRIVATE Qt${QT_VERSION_MAJOR}::Core Qt${QT_VERSION_MAJOR}::Network)
install(TARGETS autoupdater DESTINATION ${CMAKE_INSTALL_BINDIR})

# ######################################################################################################################
# Linux integration: desktop entry, icons and D-Bus service
if(UNIX AND NOT APPLE)
    install(FILES ${CMAKE_SOURCE_DIR}/data/linux/prntf.desktop
            DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/applications)

    install(FILES ${CMAKE_SOURCE_DIR}/data/linux/tf.prn.Prntf.metainfo.xml
            DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/metainfo)

    foreach(size 48x48 128x128)
        install(FILES ${CMAKE_SOURCE_DIR}/data/img/hicolor/${size}/apps/org.flameshot.Flameshot.png
                RENAME prntf.png
                DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/${size}/apps)
    endforeach()
    install(FILES ${CMAKE_SOURCE_DIR}/data/img/hicolor/scalable/apps/org.flameshot.Flameshot.svg
            RENAME prntf.svg
            DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/scalable/apps)
    # Monochrome tray/indicator icon for the system theme
    install(FILES ${CMAKE_SOURCE_DIR}/data/img/app/flameshot.monochrome.svg
            RENAME prntf-tray.svg
            DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/scalable/status)

    configure_file(${CMAKE_SOURCE_DIR}/data/linux/org.prntf.Prntf.service.in
                   ${CMAKE_CURRENT_BINARY_DIR}/org.prntf.Prntf.service @ONLY)
    install(FILES ${CMAKE_CURRENT_BINARY_DIR}/org.prntf.Prntf.service
            DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/dbus-1/services)

    # Translations are installed next to the binary in RUN_IN_PLACE mode,
    # otherwise into the shared locale directory
    if(QM_FILES AND NOT RUN_IN_PLACE)
        install(DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/translations
                DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/${PROJECT_NAME})
    endif()
endif()
