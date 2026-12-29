#include "StormController.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Sound/SoundWaveProcedural.h"

namespace StormFeedback
{
    constexpr const TCHAR* Section = TEXT("StormComfort");

    int32 Priority(EStormCue Cue)
    {
        switch (Cue)
        {
        case EStormCue::Breaker:
        case EStormCue::Energize:
        case EStormCue::Latch: return 5;
        case EStormCue::Frame:
        case EStormCue::Support: return 4;
        case EStormCue::Roof: return 3;
        case EStormCue::Fastener:
        case EStormCue::Strain: return 2;
        default: return 1;
        }
    }

    const TCHAR* Description(EStormCue Cue)
    {
        switch (Cue)
        {
        case EStormCue::Fastener: return TEXT("ROOF CLIPS FLEXING");
        case EStormCue::Strain: return TEXT("FASTENERS STRAINING");
        case EStormCue::Roof: return TEXT("STEEL ROOF TEARING");
        case EStormCue::Frame: return TEXT("FRAME COLLAPSE");
        case EStormCue::Breaker: return TEXT("BREAKER TRIPPED");
        case EStormCue::Energize: return TEXT("RESERVE ONLINE");
        case EStormCue::Latch: return TEXT("SHUTTERS LOCKED");
        case EStormCue::Support: return TEXT("SUPPORT BROKEN");
        case EStormCue::MetalImpact: return TEXT("METAL IMPACT");
        case EStormCue::WoodImpact: return TEXT("TIMBER IMPACT");
        default: return TEXT("TARGET BROKEN");
        }
    }
}

void AStormController::LoadComfort()
{
    using namespace StormFeedback;
    GConfig->GetBool(Section, TEXT("ReducedMotion"), bReducedMotion, GGameUserSettingsIni);
    GConfig->GetBool(Section, TEXT("Captions"), bCaptions, GGameUserSettingsIni);
    GConfig->GetBool(Section, TEXT("HighContrast"), bHighContrast, GGameUserSettingsIni);
    GConfig->GetBool(Section, TEXT("LargeHUD"), bLargeHUD, GGameUserSettingsIni);
    auto Level = [](const TCHAR* Key, int32& Value)
    {
        GConfig->GetInt(Section, Key, Value, GGameUserSettingsIni);
        Value = FMath::Clamp(Value, 0, 10);
    };
    Level(TEXT("Wind"), WindLevel);
    Level(TEXT("Damage"), DamageLevel);
    Level(TEXT("Reward"), RewardLevel);
}

void AStormController::ReadComfort()
{
    using namespace StormFeedback;
    if (WasInputKeyJustPressed(EKeys::Escape) || WasInputKeyJustPressed(EKeys::C))
    {
        bComfortOpen = false;
        return;
    }
    if (WasInputKeyJustPressed(EKeys::Up)) ComfortRow = (ComfortRow + 6) % 7;
    if (WasInputKeyJustPressed(EKeys::Down)) ComfortRow = (ComfortRow + 1) % 7;
    const bool bCycle = WasInputKeyJustPressed(EKeys::Enter);
    const bool bPrevious = WasInputKeyJustPressed(EKeys::Left);
    if (!bPrevious && !bCycle && !WasInputKeyJustPressed(EKeys::Right)) return;
    bool* Toggles[] = {&bReducedMotion, &bCaptions, &bHighContrast, &bLargeHUD};
    const TCHAR* Keys[] = {TEXT("ReducedMotion"), TEXT("Captions"), TEXT("HighContrast"), TEXT("LargeHUD"),
                            TEXT("Wind"), TEXT("Damage"), TEXT("Reward")};
    if (ComfortRow < 4)
    {
        bool& Option = *Toggles[ComfortRow];
        Option = !Option;
        GConfig->SetBool(Section, Keys[ComfortRow], Option, GGameUserSettingsIni);
    }
    else
    {
        int32* Levels[] = {&WindLevel, &DamageLevel, &RewardLevel};
        int32& Value = *Levels[ComfortRow - 4];
        Value = bCycle ? (Value + 1) % 11 : FMath::Clamp(Value + (bPrevious ? -1 : 1), 0, 10);
        GConfig->SetInt(Section, Keys[ComfortRow], Value, GGameUserSettingsIni);
    }
    GConfig->Flush(false, GGameUserSettingsIni);
}

void AStormController::TickFeedback(float Step)
{
    if (CaptionLeft > 0.f && (CaptionLeft -= Step) <= 0.f) CaptionLine.Reset();
    if (RewardLeft > 0.f && (RewardLeft -= Step) <= 0.f) RewardLine.Reset();
}

