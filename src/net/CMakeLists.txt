# Multiplayer's network (design/multiplayer.md): ENet sessions, the LAN list and players' keys.
# No SDL, so the server program (phase 4) can use it too.
add_library(wof_net STATIC
  crypto.cpp
  game_link.cpp
  lan.cpp
  session.cpp)
target_include_directories(wof_net PUBLIC ${PROJECT_SOURCE_DIR}/src)
target_compile_features(wof_net PUBLIC cxx_std_20)
target_link_libraries(wof_net PUBLIC wof_core PRIVATE enet monocypher wof_warnings)
