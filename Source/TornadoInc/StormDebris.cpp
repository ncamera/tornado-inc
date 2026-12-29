#include "StormDebris.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "PhysicsEngine/BodyInstance.h"
#include "PhysicsEngine/BodySetup.h"
#include "PhysicsEngine/BoxElem.h"
#include "ProceduralMeshComponent.h"

namespace StormFragments
{
    UPhysicalMaterial* Surface(UObject* Owner, bool bMetal)
    {
        auto* Material = NewObject<UPhysicalMaterial>(Owner);
        Material->Friction = bMetal ? .39f : .71f;
        Material->StaticFriction = bMetal ? .54f : .82f;
        Material->Restitution = bMetal ? .17f : .08f;
        Material->SleepLinearVelocityThreshold = 9.f;
        Material->SleepAngularVelocityThreshold = .09f;
        Material->SleepCounterThreshold = 24;
        return Material;
    }
}

UStormDebris::UStormDebris()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UStormDebris::Release(int32 Id, const FTransform& WorldPose, const TArray<FStormShapeBox>& Boxes,
                           const FVector& Velocity, const FVector& Spin)
{
    if (Id < 0 || Id >= BodyCount || Boxes.IsEmpty() || !WorldPose.IsValid()) return;
    FSlot& Slot = Slots[Id];
    if (Slot.Proxy && Slot.Proxy->IsRegistered()) return;
    const bool bMetal = Id < SheetCount;
    if (!Slot.Proxy)
    {
        // The proxy has no render sections. Its private body setup uses simple
        // boxes only, so releasing a strip never cooks its deforming skin.
        auto* Proxy = NewObject<UProceduralMeshComponent>(GetOwner());
        GetOwner()->AddInstanceComponent(Proxy);
        Slot.Proxy = Proxy;
        Proxy->SetCanEverAffectNavigation(false);
        Proxy->SetGenerateOverlapEvents(false);
        Proxy->SetMobility(EComponentMobility::Movable);
        Proxy->SetVisibility(false);
        Proxy->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
        Proxy->SetCollisionObjectType(ECC_PhysicsBody);
        Proxy->SetCollisionResponseToAllChannels(ECR_Ignore);
        Proxy->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
        Proxy->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Block);
        Proxy->bUseComplexAsSimpleCollision = false;
        if (!Steel) Steel = StormFragments::Surface(this, true);
        if (!Timber) Timber = StormFragments::Surface(this, false);
        Proxy->SetPhysMaterialOverride(bMetal ? Steel.Get() : Timber.Get());
        Proxy->SetLinearDamping(bMetal ? .26f : .09f);
        Proxy->SetAngularDamping(bMetal ? .68f : .43f);
        Proxy->SetUseCCD(true);
        Proxy->SetNotifyRigidBodyCollision(true);
        Proxy->OnComponentHit.AddDynamic(this, &UStormDebris::Impact);
        Proxy->GetBodyInstance()->SetMassOverride(bMetal ? 62.f : 390.f);
        Proxy->SetSimulatePhysics(true);
    }

    UProceduralMeshComponent* Body = Slot.Proxy;
    UBodySetup* Setup = Body->GetBodySetup();
    Setup->CollisionTraceFlag = CTF_UseSimpleAsComplex;
    Setup->bNeverNeedsCookedCollisionData = true;
    Setup->AggGeom.BoxElems.Reset(Boxes.Num());
    for (const FStormShapeBox& Box : Boxes)
    {
        FKBoxElem& Shape = Setup->AggGeom.BoxElems.Emplace_GetRef(float(Box.Size.X), float(Box.Size.Y), float(Box.Size.Z));
        Shape.Center = Box.Center;
        Shape.Rotation = Box.Rotation.Rotator();
    }
    Body->SetWorldTransform(WorldPose, false, nullptr, ETeleportType::TeleportPhysics);
    Body->RegisterComponent();
    if (!Body->IsPhysicsStateCreated()) Body->CreatePhysicsState();
    FBodyInstance* Instance = Body->GetBodyInstance();
    if (!Instance || !Instance->IsValidBodyInstance() || !Body->IsSimulatingPhysics())
    {
        ++Counters.InvalidPoses;
        Body->UnregisterComponent();
        return;
    }
    Instance->SetMaxDepenetrationVelocity(220.f);
    Body->SetPhysicsMaxAngularVelocityInRadians(bMetal ? 8.f : 5.f);
    Body->SetPhysicsLinearVelocity(Velocity);
    Body->SetPhysicsAngularVelocityInRadians(Spin);
    Body->WakeRigidBody();
    if (!Counters.Steel && !Counters.Timber) Counters.LowestCenter = float(WorldPose.GetLocation().Z);
    if (bMetal) ++Counters.Steel;
    else ++Counters.Timber;
}

