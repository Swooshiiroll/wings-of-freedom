#pragma once

#include <string>

namespace wof::game {

// --sound-sheet's bombs (#409 step 1; design/sound_blasts.md): the blast bank and the falling rush
// as the game builds them, heard as the game hears them (core/blast_listen, a tick at a time from a
// world's events and falling bombs) and mixed by its mixer, into `folder`:
// - blast-WEIGHT-near.wav, -far, -near-sim and -far-sim: a bomb of that weight 1,000 ft below you
//   (near) and 5,000 ft (far), in ARCADE and SIMULATION (-sim), its four variants in turn;
// - rush-WEIGHT.wav: a bomb falling past 60 u from you, from 5,000 ft over you, and bursting;
// - bombs-stick-1000ft.wav and -5000ft, and -sim: six 250 lb bombs dropped by you from that height,
//   one every bomb_interval_s, your engine at full throttle under them;
// - bomb-near-you.wav and -sim: you're low, and another plane's 500 lb bomb falls and bursts close;
// - bombs-guns.wav and -sim: your eight Brownings firing low over a stick of 1,000 lb bombs, as the
//   device plays it, through the final limiter; and bombs-guns-unlimited, the same mix without it,
//   cut flat at full scale; bombs-guns-eight and its -unlimited, eight planes' sticks at once from
//   250 ft, the busiest a co-op flight makes it.
// Mono, so no pan is in them: each voice hard left, as the guns' and hits' renders have it, but for
// the bombs-guns ones, placed as in flight (their left side), so 3 dB under those. Each with its
// picture, PNG, and a numbers.txt line (appended to `numbers`); then every size's measures, how
// loud each bomb is against your guns, what the limiter does in those mixes, what it all costs as a
// share of one core, and the spec's guards. `base` is the executable's folder. 0 if every guard but
// the timed one held and every file saved, else 1.
[[nodiscard]] int save_blast_models(const std::string& base, const std::string& folder,
                                    std::string& numbers);

} // namespace wof::game
