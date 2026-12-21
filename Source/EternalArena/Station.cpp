#include "PrilivArena.h"
#include "FlowData.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"

#include "PrilivMesh.h"

UProceduralMeshComponent* APrilivArena::Mesh(FPrilivMesh& G,bool Glow)
{
    auto* Section=NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient);
    Section->SetupAttachment(RootComponent);
    Section->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Section->SetCanEverAffectNavigation(false);
    Section->SetCastShadow(!Glow);
    Section->CreateMeshSection_LinearColor(0,G.Points,G.Indices,G.Normals,{},G.Colors,{},false,false);
    Section->SetMaterial(0,Glow?Beam.Get():Metal.Get());
    Section->RegisterComponent();
    return Section;
}

void APrilivArena::Tick(float Dt)
{
    Super::Tick(Dt);
    Angle=FMath::Fmod(Angle+Dt*.31,Circle);
    for(int I=0;I<Rotors.Num();++I)
        Rotors[I]->SetRelativeRotation(FQuat(Axes[I],Angle));
}

void APrilivArena::ShowTrails(bool Show)
{
    if(Trails) Trails->SetVisibility(Show);
}

void APrilivArena::TrainingMarks(bool Show)
{
    if(TrainingBases) TrainingBases->SetVisibility(Show);
    if(TrainingLights) TrainingLights->SetVisibility(Show);
}

