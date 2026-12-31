#pragma once

// Saves drop the CheatManager, and only a fresh level creates one.
namespace cheats {
void restore() {
    auto viewport=ue::viewport();
    auto player=viewport ? viewport->player : nullptr;
    if(!player || player->cheatManager) return;
    auto addCheats=ue::find<ue::Function>(L"Engine.PlayerController.AddCheats");
    if(addCheats) ue::callScript(&player->object,addCheats);
}
}