bool UStormDebris::Pose(int32 Id, FTransform& OutWorld) const
{
    if (Id < 0 || Id >= BodyCount) return false;
    const FSlot& Slot = Slots[Id];
    if (!Slot.Proxy || !Slot.Proxy->IsRegistered()) return false;
    OutWorld = Slot.bHeld ? Slot.HeldPose : Slot.Proxy->GetComponentTransform();
    return OutWorld.IsValid();
}

bool UStormDebris::FreezeVerified() const
{
    if (!bSuspended) return false;
    int32 Count = 0;
    for (const FSlot& Slot : Slots)
    {
        if (!Slot.Proxy || !Slot.Proxy->IsRegistered()) continue;
        const FBodyInstance* Instance = Slot.Proxy->GetBodyInstance();
        if (!Slot.bHeld || !Instance || !Instance->IsValidBodyInstance() || !Instance->IsPhysicsDisabled() ||
            !Instance->GetUnrealWorldTransform().Equals(Slot.HeldPose, .001)) return false;
        ++Count;
    }
    return Count > 0 && Count == Counters.Steel + Counters.Timber;
}

void UStormDebris::Drive(const FVector& Ground, float Radius, float Power, bool bFrozen)
{
    const bool bResuming = bSuspended && !bFrozen;
    if (bFrozen) bResumeVerified = false;
    bool bRestored = true;
    int32 RestoredCount = 0;
    bSuspended = bFrozen;
    for (int32 Id = 0; Id < BodyCount; ++Id)
    {
        FSlot& Slot = Slots[Id];
        UProceduralMeshComponent* Body = Slot.Proxy;
        if (!Body || !Body->IsRegistered())
        {
            if (Slot.bHeld) bRestored = false;
            continue;
        }
        if (bFrozen)
        {
            if (!Slot.bHeld)
            {
                Slot.HeldPose = Body->GetComponentTransform();
                Slot.bAwake = Body->RigidBodyIsAwake();
                Slot.Velocity = Body->GetPhysicsLinearVelocity();
                Slot.Spin = Body->GetPhysicsAngularVelocityInRadians();
                Slot.bHeld = true;
                Body->GetBodyInstance()->SetPhysicsDisabled(true);
            }
            continue;
        }
        if (Slot.bHeld)
        {
            Body->GetBodyInstance()->SetPhysicsDisabled(false);
            Body->SetWorldTransform(Slot.HeldPose, false, nullptr, ETeleportType::TeleportPhysics);
            Body->SetPhysicsLinearVelocity(Slot.Velocity);
            Body->SetPhysicsAngularVelocityInRadians(Slot.Spin);
            if (Slot.bAwake) Body->WakeRigidBody();
            else Body->PutRigidBodyToSleep();
            // Capture the actual physics readback before wind or the next solve.
            const FBodyInstance* Instance = Body->GetBodyInstance();
            bRestored &= Instance->IsValidBodyInstance() && !Instance->IsPhysicsDisabled() &&
                Instance->GetUnrealWorldTransform().Equals(Slot.HeldPose, .001) &&
                Instance->GetUnrealWorldVelocity().Equals(Slot.Velocity, .01) &&
                Instance->GetUnrealWorldAngularVelocityInRadians().Equals(Slot.Spin, .001) &&
                Instance->IsInstanceAwake() == Slot.bAwake;
            ++RestoredCount;
            Slot.bHeld = false;
        }

        const FVector P = Body->GetComponentLocation();
        Counters.LowestCenter = FMath::Min(Counters.LowestCenter, float(P.Z));
        if (!Slot.bInvalid && (!Body->GetComponentTransform().IsValid() || P.Z < -50.))
        {
            ++Counters.InvalidPoses;
            Slot.bInvalid = true;
        }
        if (Slot.bInvalid || !Body->RigidBodyIsAwake()) continue;
        const FVector V = Body->GetPhysicsLinearVelocity();
        Counters.MaxSpeed = FMath::Max(Counters.MaxSpeed, float(V.Size()));
        const FVector Offset = Ground - P;
        if (Radius <= 0 || Power <= 0 || Offset.SizeSquared2D() >= FMath::Square(double(Radius))) continue;

        // The circulation follows the same handedness and edge profile as
        // prop motion and roof pressure. Shelter the final approach to rest.
        const double Flow = Power * (1. - Offset.SizeSquared2D() / FMath::Square(double(Radius)));
        const double Exposure = FMath::SmoothStep(55., 425., P.Z);
        if (Exposure * Flow < .01) continue;
        const FVector In = Offset.GetSafeNormal2D();
        const FVector Around(In.Y, -In.X, 0);
        const FVector Wind = (In * 720. + Around * 1780. + FVector(0, 0, 920.)) * Flow;
        const bool bMetal = Id < SheetCount;
        const FVector Acceleration = ((Wind - V) * (Flow * Exposure * (bMetal ? 1.24 : .33)))
            .GetClampedToMaxSize(bMetal ? 1450. : 520.);
        const double Arm = (Id % 2 ? 1. : -1.) * (bMetal ? 72. : 114.);
        const FVector At = Body->GetCenterOfMass() + Body->GetRightVector() * Arm;
        Body->AddForceAtLocation(Acceleration * Body->GetMass(), At);
        ++Counters.WindSamples;
    }
    if (bResuming) bResumeVerified = bRestored && RestoredCount > 0;
}

