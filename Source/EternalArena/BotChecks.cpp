#include "Bots.h"
#include "AvatarMotion.h"
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBotLayers,"EternalArena.Priliv.BotLayers",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBotLayers::RunTest(const FString&)
{
    using namespace Tide;
    FPlayer Body;
    Body.Active=1; Body.HP=28; Body.Life=42; Body.Ack=16; Body.Yaw=0;
    Body.Pos=FVector(0,0,96); Body.Speed=FVector(0,400,0);
    FSkill Skill{18,60,1,360,.7,.5};
    FBotCourse Map;
    Map.Nodes.SetNum(3);
    Map.Nodes[0].Feet=FVector::ZeroVector;
    Map.Nodes[1].Feet=FVector(0,1200,0);
    Map.Nodes[2].Feet=FVector(800,0,0);
    Map.Nodes[0].Links={{1,ETravel::Run,1200},{2,ETravel::Run,800}};
    Map.Nodes[1].Site=0; Map.Types[0]=6;
    Map.Nodes[2].Site=1; Map.Types[1]=1;
    Map.Think=39; Map.Memory=144; Map.Arrival=77; Map.LowHealth=52; Map.Avoid=500;
    Map.Recover=75;
    FObservation Seen;
    Seen.Tick=100; Seen.Eye=FVector(0,0,162);
    Seen.Anchor=0; Seen.Visible={1,61,FVector(900,0,162),FVector::ZeroVector};
    FBotBrain Mind;
    Mind.CheckAt=180; Mind.LongAt=340;
    Mind.Dice.Initialize(232);
    const auto Retreat=Mind.Decide(Map,Skill,Body,Seen);
    TestTrue(TEXT("Low health -> healer even under fire"),Mind.Goal==1 && Retreat.Task==ETask::Retreat && Retreat.Move.Y>.9);
    TestFalse(TEXT("Not before reaction"),Retreat.Shoot);
    Seen.Tick=118;
    const auto Fire=Mind.Decide(Map,Skill,Body,Seen);
    TestTrue(TEXT("Shoot while retreating"),Fire.Shoot && Fire.Move.Y>.9);
    const FIntent Cmd=ToInput(Body,Fire,Skill);
    TestTrue(TEXT("Right strafe, ordinary input, original life"),Cmd.Right==1 && Cmd.Forward==0 &&
        Cmd.Seq==17 && Cmd.Life==42 && (Cmd.Keys&Trigger));
    FAction Jump=Fire;
    Jump.Task=ETask::Evade;
    Jump.Travel=ETravel::Jump;
    TestTrue(TEXT("Traversal mapped to jump"),(ToInput(Body,Jump,Skill).Keys&Hop)!=0);
    const auto Pose=FAvatarMotion::Sample(Body,0,1./60);
    FPlayer Twin=Body;
    Twin.Bot=5;
    const auto TwinPose=FAvatarMotion::Sample(Twin,0,1./60);
    const auto CmdAfter=ToInput(Body,Fire,Skill);
    TestTrue(TEXT("Same movement gives same pose for any controller"),Pose.Center==TwinPose.Center && Pose.Swing==TwinPose.Swing);
    TestTrue(TEXT("Local torso axes and ground are shared"), Pose.Side==400 && Pose.Forward==0 &&
        Pose.Contact && Pose.Side==TwinPose.Side && Pose.Vertical==TwinPose.Vertical);
    FRig HumanRig,AgentRig;
    auto Flat=[](FVector V){return FGroundContact{V,FVector::UpVector};};
    FAvatarMotion::Solve(HumanRig,Body,1./60.,96.,.5,0,Beam,FGesture{},false,Flat);
    FAvatarMotion::Solve(AgentRig,Twin,1./60.,96.,.5,0,Beam,FGesture{},false,Flat);
    for(int J=0;J<JointCount;++J)
        TestTrue(TEXT("Identical articulated rig"),HumanRig.Joint[J].Equals(AgentRig.Joint[J],.0001));
    TestTrue(TEXT("Rendering cannot feed back"),Body.HP==28 && Body.Pos==FVector(0,0,96) && Body.Ack==16 &&
        CmdAfter.Yaw==Cmd.Yaw && CmdAfter.Right==Cmd.Right && CmdAfter.Keys==Cmd.Keys);
    Seen.Visible=FSighting{};
    Seen.Tick=119;
    TestFalse(TEXT("Memory of hidden target is not a shot"),Mind.Decide(Map,Skill,Body,Seen).Shoot);
    Seen.Tick=180; Mind.Exit=FVector(-800,0,0);
    auto Escape=Mind.Decide(Map,Skill,Body,Seen);
    TestTrue(TEXT("Stalled -> retreat via alternate heading"),Escape.Task==ETask::Escape && Escape.Move.X<-.9);
    // A public warning overrides both attack and healing. A stalled approach
    // must not keep selecting the same entrance. No actor, ticks or animation.
    FBasin Basin;
    FObservation O;
    O.Water=&Basin; O.Step=3300; O.Phase=int(EWater::Alarm); O.Tick=1200;
    O.Feet=FVector::ZeroVector; O.Emergency=true; O.Visible=Seen.Visible;
    Map.Nodes.SetNum(4); Map.Run=800; Map.Acceleration=3200; Map.Switch=1; Map.Clearance=80;
    Map.Nodes[0].Feet=FVector(100,0,0); Map.Nodes[1].Feet=FVector(250,0,0);
    Map.Nodes[2].Feet=FVector(1300,0,400); Map.Nodes[3].Feet=FVector(1450,0,400);
    Map.Mouth[0]={0,2,.75,.45}; Map.Mouth[1]={1,3,.75,.45};
    for (int I=0;I<2;++I) for (int J=0;J<2;++J)
    {
        Map.Nodes[I].Next[J]=I==J?J+2:J;
        Map.Nodes[I].Remaining[J]=1265+150*FMath::Abs(I-J);
    }
    O.Connect.Add(0); O.Connect.Add(1);
    FBotBrain Test;
    const auto Warning=Test.Decide(Map,Skill,Body,O);
    TestTrue(TEXT("Warning over healing"),Warning.Task==ETask::Evacuate && !Warning.Shoot && Test.Door==0);
    O.Tick+=Map.Recover;
    Test.Decide(Map,Skill,Body,O);
    TestTrue(TEXT("First stall changes approach"),Test.Path[Test.Index].To==1);
    O.Tick+=Map.Recover;
    Test.Decide(Map,Skill,Body,O);
    TestTrue(TEXT("Second stall changes ramp"),Test.Door==1 && Test.Recoveries==2);
    return true;
}
#endif
