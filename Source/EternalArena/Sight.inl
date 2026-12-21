// Shared by the game HUD and the settings preview. Coordinates are canvas units.
template<class LineFn,class BoxFn>
static void DrawSight(const FPlayerPrefs& P,float X,float Y,LineFn Line,BoxFn Box)
{
    const float S=P.ReticleScale*.01f;
    const FLinearColor Shadow(.002f,.005f,.009f,.84f);
    for(int Pass=0;Pass<2;++Pass)
    {
        const auto Ink=Pass?P.Color():Shadow;
        float L=(Pass?2:4)*S;
        if(!P.Mark)
            for(int Side:{-1,1})
            {
                Line(X+Side*6*S,Y,X+Side*14*S,Y,L,Ink);
                Line(X,Y+Side*6*S,X,Y+Side*14*S,L,Ink);
            }
        if(P.Mark==2)
            for(int I=0;I<24;++I)
            {
                float A=PI*I/12,B=PI*(I+1)/12;
                Line(X+11*S*cos(A),Y+11*S*sin(A),X+11*S*cos(B),Y+11*S*sin(B),L,Ink);
            }
        L*=P.Mark==1?1.4f:.6f;
        Box(X-L,Y-L,2*L,2*L,Ink);
    }
}