void UStormDebris::Impact(UPrimitiveComponent* HitComponent, AActor* OtherActor,
                          UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit)
{
    if (bSuspended || !OtherComponent || !HitComponent || !HitComponent->IsRegistered()) return;
    // Track shop contact separately from audible events, even during their cooldown.
    if (OtherComponent->ComponentHasTag(TEXT("StormShop"))) ++Counters.ShopHits;
    // Impulse divided by mass gives the normal velocity change in cm/s.
    // Ignore resting contacts and keep no more than one pulse per body per 100 ms.
    const float Speed = float(NormalImpulse.Size()) / FMath::Max(1.f, HitComponent->GetMass());
    if (Speed < 85.f || !FMath::IsFinite(Speed)) return;
    const double Now = GetWorld()->GetTimeSeconds();
    for (int32 Id = 0; Id < BodyCount; ++Id)
    {
        FSlot& Slot = Slots[Id];
        if (Slot.Proxy != HitComponent) continue;
        if (Now - Slot.LastImpact < .1) return;
        Slot.LastImpact = Now;
        const bool bMetal = Id < SheetCount;
        if (bMetal) ++Counters.MetalHits;
        else ++Counters.WoodHits;
        if (OtherComponent->ComponentHasTag(TEXT("StormFloor"))) ++Counters.FloorHits;
        if (OtherComponent->ComponentHasTag(TEXT("StormWall"))) ++Counters.WallHits;
        if (Pending.Num() < BodyCount)
            Pending.Add({bMetal ? EStormCue::MetalImpact : EStormCue::WoodImpact,
                         Hit.ImpactPoint, FMath::Min(1.f, Speed / 1200.f)});
        return;
    }
}

void UStormDebris::Drain(TArray<FStormEvent>& Out)
{
    Out.Append(Pending);
    Pending.Reset();
}

void UStormDebris::ResetBodies()
{
    for (FSlot& Slot : Slots)
    {
        UProceduralMeshComponent* Body = Slot.Proxy;
        if (Body && Body->IsRegistered()) Body->UnregisterComponent();
        Slot = FSlot{};
        Slot.Proxy = Body;
    }
    Pending.Reset();
    Counters = {};
    bSuspended = false;
    bResumeVerified = false;
}

FStormDebrisStats UStormDebris::Stats() const
{
    FStormDebrisStats Result = Counters;
    for (const FSlot& Slot : Slots)
        if (Slot.Proxy && Slot.Proxy->IsRegistered() && !Slot.bHeld && Slot.Proxy->RigidBodyIsAwake())
            ++Result.Awake;
    return Result;
}