void AStormController::Announce(const FStormEvent& Event)
{
    if (Event.Cue >= EStormCue::Count) return;
    if (bChecking) ++CueCounts[int32(Event.Cue)];
    if (!bMuted && Speaker) Mixer.Push(Event);
    if (Event.Cue == EStormCue::Reward)
    {
        if (RewardLeft < 1.78f) RewardTotal = RewardCount = 0;
        RewardLeft = 2.f;
        ++RewardCount;
        RewardTotal += Event.Points;
        RewardLine = FString::Printf(TEXT("%d DOWN  /  +%d PTS  /  x%d"), RewardCount, RewardTotal, Event.Chain);
        return;
    }
    const int32 Rank = StormFeedback::Priority(Event.Cue);
    if (CaptionLeft > .4f && CaptionPriority > Rank) return;
    // A simultaneous warning from the shop opposite must not erase the specific clip cue.
    if (CaptionLeft > 1.4f && LastCue == EStormCue::Fastener && Event.Cue == EStormCue::Strain) return;
    const FVector Relative = FRotator(0, Orbit, 0).UnrotateVector(Event.Location - Ground);
    const TCHAR* Side = Relative.Size2D() < 160. ? TEXT("NEAR") :
        FMath::Abs(Relative.Y) > FMath::Abs(Relative.X) * .6 ?
        (Relative.Y > 0 ? TEXT("RIGHT") : TEXT("LEFT")) : (Relative.X > 0 ? TEXT("AHEAD") : TEXT("BEHIND"));
    const bool bGroup = CaptionLeft > 1.67f && Event.Cue == LastCue && Rank > 2;
    LastCue = Event.Cue;
    CaptionPriority = Rank;
    CaptionLeft = 1.85f;
    if (!bGroup) CaptionSide = Side;
    else if (CaptionSide != Side)
    {
        const bool bBoth = (CaptionSide == TEXT("RIGHT") && FCString::Strcmp(Side, TEXT("LEFT")) == 0) ||
            (CaptionSide == TEXT("LEFT") && FCString::Strcmp(Side, TEXT("RIGHT")) == 0);
        CaptionSide = bBoth ? TEXT("LEFT + RIGHT") : TEXT("AROUND");
    }
    CaptionLine = FString::Printf(TEXT("%s  /  %s"), *CaptionSide, StormFeedback::Description(Event.Cue));
}

void AStormController::ClearAudio()
{
    Mixer.Reset();
    if (Speaker)
    {
        Speaker->Stop();
        Speaker = nullptr;
    }
    Sound = nullptr;
}

void AStormController::UpdateAudio()
{
    if (bMuted || FParse::Param(FCommandLine::Get(), TEXT("NoSound"))) return;
    if (!Sound)
    {
        // Hidden QA has no focused window. Only the disposable test profile
        // should render the device mix in the background.
        if (bAudioCheck) FApp::SetUnfocusedVolumeMultiplier(1.f);
        Sound = NewObject<USoundWaveProcedural>(this);
        Sound->SetSampleRate(FStormMixer::SampleRate);
        Sound->NumChannels = 2;
        Sound->Duration = INDEFINITELY_LOOPING_DURATION;
        Sound->VirtualizationMode = EVirtualizationMode::PlayWhenSilent;
        Speaker = UGameplayStatics::CreateSound2D(this, Sound, 1.f, 1.f, 0.f, nullptr, false, true);
    }
    if (!Speaker) return;
    if (bSuspended)
    {
        if (!Speaker->bIsPaused) Speaker->SetPaused(true);
        return;
    }
    if (Speaker->bIsPaused) Speaker->SetPaused(false);
    Speaker->SetVolumeMultiplier(bReady || bFinished ? .28f : 1.f);
    // 1,280 stereo frames give about 53 ms of lookahead at 24 kHz.
    constexpr int32 FramesPerBlock = 256;
    for (int32 I = 0; I < 5 && Sound->GetAvailableAudioByteCount() < 5120; ++I)
    {
        int16 PCM[FramesPerBlock * 2];
        Mixer.Render(PCM, FramesPerBlock, Ground, Orbit, Shape, Zoom,
            WindLevel * .1f, DamageLevel * .1f, RewardLevel * .1f);
        if (bAudioCheck && AudioElapsed > 0.f && RecordedMix.Num() < 5 * 4 * FStormMixer::SampleRate)
            RecordedMix.Append(reinterpret_cast<const uint8*>(PCM), sizeof(PCM));
        // Attenuate samples instead of the voice to avoid the engine culling it.
        if (bChecking) for (int16& Sample : PCM) Sample /= 8192;
        Sound->QueueAudio(reinterpret_cast<const uint8*>(PCM), sizeof(PCM));
        if (bChecking) AudioFramesQueued += FramesPerBlock;
    }
    if (!Speaker->IsPlaying()) Speaker->Play();
}
