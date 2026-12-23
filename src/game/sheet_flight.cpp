#include "game/sheet_flight.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string_view>

#include "core/engine_model.hpp"
#include "core/engine_sound.hpp"
#include "core/gun_spec.hpp"
#include "core/planes.hpp"
#include "core/sound_recipe.hpp"
#include "core/sound_sheet.hpp"
#include "core/synth.hpp"
#include "core/tuning.hpp"
#include "game/asset_path.hpp"
#include "game/audio.hpp"
#include "game/sheet_files.hpp"

namespace wof::game {

std::string mode_word(HearMode m) {
    return m == HearMode::Simulation ? "SIMULATION" : "ARCADE";
}

std::string suffix(HearMode m) {
    return m == HearMode::Simulation ? "-sim" : "";
}

Kit make_kit(const std::string& base, const SoundParams& p) {
    Kit kit;
    const GunSoundParams gun = gun_params_of(p);
    kit.blasts = build_blast_tables(gun.level_spread);
    kit.crashes = build_crash_tables();
    kit.flak = build_flak_tables(gun.level_spread);
    if (const auto text = read_text(asset_file(base, "sound", "bomb-rush.txt"))) {
        const RecipeParse parse = parse_recipe(*text);
        if (parse.ok() && !parse.recipe.loop) {
            kit.rush = render(parse.recipe);
        }
    }
    const std::array<GunSpecEntry, kGunTypes> specs = read_gun_specs(base, false);
    std::array<const GunSoundSpec*, kGunTypes> good{};
    for (std::size_t t = 0; t < specs.size(); ++t) {
        good[t] = specs[t].ok() ? &specs[t].parse.spec : nullptr;
    }
    kit.guns = build_gun_table_set(good, gun_table_keys(), gun);
    const EngineSpecSource source = [&base](std::string_view family) {
        return read_text(asset_file(base, "sound/engines", std::string(family) + ".txt"));
    };
    const EngineSound e = engine_sound(PlaneId::Hurricane1, Outfit{});
    if (const auto text = source(family_id(e.family))) {
        const EngineSpecParse parse = parse_engine_spec(*text, source);
        if (parse.ok()) {
            kit.engine = parse.spec;
        }
    }
    return kit;
}

void Flight::engine() {
    if (!kit_.engine) {
        return;
    }
    const EngineSound e = engine_sound(PlaneId::Hurricane1, Outfit{});
    const EngineRow row = engine_row(e);
    VoiceParams v;
    v.gain = own_engine_gain(mode_, p_);
    v.muffle_hz = own_engine_muffle(mode_, cockpit_of(PlaneId::Hurricane1), p_).hz;
    v.model[0] = {e.rpm * kUnity, kUnity, 0, 150, true, highcut_q16(p_.engine_highcut)};
    const char* id = family_id(e.family);
    engine_ = mixer_.play_engine(build_engine(*kit_.engine, row), row, 1,
                                 {engine_seed(id, 0, 0), engine_seed(id, 1, 0)}, placed(v));
}

void Flight::guns() {
    fit_ = gun_fit_of(plane_type(PlaneId::Hurricane1));
    std::array<GunSlotPlay, kMaxGunSlots> slots = own_slots(fit_, mode_, p_);
    std::array<std::uint32_t, kMaxGunSlots> seeds{};
    for (int s = 0; s < fit_.count; ++s) {
        const auto i = static_cast<std::size_t>(s);
        const int at = find_gun_table(kit_.guns.keys, fit_.slot[i].type, fit_.slot[i].rpm);
        slots[i].tables = at >= 0 ? &kit_.guns.tables[static_cast<std::size_t>(at)] : nullptr;
        seeds[i] = gun_seed(0, s);
    }
    guns_ = mixer_.play_guns(slots, fit_.count, seeds, gun_params_of(p_),
                             placed(own_guns_heard(mode_, Cockpit::Closed, p_)));
}

void Flight::another(float away) {
    const GunFit fit = gun_fit_of(plane_type(PlaneId::Hurricane1));
    std::array<GunSlotPlay, kMaxGunSlots> slots = outside_slots(fit);
    std::array<std::uint32_t, kMaxGunSlots> seeds{};
    for (int s = 0; s < fit.count; ++s) {
        const auto i = static_cast<std::size_t>(s);
        const int at = find_gun_table(kit_.guns.keys, fit.slot[i].type, fit.slot[i].rpm);
        slots[i].tables = at >= 0 ? &kit_.guns.tables[static_cast<std::size_t>(at)] : nullptr;
        seeds[i] = gun_seed(1, s);
    }
    fit_ = fit;
    const Muffle canopy = outside_muffle(mode_, true, Cockpit::Closed, p_);
    others_ = mixer_.play_guns(slots, fit.count, seeds, outside_gun_params(p_),
                               placed(outside_guns_heard(away, mode_, true, canopy, p_)));
    if (kit_.engine) {
        const EngineSound e = engine_sound(PlaneId::Hurricane1, Outfit{});
        const EngineRow row = engine_row(e);
        VoiceParams v;
        v.gain = distance_gain(away, p_) * canopy.gain;
        v.muffle_hz = canopy.hz;
        v.model[0] = {e.rpm * kUnity, kUnity, 0, 150, true, highcut_q16(p_.engine_highcut)};
        const char* id = family_id(e.family);
        (void)mixer_.play_engine(build_engine(*kit_.engine, row), row, 1,
                                 {engine_seed(id, 0, 1), engine_seed(id, 1, 1)}, placed(v));
    }
}

void Flight::fire_rounds(VoiceId id, int held) {
    std::array<int, kMaxGunSlots> rounds{};
    for (int s = 0; s < fit_.count; ++s) {
        const GunFitSlot& g = fit_.slot[static_cast<std::size_t>(s)];
        rounds[static_cast<std::size_t>(s)] = static_cast<int>(
            rounds_by_tick(g.rpm * g.guns, held - 1) - rounds_by_tick(g.rpm * g.guns, held - 2));
    }
    mixer_.fire(id, rounds);
}

void Flight::plan() {
    actions_.clear();
    listen_.plan(
        flight_.world().bodies, flight_.world().bombs, flight_.clocks(), flight_.listener(mode_),
        p_,
        {kit_.rules.flight.gravity, kit_.rules.scale.u_per_mph, kit_.rules.weapon.blast_radius_u},
        true, 40, false, actions_);
    for (const BlastAction& a : actions_) {
        run(a);
    }
    gun_actions_.clear();
    flak_.plan(flight_.world().bodies, flight_.world(), flight_.clocks(), flight_.listener(mode_),
               p_, true, 40, false, gun_actions_);
    for (const GunVoiceAction& a : gun_actions_) {
        run_gun(a);
    }
}

void Flight::hold(EffectsHold how) {
    frozen_ = how != EffectsHold::None;
    mixer_.hold_effects(how, static_cast<int>(p_.death_fade_s * static_cast<float>(kRate)));
}

void Flight::leave() {
    actions_.clear();
    listen_.stop_all(actions_);
    for (const BlastAction& a : actions_) {
        run(a);
    }
    gun_actions_.clear();
    flak_.stop_all(gun_actions_);
    for (const GunVoiceAction& a : gun_actions_) {
        run_gun(a);
    }
}

void Flight::tick(bool fire) {
    if (!frozen_) {
        flight_.tick(kit_.rules);
        const LookParams look;
        listen_.collect(flight_.world(), flight_.before(), flight_.clocks(),
                        {0,
                         kit_.rules.weapon.blast_radius_u,
                         look.wreck_steep_deg,
                         look.wreck_shallow_deg,
                         {}});
        flak_.collect(flight_.world(), flight_.clocks());
    }
    plan();
    held_ = fire ? held_ + 1 : 0;
    if (fire) {
        fire_rounds(guns_, held_);
    }
    if (others_.valid() && !frozen_) {
        fire_rounds(others_, ++others_held_);
    }
    std::array<std::int16_t, 2 * kTick> stereo{};
    if (take_.limited) {
        mixer_.play_out(stereo.data(), kTick);
    } else {
        mixer_.mix(stereo.data(), kTick);
    }
    for (std::size_t i = 0; i < stereo.size(); i += 2) {
        out_.push_back(stereo[i]);
    }
    for (const std::int16_t v : stereo) {
        most_ = std::max(most_, std::abs(static_cast<int>(v)));
        cut_ += v == 32767 || v == -32768 ? 1 : 0;
    }
}

// As the front end does (game/blast_sounds, run_guns).
void Flight::run_gun(const GunVoiceAction& a) {
    VoiceId& id = flak_voices_[static_cast<std::size_t>(a.voice)];
    switch (a.kind) {
    case GunVoiceAction::Kind::Start: {
        std::array<GunSlotPlay, kMaxGunSlots> slots = a.slots;
        const int at = find_gun_table(kit_.guns.keys, a.fit.slot[0].type, a.fit.slot[0].rpm);
        slots[0].tables = at >= 0 ? &kit_.guns.tables[static_cast<std::size_t>(at)] : nullptr;
        PlayOptions how;
        how.kind = SoundKind::Explosions;
        id = mixer_.play_guns(slots, a.fit.count, a.seeds, a.gun, placed(a.params), how);
        break;
    }
    case GunVoiceAction::Kind::Fire:
        mixer_.fire(id, a.rounds);
        flak_rounds_ += a.rounds[0];
        break;
    case GunVoiceAction::Kind::Set:
        mixer_.set(id, placed(a.params));
        break;
    case GunVoiceAction::Kind::Stop:
        mixer_.stop(id);
        break;
    }
}

void Flight::run(const BlastAction& a) {
    VoiceId& id = voices_[static_cast<std::size_t>(a.slot)];
    PlayOptions how;
    how.from = a.from;
    how.kind = SoundKind::Explosions;
    how.level = a.level;
    how.full = a.full;
    how.length = a.length;
    switch (a.kind) {
    case BlastAction::Kind::Blast:
        if (const BlastTables::Sound* s =
                kit_.blasts.find(a.size, variant_ >= 0 ? variant_ : a.variant)) {
            id = mixer_.play(kit_.blasts.at(*s), s->length, placed(a.params), how);
        }
        break;
    case BlastAction::Kind::Crash:
        // As the front end starts it (game/blast_sounds): yours kept, and ringing on.
        how.keep = a.slot == kOwnCrashSlot;
        how.rings = how.keep;
        id = mixer_.play_crash(&kit_.crashes, a.plan, placed(a.params), how);
        break;
    case BlastAction::Kind::Burst:
    case BlastAction::Kind::Fire: {
        const bool burst = a.kind == BlastAction::Kind::Burst;
        if (const FlakTables::Sound* s =
                burst ? kit_.flak.burst(a.size, a.variant) : kit_.flak.fire(a.size, a.variant)) {
            id = mixer_.play(kit_.flak.at(*s), s->length, placed(a.params), how);
        }
        bursts_ += burst ? 1 : 0;
        break;
    }
    case BlastAction::Kind::Rush:
        id = mixer_.play(kit_.rush.data(), static_cast<int>(kit_.rush.size()), placed(a.params),
                         how);
        break;
    case BlastAction::Kind::Set:
        mixer_.set(id, placed(a.params));
        break;
    case BlastAction::Kind::Stop:
        mixer_.stop(id);
        break;
    }
}

double loudest_125(const Samples& s, std::size_t from, std::size_t to) {
    const std::size_t window = samples_at(0.125);
    double most = kSilentDb;
    for (std::size_t i = from; i + window <= std::min(to, s.size()); i += window / 8) {
        most = std::max(most, rms_db(s, i, i + window));
    }
    return most;
}

} // namespace wof::game
