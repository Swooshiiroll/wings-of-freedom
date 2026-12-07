# Pure C++20 simulation core: no SDL, no I/O. Unit tests link only this.
add_library(wof_core STATIC
  ai.cpp
  base.cpp
  blast_fx.cpp
  bomb_model.cpp
  bomb_sheet.cpp
  camera.cpp
  canopy.cpp
  cockpit_damage.cpp
  crater.cpp
  damage.cpp
  canvas.cpp
  dashboard.cpp
  dashboard_art.cpp
  jet_panel.cpp
  fighter.cpp
  fire.cpp
  fit_text.cpp
  fitting.cpp
  fixed_step.cpp
  flak.cpp
  flight.cpp
  ground.cpp
  gunners.cpp
  front.cpp
  hangar.cpp
  layout.cpp
  menu.cpp
  needle_wag.cpp
  pixel_font.cpp
  plane_rules.cpp
  planes.cpp
  radar.cpp
  progress.cpp
  raster.cpp
  score.cpp
  secret.cpp
  settings.cpp
  slot_list.cpp
  slots.cpp
  hitbox.cpp
  launcher_ui.cpp
  targeting.cpp
  targets.cpp
  training.cpp
  tuning.cpp
  upgrades.cpp
  version.cpp
  view.cpp
  waves.cpp
  weapons.cpp
  wireframe.cpp
  world.cpp)
target_include_directories(wof_core PUBLIC ${PROJECT_SOURCE_DIR}/src)
target_compile_features(wof_core PUBLIC cxx_std_20)
target_link_libraries(wof_core PRIVATE wof_warnings)
