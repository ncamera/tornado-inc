#include "StormController.h"
#include "StormHUD.h"
#include "StormStreet.h"
#include "StormVortex.h"
#include "Camera/CameraTypes.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
    constexpr float Reach = 850.f;
    constexpr float Duration = 90.f;
    constexpr int32 SampleRate = 24000;
}

AStormGameMode::AStormGameMode()
{
    PlayerControllerClass = AStormController::StaticClass();
    HUDClass = AStormHUD::StaticClass();
    DefaultPawnClass = nullptr;
    SpectatorClass = nullptr;
}

AStormController::AStormController()
{
    bAutoManageActiveCameraTarget = false;
}

void AStormController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController()) return;
    Street = GetWorld()->SpawnActor<AStormStreet>();
    Vortex = GetWorld()->SpawnActor<AStormVortex>();
    TargetCount = Street->GetTargetCount();
    SetInputMode(FInputModeGameOnly());
    SetViewTarget(this);
    FrameStorm(0.f);
    GConfig->GetBool(TEXT("WindTest"), TEXT("Muted"), bMuted, GGameUserSettingsIni);
    FString TestDirectory;
    bChecking = FParse::Param(FCommandLine::Get(), TEXT("StormCheck")) &&
        FParse::Value(FCommandLine::Get(), TEXT("UserDir="), TestDirectory) && !TestDirectory.IsEmpty();
    UE_LOG(LogTemp, Display, TEXT("WindTest ready, %d targets, save directory %s"), TargetCount, *FPaths::ProjectSavedDir());
}

void AStormController::StartRun()
{
    Street->ResetStreet();
    bReady = bSuspended = bFinished = false;
    TimeLeft = Duration;
    Score = Broken = Chain = 0;
    LastHitAge = ImpactAge = 10.f;
    Ground = FVector(-6200, 0, 0);
    Velocity = FVector::ZeroVector;
    Orbit = Zoom = ZoomGoal = AnimationTime = 0.f;
    WindKph = 185.f;
}

void AStormController::PlayerTick(float DeltaSeconds)
{
    if (bChecking) QueueCheckInput();
    Super::PlayerTick(DeltaSeconds);
    if (!Street || !Vortex) return;
    if (bChecking)
    {
        RunChecks();
        UpdateAudio();
        return;
    }
    ReadControls(DeltaSeconds);
    FrameStorm(DeltaSeconds);
    UpdateAudio();
}

void AStormController::ReadControls(float Dt)
{
    if (WasInputKeyJustPressed(EKeys::M)) ToggleMute();
    if (bReady || bFinished || bSuspended)
    {
        if (WasInputKeyJustPressed(EKeys::Q))
        {
            UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
            return;
        }
        if (bReady ? (WasInputKeyJustPressed(EKeys::Enter) || WasInputKeyJustPressed(EKeys::SpaceBar))
                   : WasInputKeyJustPressed(EKeys::R))
        {
            StartRun();
            return;
        }
    }
    if (bReady || bFinished) return;
    if (WasInputKeyJustPressed(EKeys::Escape))
    {
        bSuspended = !bSuspended;
        return;
    }
    if (bSuspended) return;

    if (IsInputKeyDown(EKeys::RightMouseButton))
    {
        float X, Y;
        GetInputMouseDelta(X, Y);
        Orbit = FRotator::NormalizeAxis(Orbit + X * 0.24f);
    }
    auto Held = [this](FKey A, FKey B) { return IsInputKeyDown(A) || IsInputKeyDown(B); };
    const float Scroll = GetInputAnalogKeyState(EKeys::MouseWheelAxis);
    ZoomGoal = FMath::Clamp(ZoomGoal - Scroll * 0.12f +
        Dt * (Held(EKeys::Hyphen, EKeys::Subtract) - Held(EKeys::Equals, EKeys::Add)), 0.f, 1.f);
    const FVector2D Move(Held(EKeys::W, EKeys::Up) - Held(EKeys::S, EKeys::Down),
                         Held(EKeys::D, EKeys::Right) - Held(EKeys::A, EKeys::Left));
    Simulate(Dt, Move);
}