void APrilivArena::Dress()
{
    Current=!FParse::Param(FCommandLine::Get(),TEXT("ClassicLook"));
    if(Current)
    {
        if(FApp::CanEverRender()) WhiteCurrent();
        return;
    }
    using namespace Flow;
    FPrilivMesh G,L;
    auto Stripe=[&](V3 A,V3 B,double W,C Color){ L.Bar(A,B,W,1.3,Color); };
    auto FaceWall=[&](V3 P,V3 N,double Width,double Height,bool Rotor,bool Border,bool Warm)
    {
        // P is the foot of the facade, U points to viewer's right.
        V3 U=V3::CrossProduct(AxisZ,N);
        const C Accent=Warm?Copper:Sea;
        const C Signal=Warm?Gold:Ice;
        auto Pad=[&](double A,double H,double W,double Tall,double Depth,C Color)
        { G.Plate(P+U*A+AxisZ*H+N*Depth,U*(W*.5),AxisZ*(Tall*.5),Color); };
        Pad(0,Height*.5,Width,Height,1,Border?Hull:Chalk);
        Pad(0,100,Width,200,2,Hull);
        Pad(0,32,Width,64,3,Dark);
        Pad(0,200,Width,23,3,Accent);
        Pad(0,Height-70,Width,140,2,Dark);
        Pad(0,Height-144,Width,10,3,Accent);
        int Panels=FMath::Max(1,FMath::RoundToInt(Width/230));
        for (int I=0; I<Panels; ++I)
        {
            const double Gap=Width/Panels, AtX=(I+.5)*Gap-Width*.5;
            Pad(AtX,Height*.5,Gap-5,Height-440,2.4,Border?RGB(0x3c505d):RGB(I%2?0xa9b8bd:0xb8c3c4));
            Pad(AtX,Height-253,Gap-22,56,3,Dark);
            for(int J=0;J<5;++J) Pad(AtX,Height-274+J*10,Gap-34,4,4,Hull);
            if(Border && I%2==0)
            {
                Pad(AtX,540,Gap-22,474,3,Dark);
                for(int J=0;J<8;++J)
                    Pad(AtX,354+J*52,Gap-46,35,4,Hull);
                L.Plate(P+U*AtX+N*5+AxisZ*828,U*42,AxisZ*4,Signal);
            }
            Pad(AtX,126,Gap-12,106,3,RGB(0x283740));
            if(!Border) Pad(AtX,490,Gap-8,5,3,Hull);
        }
        for (int Side:{-1,1})
        {
            const double Outer=Side*(Width/2-19);
            Pad(Outer,Height*.5,36,Height,4,Dark);
            Pad(Outer,328,30,616,5,Accent);
            L.Plate(P+N*6+U*Outer+AxisZ*150,U*5,AxisZ*71,Signal);
            Pad(Outer,Height-127,19,254,5,Accent);
        }
        if (!Border && Width>=295 && !Rotor)
        {
            Pad(-Width*.5+113,386,138,248,3.8,Accent);
            const int Level=P.Z>700?8:P.Z>300?4:0;
            G.Digit(P+U*(-Width*.5+113)+N*5+AxisZ*384,U,AxisZ,Level,41,Chalk);
            L.Plate(P+N*5+AxisZ*66,U*(Width*.27),AxisZ*2.7,Signal);
        }
        if (!Rotor) return;
        const V3 Core=P+N*7+AxisZ*829;
        G.Plate(Core,U*575,AxisZ*623,Dark);
        G.Ring(Core+N,U,AxisZ,565,18,Chalk,80);
        G.Ring(Core+N*2,U,AxisZ,528,54,Hull,80);
        L.Ring(Core+N*3,U,AxisZ,489,6,Ice,80);
        G.Ring(Core+N*4,U,AxisZ,454,36,Sea,80);
        FPrilivMesh Blades;
        for(int I=0;I<32;++I)
        {
            const double A=I*Circle/32.;
            const V3 R=U*cos(A)+AxisZ*sin(A),Q=-U*sin(A)+AxisZ*cos(A);
            V3 B=Core+N*5;
            V3 Tip=R*355+Q*172;
            Blades.Face(R*124,Tip,R*340+Q*224,R*121+Q*15,I%4?Chalk:RGB(0x7d9aa2));
            Blades.Face(R*124,Tip,Tip+Q*8,R*124+Q*5,Sea);
            if(I%4==0)
            {
                G.Plate(B+R*533,R*63,Q*13,Hull);
                L.Plate(B+R*541+N,R*18,Q*8,Ice);
            }
            if(I%2==0) L.Plate(B+R*503,R*15,Q*5,Gold);
        }
        auto* Wheel=Mesh(Blades,false);
        Wheel->SetRelativeLocation(Core+N*5);
        Rotors.Add(Wheel); Axes.Add(N);
        for(int I=0; I<72; ++I)
        {
            double AngleRad=I*Circle/72;
            V3 R=U*cos(AngleRad)+AxisZ*sin(AngleRad);
            V3 Q=-U*sin(AngleRad)+AxisZ*cos(AngleRad);
            G.Plate(Core+R*445+N*5,R*11,Q*3,Chalk);
        }
        G.Ring(Core+N*7,U,AxisZ,167,166,Hull);
        G.Ring(Core+N*8,U,AxisZ,151,35,Copper);
        L.Ring(Core+N*9,U,AxisZ,107,9,Gold);
        L.Ring(Core+N*10,U,AxisZ,55,55,Ice);
        for(int J=0; J<11; ++J)
            G.Plate(P+N*7+U*((J-5)*98)+AxisZ*151,U*34,AxisZ*22,Copper);
    };

    for(auto& Value:Data->GetArrayField(TEXT("solids")))
    {
        Doc D=Value->AsObject();
        FString Id=D->GetStringField(TEXT("id")), Type=D->GetStringField(TEXT("surface"));
        if (Type==TEXT("glass")||Type==TEXT("invisible")) continue;
        V3 Mid=V(D,TEXT("center_cm")), Size=V(D,TEXT("size_cm")), Lo=Mid-Size*.5;
        bool Cover=Type==TEXT("cover")||Type==TEXT("turbine"), Wall=Type==TEXT("wall");
        C Col=Type==TEXT("grate")?RGB(0x6d7f8e):Type==TEXT("sump")?RGB(0x496874):RGB(0x84949c);
        if (Cover || Wall) Col=Dark;
        TArray<V3> Vert;
        for(auto& A:D->GetArrayField(TEXT("vertices_local_cm"))) Vert.Add(Mid+Vector(A->AsArray()));
        for(auto& F:D->GetArrayField(TEXT("triangles")))
        {
            auto& Tri=F->AsArray();
            V3 A=Vert[Tri[0]->AsNumber()],B=Vert[Tri[1]->AsNumber()],Q=Vert[Tri[2]->AsNumber()];
            V3 Normal=V3::CrossProduct(B-A,Q-A).GetSafeNormal();
            C Paint=Normal.Z>.5?Col:(Type==TEXT("grate")?Copper:Hull);
            G.Tri(A,B,Q,Paint,Paint,Paint);
        }
        if (Cover)
        {
            for(int J:{-1,1})
            {
                FaceWall(Mid+AxisX*(J*Size.X*.5)-AxisZ*Size.Z*.5,AxisX*J,Size.Y,Size.Z,Id==TEXT("T"),false,Mid.Y>3600);
                FaceWall(Mid+AxisY*(J*Size.Y*.5)-AxisZ*Size.Z*.5,AxisY*J,Size.X,Size.Z,Id==TEXT("T"),false,Mid.Y>3600);
            }
        }
        else if (Wall && Id!=TEXT("SouthBase"))
        {
            const V3 N=Id==TEXT("North")?-AxisX:Id==TEXT("West")?AxisY:-AxisY;
            const double Width=Id==TEXT("North")?7200:5600;
            FaceWall(Mid+N*20-AxisZ*Size.Z*.5,N,Width,Size.Z,false,true,Id==TEXT("East"));
        }
        else if (!Wall)
        {
            const bool Ramp=Id.StartsWith(TEXT("R"))&&!Id.StartsWith(TEXT("Rim"));
            const bool High=Type==TEXT("grate");
            const double Top=Lo.Z+Size.Z;
            const V3 Offset=AxisZ*(Size.Z*.5+.7);
            if(!Ramp)
            {
                for(double A=Lo.X+100; A<Lo.X+Size.X; A+=200)
                    G.Plate(V3(A,Mid.Y,Top+.52),AxisX*.85,AxisY*(Size.Y*.5),Hull);
                for(double A=Lo.Y+100; A<Lo.Y+Size.Y; A+=200)
                    G.Plate(V3(Mid.X,A,Top+.52),AxisX*(Size.X*.5),AxisY*.85,Hull);
                if (High)
                {
                    for(int J:{-1,1})
                    {
                        V3 P=Mid+AxisY*(J*377)+Offset;
                        Stripe(P-AxisX*800,P+AxisX*800,12,Gold);
                        L.Bar(P-AxisX*800+AxisY*(23*J)-AxisZ*16,P+AxisX*800+AxisY*(23*J)-AxisZ*16,6,7,Gold);
                        G.Plate(P-AxisY*(J*24),AxisX*800,AxisY*12,Copper);
                    }
                }
            }
            else
            {
                V3 A=(Vert[0]+Vert[1])*.5;
                // Low and high edge centres computed from the actual slope vertices.
                V3 U=(Id==TEXT("R1")?-AxisY:Id==TEXT("R2")?AxisY:Id==TEXT("R3")?-AxisX:AxisX);
                V3 Side=V3::CrossProduct(AxisZ,U);
                double Run=High?800:1200;
                A=V3(Mid.X,Mid.Y,High?401:1)-U*(Run*.5);
                V3 B=A+U*Run+AxisZ*400;
                for(int J:{-1,1})
                {
                    Stripe(A+Side*(J*274),B+Side*(J*274),12,High?Gold:Ice);
                    G.Bar(A+Side*(J*248),B+Side*(J*248),24,2,High?Copper:Sea);
                }
                for(int I=1;I<Run/48;I++)
                {
                    V3 P=FMath::Lerp(A,B,I*48/Run);
                    G.Bar(P-Side*230,P+Side*230,4,1.2,Hull);
                }
                for(double K:{.18,.5,.82})
                {
                    V3 P=FMath::Lerp(A,B,K)+AxisZ*2;
                    for(int J:{-1,1}) Stripe(P-U*32+Side*(J*64)-AxisZ*(32*400/Run),P,12,Chalk);
                }
            }
        }
    }

    // Recessed rim and open bridge edges. Gaps stay clear at the four ramps.
    auto Lip=[&](V3 A,V3 B,C Col)
    {
        G.Bar(A-AxisZ*23,B-AxisZ*23,6,44,Hull);
        Stripe(A-AxisZ*12,B-AxisZ*12,8,Col);
        Stripe(A+AxisZ*1,B+AxisZ*1,12,Col);
    };
    for (double J:{12.,44.})
    {
        Lip(P(18,J,4),P(43,J,4),Ice);
        Lip(P(49,J,4),P(54,J,4),Ice);
    }
    for (double J:{18.,54.})
    {
        Lip(P(J,12,4),P(J,J==18?16:34,4),Ice);
        Lip(P(J,J==18?22:40,4),P(J,44,4),Ice);
    }
    for (int I=0; I<2; ++I)
    {
        const V3 A=I?P(54,34,4.01):P(6,16,4.01);
        for(int J:{0,6}) Stripe(A-AxisX*(100*J),A-AxisX*(100*J)+AxisY*1200,12,Gold);
    }

    Mesh(G,false); Mesh(L,true);
    LegacyCoast();
    MarkRoutes();
}

