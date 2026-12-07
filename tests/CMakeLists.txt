# Unit tests: core library only, so they run headless (no window, no GPU) locally and on CI.
add_executable(wof_tests
  test_main.cpp
  test_app_icon.cpp
  test_secret.cpp
  test_jet_panel.cpp
  test_layout.cpp
  test_menu.cpp
  test_needle_wag.cpp
  test_ai.cpp
  test_base.cpp
  test_blast_fx.cpp
  test_bomb_model.cpp
  test_bombers.cpp
  test_burn.cpp
  test_planes.cpp
  test_roster.cpp
  test_camera.cpp
  test_cockpit_damage.cpp
  test_crater.cpp
  test_dashboard.cpp
  test_dashboard_art.cpp
  test_damage.cpp
  test_dither.cpp
  test_fighter.cpp
  test_fire.cpp
  test_front.cpp
  test_fit_data.cpp
  test_fitting.cpp
  test_flak.cpp
  test_fixed_step.cpp
  test_flight.cpp
  test_ground.cpp
  test_iso.cpp
  test_rng.cpp
  test_settings.cpp
  test_targeting.cpp
  test_targets.cpp
  test_tree.cpp
  test_training.cpp
  test_tuning.cpp
  test_view.cpp
  test_waves.cpp
  test_weapons.cpp
  test_world.cpp)
target_compile_definitions(wof_tests PRIVATE WOF_ASSETS_DIR="${PROJECT_SOURCE_DIR}/assets")
target_link_libraries(wof_tests PRIVATE wof_core doctest::doctest wof_warnings)
add_test(NAME core COMMAND wof_tests)
