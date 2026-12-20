#pragma once
#include "CoreMinimal.h"
#include "Dom/JsonObject.h"
namespace Flow
{
using Doc = TSharedPtr<FJsonObject>;
inline FVector Vector(const TArray<TSharedPtr<FJsonValue>>& A)
{
    return FVector(A[0]->AsNumber(),A[1]->AsNumber(),A[2]->AsNumber());
}
inline FVector V(const Doc& D,const TCHAR* Key) { return Vector(D->GetArrayField(Key)); }
inline double N(const Doc& D,const TCHAR* Key) { return D->GetNumberField(Key); }
inline Doc At(const Doc& D,const TCHAR* Key) { return D->GetObjectField(Key); }
inline FVector P(double X,double Y,double Z) { return {-Y*100,X*100,Z*100}; }
}