void APrilivArena::MarkRoutes()
{
    using namespace Flow;
    FPrilivMesh G,L;
    auto Stripe=[&](V3 A,V3 B,double W,C Color){ L.Bar(A,B,W,1.3,Color); };
    // Landing and training marks: broken concentric bands do not obstruct the player.
    if (!FParse::Param(FCommandLine::Get(),TEXT("DuelJoin")) && !FParse::Param(FCommandLine::Get(),TEXT("DuelHost")))
    for(const auto& KV:At(Data,TEXT("markers"))->Values)
    {
        auto Mark=KV.Value->AsObject();
        const auto B=V(Mark,TEXT("feet_cm"))+AxisZ*1.7;
        C Color=FString(KV.Key).StartsWith(TEXT("W"))?Gold:Ice;
        G.Ring(B,AxisX,AxisY,85,84,Hull);
        L.Ring(B+AxisZ*.6,AxisX,AxisY,84,5,Color,36,.88);
        L.Ring(B+AxisZ*.7,AxisX,AxisY,60,2,Color);
        for (int J:{-1,1}) L.Plate(B+AxisZ+AxisY*(J*14),AxisX*19,AxisY*6,Color);
    }
    // Menu-hosted matches share the world with practice. Keep the static
    // training emblems out of the replicated pickup layer.
    if(G.Points.Num())
    {
        TrainingBases=Mesh(G,false);
        TrainingLights=Mesh(L,true);
        G=FPrilivMesh{}; L=FPrilivMesh{};
    }
    for(auto B:{P(56.5,28,4.02),P(8,15.5,4.02)})
    {
        const V3 U=B.Y<1000?-AxisX:-AxisY;
        const V3 Q=V3::CrossProduct(AxisZ,U);
        for(int J:{-1,1})
        {
            Stripe(B+Q*(J*135),B+Q*(J*40),14,Chalk);
            Stripe(B+Q*(J*36)-U*27,B+U*4,11,Gold);
            for(int K=0;K<5;++K)
                Stripe(B+Q*(J*152)-U*(44*K),B+Q*(J*173)-U*(44*K),6,Gold);
        }
    }
    Mesh(G,false); Mesh(L,true);
    MakeTrails();
}

