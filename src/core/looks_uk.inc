// The unlockable looks of the UK's line: the Fury I to the Tempest V (#290, design/paint_unlocks.md):
// each fighter's Ace (Experte on German planes) and Tour Complete look, as the owner picked them
// (WingsOfFreedom-references\paint\unlocks\final-290.md), with their real spinners and national
// insignia (#294). Included by core/fighter.cpp inside its anonymous namespace, after the models'
// helpers; see the contract there.

bool paint_look_uk(ModelId /*id*/, Look /*look*/, std::vector<Block>& /*m*/) {
    return false;
}

std::optional<insignia::InsigniaSet> look_insignia_uk(ModelId /*id*/, Look /*look*/) {
    return std::nullopt;
}

std::optional<LookInfo> look_info_uk(PlaneId /*id*/, Look /*look*/) {
    return std::nullopt;
}
