#pragma once
// [SC3] The room shells: floor, 4 walls, ceiling and window panel for both rooms, textured (Poly Haven,
// CC0; the Assets sheet's R- rows). Each piece is its own small .obj model, written by
// tools/make_room_shell.py and loaded through model.h like the furniture, so the world is still built
// from imported models (p1). They don't count toward the 8 models per room (Open question 3).
// Each piece is a separate object, so Top, Front and Side can hide the ceiling or the nearest wall
// (hideShellInViews, VW2-VW4).

#include <string>

#include "../engine/Scene.h"
#include "Views.h"

// Adds one room's shell pieces from assets/models/<folder>/. The ids are the Assets sheet's, with the
// four walls told apart by side, e.g. "R-02-front".
inline void addRoomShell(Scene& s, const std::string& folder, const std::string& floorId, const std::string& wallId,
                         const std::string& ceilingId, const std::string& windowId)
{
    const std::string dir = "assets/models/" + folder + "/";
    // The pieces are already in room coordinates, so each one goes at the origin, unturned.
    s.add(floorId, dir + "floor.obj", glm::vec3(0.0f));
    s.add(wallId + "-left", dir + "wall_left.obj", glm::vec3(0.0f));
    s.add(wallId + "-right", dir + "wall_right.obj", glm::vec3(0.0f));
    s.add(wallId + "-back", dir + "wall_back.obj", glm::vec3(0.0f));
    s.add(wallId + "-front", dir + "wall_front.obj", glm::vec3(0.0f));
    s.add(ceilingId, dir + "ceiling.obj", glm::vec3(0.0f));
    s.add(windowId, dir + "window.obj", glm::vec3(0.0f));
}

// [SC3] Scene 1, the living room (6 x 5 m, 2.8 m high, window on the left wall; ART1).
inline void addLivingRoomShell(Scene& s)
{
    addRoomShell(s, "RoomShell_LivingRoom", "R-01", "R-02", "R-03", "R-04");
}

// [SC3] Scene 2, the child's bedroom (5 x 4 m, 2.8 m high, window on the left wall; ART2). Called from
// loadScene2 once the bedroom exists (SC2).
inline void addBedroomShell(Scene& s)
{
    addRoomShell(s, "RoomShell_Bedroom", "R-06", "R-07", "R-08", "R-09");
}

// [SC3] [VW2-VW4] What each view hides, in both rooms: the ceiling in Top, the front wall (+z) in Front
// and the right wall (+x) in Side. An id the current room doesn't have is skipped.
inline void hideShellInViews(Views& views)
{
    views.hideInTop = {"R-03", "R-08"};
    views.hideInFront = {"R-02-front", "R-07-front"};
    views.hideInSide = {"R-02-right", "R-07-right"};
}
