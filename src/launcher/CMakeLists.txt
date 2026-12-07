# The launcher (design/launcher.md): a second program beside the game, WingsOfFreedomLauncher. Its
# own version, separate from the game's, is in LAUNCHER_VERSION at the top of the repo, and
# changes only when the launcher does.
file(STRINGS ${PROJECT_SOURCE_DIR}/LAUNCHER_VERSION WOF_LAUNCHER_VERSION LIMIT_COUNT 1)
# A new version in the file reconfigures the build.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/LAUNCHER_VERSION)
add_executable(wof_launcher
  main.cpp
  files.cpp
  icon.cpp
  install.cpp
  launcher_view.cpp
  splash.cpp
  splash_view.cpp
  play.cpp
  proc.cpp
  ${PROJECT_SOURCE_DIR}/src/game/game_dir.cpp
  ${PROJECT_SOURCE_DIR}/src/game/ui_draw.cpp)
set_target_properties(wof_launcher PROPERTIES OUTPUT_NAME "WingsOfFreedomLauncher"
  # A windowed program on Windows: no console window when it's started from the Start menu
  # (its children run without one too: launcher/proc.cpp).
  WIN32_EXECUTABLE TRUE)
target_compile_definitions(wof_launcher PRIVATE WOF_LAUNCHER_VERSION="${WOF_LAUNCHER_VERSION}")
target_link_libraries(wof_launcher PRIVATE wof_core SDL3::SDL3-static wof_warnings)

# The game's app icon (#249): the .exe's resource on Windows, and the PNGs beside it for the
# window and the header.
if(WIN32)
  target_sources(wof_launcher PRIVATE launcher.rc)
  set_source_files_properties(launcher.rc PROPERTIES
    OBJECT_DEPENDS ${PROJECT_SOURCE_DIR}/assets/icon/wings-of-freedom.ico)
endif()
add_custom_command(TARGET wof_launcher POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${PROJECT_SOURCE_DIR}/assets/icon
          $<TARGET_FILE_DIR:wof_launcher>/assets/icon)

# tools/dev.sh build stages the launcher with: cmake --install <dir> --component launcher
install(TARGETS wof_launcher RUNTIME DESTINATION . COMPONENT launcher)
install(DIRECTORY ${PROJECT_SOURCE_DIR}/assets/icon DESTINATION assets COMPONENT launcher)