void AStormController::Simulate(float Dt, const FVector2D& Move)
{
    if (bReady || bSuspended || bFinished) return;
    const FVector Desired = FRotator(0, Orbit, 0).RotateVector(FVector(Move.GetSafeNormal(), 0)) * 1500.;
    // Short steps prevent skipping narrow targets during a frame hitch.
    float Remaining = FMath::Min(TimeLeft, Dt);
    while (Remaining > 0.f)
    {
        const float Step = FMath::Min(Remaining, 1.f / 90.f);
        Velocity += (Desired - Velocity) * (1.f - FMath::Exp(-7.f * Step));
        Ground += Velocity * Step;
        Ground.X = FMath::Clamp(Ground.X, -8500., 8500.);
        Ground.Y = FMath::Clamp(Ground.Y, -6200., 6200.);
        Street->Step(Step, Ground, Reach, 1.f);
        LastHitAge += Step;
        if (LastHitAge > 2.2f) Chain = 0;
        const int32 Hits = Street->GetBrokenCount();
        if (Hits > Broken)
        {
            Chain += Hits - Broken;
            Broken = Hits;
            Score = Broken * 100;
            LastHitAge = ImpactAge = 0.f;
        }
        Remaining -= Step;
    }
    WindKph = 185.f + float(Velocity.Size()) * .022f + 9.f * FMath::Sin(AnimationTime * 2.f);
    TimeLeft = FMath::Max(0.f, TimeLeft - Dt);
    bFinished = TimeLeft == 0.f;
}

void AStormController::FrameStorm(float Dt)
{
    if (!bSuspended && !bFinished)
    {
        AnimationTime += Dt;
        Zoom = FMath::Lerp(Zoom, ZoomGoal, 1.f - FMath::Exp(-7.f * Dt));
    }
    const FRotator Heading(0, Orbit, 0);
    const double Distance = FMath::Lerp(2450., 12000., Zoom);
    const double Tilt = FMath::Lerp(24., 65., Zoom);
    const double Angle = FMath::DegreesToRadians(Tilt);
    const double Offset = FMath::Lerp(0.21, 0.07, Zoom);
    Eye = Ground + Heading.RotateVector(FVector(-FMath::Cos(Angle), Offset, FMath::Sin(Angle)) * Distance);
    ViewAngles = FRotator(-Tilt + FMath::Lerp(9., 3., Zoom), Orbit, 0);
    Street->UpdateOcclusion(Eye, Ground);
    Vortex->Animate(Ground, Reach, 1.f, AnimationTime, Eye);
}

void AStormController::CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult)
{
    OutResult.Location = Eye;
    OutResult.Rotation = ViewAngles;
    OutResult.FOV = 85.f;
    OutResult.bConstrainAspectRatio = false;
}

void AStormController::ToggleMute()
{
    bMuted = !bMuted;
    GConfig->SetBool(TEXT("WindTest"), TEXT("Muted"), bMuted, GGameUserSettingsIni);
    GConfig->Flush(false, GGameUserSettingsIni);
}

void AStormController::UpdateAudio()
{
    if (!Sound)
    {
        Sound = NewObject<USoundWaveProcedural>(this);
        Sound->SetSampleRate(SampleRate);
        Sound->NumChannels = 1;
        Sound->Duration = INDEFINITELY_LOOPING_DURATION;
        Speaker = UGameplayStatics::CreateSound2D(this, Sound, 1.f, 1.f, 0.f, nullptr, false, false);
    }
    if (!Speaker) return;
    Speaker->SetVolumeMultiplier(bMuted || bSuspended ? 0.f : (bReady || bFinished ? 0.28f : 1.f));
    // Mix filtered wind and a short crack with a decaying low impact on each break.
    for (int32 Buffer = 0; Buffer < 4 && Sound->GetAvailableAudioByteCount() < 4096; ++Buffer)
    {
        int16 Samples[512];
        for (int16& Sample : Samples)
        {
            const float N = Noise.FRandRange(-1.f, 1.f);
            Low += .018f * (N - Low);
            Mid += .13f * (N - Mid);
            Air += .002f * (Mid - Air);
            const float Gust = (Low - Air) * 1.16f + Mid * .085f;
            const float Hit = ImpactAge < .6f ?
                N * FMath::Exp(-42.f * ImpactAge) * .38f +
                FMath::Sin(ImpactAge * (530.f - 270.f * ImpactAge)) * FMath::Exp(-10.f * ImpactAge) * .46f : 0.f;
            Sample = int16(FMath::Clamp(Hit + Gust * (.76f - Zoom * .3f), -1.f, 1.f) * 29000.f);
            ImpactAge += 1.f / SampleRate;
        }
        Sound->QueueAudio(reinterpret_cast<const uint8*>(Samples), sizeof(Samples));
    }
    if (!Speaker->IsPlaying()) Speaker->Play();
}
