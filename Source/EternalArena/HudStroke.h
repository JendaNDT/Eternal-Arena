#pragma once

#include "BatchedElements.h"
#include "CanvasTypes.h"
#include "GlobalRenderResources.h"

// Feed screen-space markings into the same flat triangle batch as the HUD.
// The thick-line path creates a new rasterizer state per batch on D3D12.
// A swept square keeps the old cap and diagonal coverage without new states.
namespace PrilivHUD
{
inline void Stroke(FCanvas& Canvas, float X, float Y, float U, float V, float Width, FLinearColor Ink)
{
    if (Width <= 0.f) return;
    if (X > U) { Swap(X,U); Swap(Y,V); }
    const float R = Width * .5f;
    const float H = V < Y ? -R : R;
    auto* Batch = Canvas.GetBatchedElements(FCanvas::ET_Triangle, nullptr, GWhiteTexture, SE_BLEND_Translucent);
    const auto Hit = Canvas.GetHitProxyId();
    auto Point = [&](float A, float B)
    {
        return Batch->AddVertexf(FVector4f(A,B,0,1), FVector2f::ZeroVector, Ink, Hit);
    };
    auto Face = [&](int32 A, int32 B, int32 C)
    {
        Batch->AddTriangle(A,B,C,GWhiteTexture,SE_BLEND_Translucent);
    };
    const int32 A=Point(X-R,Y-H), B=Point(X+R,Y-H), C=Point(U+R,V-H);
    const int32 D=Point(U+R,V+H), E=Point(U-R,V+H), F=Point(X-R,Y+H);
    Face(A,B,C); Face(A,C,D); Face(A,D,E); Face(A,E,F);
}
}