void APrilivArena::LegacyCoast()
{
    using namespace Flow;
    FPrilivMesh G,L;
    FRandomStream Random(4191);
    auto Stripe=[&](V3 A,V3 B,double W,C Color){ L.Bar(A,B,W,1.3,Color); };
    // Service hatch ribs, scale bars and shock absorbers facing the sump.
    for (double J:{12.,44.})
    {
        const double Side=J==12?-1:1;
        V3 A=P(18,J,0)+AxisX*(3*Side);
        for(int I=0;I<18;++I)
        {
            V3 B=A+AxisY*(I*200+100);
            G.Box(B+AxisZ*168,{4,184,275},RGB(0x253a47));
            G.Box(B+AxisX*(Side*2.7)+AxisZ*152,{4,165,222},RGB(0x384d59));
            G.Box(B+AxisX*(Side*5)+AxisZ*254,{3,158,12},Sea);
            for(int K=-3; K<=3; ++K)
                G.Box(B+AxisX*(Side*6)+AxisZ*105+AxisY*(K*18),{4,9,65},Dark);
            if(I%3==0) L.Box(B+AxisX*(Side*8)+AxisZ*301,{4,90,6},Ice);
        }
    }
    // Printed approach marks at the ends of the R1 jump.
    for(int I:{-1,1})
    {
        V3 A=P(8,22.64,4.025)+AxisY*(I*105);
        Stripe(A,A-AxisX*118,8,Chalk);
        Stripe(A,A-AxisY*(I*37),8,Chalk);
    }
    // South is an open view through the storm barrier.
    for (int I=0;I<=12;I++)
    {
        V3 A=P(I*6,56.35,4);
        G.Box(A+AxisZ*470,{52,29,940},Dark);
        L.Box(A+AxisX*27+AxisZ*83,{3,13,142},Ice);
        G.Bar(A+AxisZ*920,A-AxisX*580+AxisZ*1460,25,26,Hull);
    }
    G.Bar(P(0,56.3,13.3),P(72,56.3,13.3),62,62,Dark);
    L.Bar(P(0,56.03,4.2),P(72,56.03,4.2),8,8,Gold);
    // Cloud banks, sea glints and distant offshore wind turbines.
    const C Horizon=RGB(0xc0d1d2), Sky=RGB(0x213341);
    const V3 Center=P(36,28,0);
    for(int I=0;I<96;I++)
    {
        auto D=[](int A){return AxisX*cos(A*Circle/96)+AxisY*sin(A*Circle/96);};
        V3 A=Center+D(I)*170000,B=Center+D(I+1)*170000;
        V3 Upper=A+AxisZ*78000,End=B+AxisZ*78000;
        A-=AxisZ*5000; B-=AxisZ*5000;
        L.Tri(A,Upper,End,Horizon,Sky,Sky);
        L.Tri(A,End,B,Horizon,Sky,Horizon);
        L.Tri(Upper,Center+AxisZ*110000,End,Sky,RGB(0x122637),Sky);
    }
    // Cloud front and three layers of coastal ridges across the sea.
    for(int Band=0;Band<3;++Band)
    {
        auto Ridge=[&](int I)
        {
            const double Height=(6+Band*5)+4*sin(.43*I+Band)+3*sin(.99*I+Band*.6)+2*cos(3.21*I);
            return P(I*7-350,330+Band*48,Height);
        };
        C Low=RGB(0x547889),High=RGB(Band==0?0x47667b:0x688394);
        for(int I=0;I<110;++I)
        {
            V3 A=Ridge(I),B=Ridge(I+1);
            V3 D(A.X,A.Y,-380),E(B.X,B.Y,-380);
            L.Tri(D,E,B,Low,Low,High);
            L.Tri(D,B,A,Low,High,High);
        }
    }
    L.Plate(P(36,706,-3),AxisX*65000,AxisY*120000,RGB(0x214155));
    for (int I=0; I<2200;I++)
    {
        V3 B=P(Random.FRandRange(-260,300),Random.FRandRange(60,285),Random.FRandRange(-2.55,-1.62));
        L.Plate(B,AxisX*Random.FRandRange(14,53),AxisY*Random.FRandRange(42,540),I%8?RGB(0x345769):RGB(0x72a3b0));
    }
    for(int I=-14;I<15;I++)
    {
        V3 A=P(I*40,290,-3),B=A+AxisY*4150;
        V3 Summit=A+AxisY*1700+AxisZ*Random.FRandRange(700,3000);
        L.Tri(A,B,Summit,RGB(0x638d9d),RGB(0x668d9a),RGB(0xa0b9bb));
    }
    for(int I=0;I<8;I++)
    {
        V3 A=P(I*39-102,160+FMath::Abs(I-4)*15,-3);
        V3 B=A+AxisZ*Random.FRandRange(2200,4000);
        L.Box((B+A)*.5,{96,96,B.Z-A.Z},RGB(0x46647a));
        L.Ring(B+AxisX*70,AxisY,AxisZ,146,146,Hull);
        for(int K=0;K<3;K++)
        {
            double BladeAngle=K*Circle/3.+I*1.7;
            V3 Dir=AxisY*cos(BladeAngle)+AxisZ*sin(BladeAngle);
            V3 Q=V3::CrossProduct(AxisX,Dir);
            L.Tri(B+AxisX*80-Q*54,B+AxisX*80+Dir*1470,B+AxisX*80+Q*54,Chalk,Chalk,Chalk);
        }
    }
    for(int I=0; I<175;I++)
    {
        const double A=Random.FRandRange(0,Circle);
        const V3 N=AxisX*cos(A)+AxisY*sin(A);
        const V3 B=Center+N*68000+AxisZ*Random.FRandRange(2500,22500);
        L.Plate(B,V3::CrossProduct(AxisZ,-N)*Random.FRandRange(1500,12400),AxisZ*Random.FRandRange(50,550),
            RGB(I%2?0x546a7a:0x7892a2));
    }
    Mesh(G,false); Mesh(L,true);
}

void APrilivArena::MakeTrails()
{
    using namespace Flow;
    // Yellow short dashes on the outer circuit, cyan in the sump. No blocking geometry.
    FPrilivMesh Guidance;
    for (const TCHAR* Name:{TEXT("outer"),TEXT("inner")})
    {
        auto& Path=At(Data,TEXT("routes_cm"))->GetArrayField(Name);
        const C Track=FString(Name)==TEXT("outer")?Gold:Ice;
        for(int I=1; I<Path.Num(); ++I)
        {
            const V3 A=Vector(Path[I-1]->AsArray())+AxisZ*4, B=Vector(Path[I]->AsArray())+AxisZ*4;
            const V3 U=(B-A).GetSafeNormal(),Q=V3::CrossProduct(AxisZ,U);
            for(double J=80;J<(B-A).Size();J+=140)
            {
                V3 Tip=A+U*J;
                for(int Side:{-1,1}) Guidance.Bar(Tip,Tip-U*24+Q*(Side*24),6,1,Track);
            }
        }
    }
    Trails=Mesh(Guidance,true);
    ShowTrails(true);
}
