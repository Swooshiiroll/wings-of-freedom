add_executable(wof
  asset_path.cpp
  audio.cpp
  bindings.cpp
  gamepad.cpp
  bomb_sprites.cpp
  dashboard_view.cpp
  effects.cpp
  feed_view.cpp
  engine_sheet.cpp
  engine_sounds.cpp
  glide_sounds.cpp
  wound_sounds.cpp
  ground_view.cpp
  gun_sheet.cpp
  gun_sounds.cpp
  pops_sheet.cpp
  balance_sheet.cpp
  outside_sheet.cpp
  blast_sheet.cpp
  blast_sounds.cpp
  crash_sound_sheet.cpp
  fault_sheet.cpp
  sheet_engines.cpp
  wound_sheet.cpp
  flak_sheet.cpp
  sheet_flight.cpp
  sheet_scene.cpp
  hit_sheet.cpp
  hit_sounds.cpp
  front_view.cpp
  showcase_view.cpp
  game_dir.cpp
  hangar_view.cpp
  plane_sprites.cpp
  main.cpp
  menu_view.cpp
  mp_view.cpp
  pad_view.cpp
  rules_view.cpp
  sheet_files.cpp
  slots_view.cpp
  sound_board.cpp
  ui_draw.cpp)
set_target_properties(wof PROPERTIES OUTPUT_NAME "WingsOfFreedom")
# The build's full version (design/saves.md, Versions), which save slots are stamped with and the
# title shows. The release workflow gives the tag without its v (-DWOF_BUILD_TAG=0.1.0-pre.80);
# every other build (local, pull request test builds) is <VERSION>-dev.
set(WOF_BUILD_TAG "" CACHE STRING "The release tag this build is, without the v; empty: a dev build")
if(WOF_BUILD_TAG)
  set(WOF_BUILD "${WOF_BUILD_TAG}")
else()
  set(WOF_BUILD "${PROJECT_VERSION}-dev")
endif()
target_compile_definitions(wof PRIVATE WOF_VERSION="${PROJECT_VERSION}" WOF_BUILD="${WOF_BUILD}")
find_package(Threads REQUIRED) # the sprites bake on a background thread
target_link_libraries(wof PRIVATE wof_core wof_net SDL3::SDL3-static Threads::Threads wof_warnings)

# The app icon (assets/icon). A Windows .exe carries it as a resource, which SDL also gives the
# window and the taskbar; WOF_EXE_ICON tells the game not to replace that with a single picture.
if(WIN32)
  target_sources(wof PRIVATE wof.rc)
  set_source_files_properties(wof.rc PROPERTIES
    OBJECT_DEPENDS ${PROJECT_SOURCE_DIR}/assets/icon/wings-of-freedom.ico)
  target_compile_definitions(wof PRIVATE WOF_EXE_ICON)
endif()

# The art beside the built game, as installed. The copy only ever adds: so the engine specs an older
# build left there (sound/engines, in the build's own folder) go first, or their engines would play
# the engine model still (#419, decided 58).
add_custom_command(TARGET wof POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E rm -rf $<TARGET_FILE_DIR:wof>/assets/sound/engines
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${PROJECT_SOURCE_DIR}/assets $<TARGET_FILE_DIR:wof>/assets
  VERBATIM)

# tools/dev.sh build stages the game with: cmake --install <dir> --component game
install(TARGETS wof RUNTIME DESTINATION . COMPONENT game)
if(EXISTS ${PROJECT_SOURCE_DIR}/assets)
  install(DIRECTORY ${PROJECT_SOURCE_DIR}/assets DESTINATION . COMPONENT game)
endif()
