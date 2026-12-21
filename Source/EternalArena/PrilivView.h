#pragma once

#include "ProceduralMeshComponent.h"

namespace PrilivView
{
// Equipment and suit parts are single-section meshes without collision.
// Keep the render proxy and its geometry across weapon changes and respawns.
// Enqueue only changes, otherwise even identical states send a render command.
inline void Show(UProceduralMeshComponent* Part, bool Visible)
{
    checkSlow(Part->GetNumSections() == 1);
    if (Part->IsMeshSectionVisible(0) != Visible)
        Part->SetMeshSectionVisible(0, Visible);
}
}
