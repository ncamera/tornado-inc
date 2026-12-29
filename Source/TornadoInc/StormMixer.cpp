#include "StormMixer.h"

namespace StormAudio
{
    // Independent streams prevent an impact from changing the next gust.
    float Noise(uint32& State)
    {
        State ^= State << 13;
        State ^= State >> 17;
        State ^= State << 5;
        return float(State >> 8) * (1.f / 8388608.f) - 1.f;
    }

    bool Impact(EStormCue Cue)
    {
        return Cue == EStormCue::MetalImpact || Cue == EStormCue::WoodImpact;
    }

    int32 Priority(EStormCue Cue)
    {
        if (Cue == EStormCue::Reward || Cue == EStormCue::Breaker || Cue == EStormCue::Energize || Cue == EStormCue::Latch) return 5;
        if (Cue == EStormCue::Support || Cue == EStormCue::Frame) return 4;
        if (Cue == EStormCue::Roof) return 3;
        if (Cue == EStormCue::Fastener) return 2;
        return Cue == EStormCue::Prop ? 1 : 0;
    }

    float Lifetime(EStormCue Cue)
    {
        switch (Cue)
        {
            case EStormCue::Fastener: return .19f;
            case EStormCue::Strain: return .16f;
            case EStormCue::Roof: return .83f;
            case EStormCue::Frame: return 1.05f;
            case EStormCue::Support: return 1.38f;
            case EStormCue::MetalImpact: return .65f;
            case EStormCue::WoodImpact: return .32f;
            case EStormCue::Prop: return .39f;
            case EStormCue::Breaker: return .63f;
            case EStormCue::Energize: return .92f;
            case EStormCue::Latch: return .72f;
            case EStormCue::Reward: return .36f;
            default: return 0.f;
        }
    }

    // A burst starts exactly at its contact and decays independently of frame rate.
    float Burst(float T, float Start, float Decay)
    {
        return T < Start ? 0.f : FMath::Exp(-(T - Start) * Decay);
    }

    int16 Encode(float Value)
    {
        // Soft knee for several simultaneous collapses. Leave a little converter headroom.
        return int16(31000.f * Value / FMath::Sqrt(1.f + Value * Value));
    }
}

void FStormMixer::Reset()
{
    *this = FStormMixer{};
}

int32 FStormMixer::ActiveVoices() const
{
    int32 Count = 0;
    for (const FVoice& Voice : Voices) Count += Voice.Active();
    return Count;
}

void FStormMixer::Push(const FStormEvent& Event)
{
    using namespace StormAudio;
    if (Event.Cue >= EStormCue::Count || Event.Strength <= 0.f) return;
    FVoice* Slot = nullptr;
    float Lowest = float(Priority(Event.Cue)) + 1.f;
    for (FVoice& Voice : Voices)
    {
        if (!Voice.Active())
        {
            Slot = &Voice;
            Lowest = -1.f;
            continue;
        }
        if (Impact(Event.Cue) && Voice.Event.Cue == Event.Cue && Voice.Age < SampleRate * 7 / 100 &&
            FVector::DistSquared(Event.Location, Voice.Event.Location) < 700. * 700.)
        {
            Voice.Event.Strength = FMath::Max(Voice.Event.Strength, Event.Strength);
            return;
        }
        // Within a priority class, steal the voice closest to its natural end.
        const float Rank = Priority(Voice.Event.Cue) + .99f * (1.f - float(Voice.Age) / Voice.Duration);
        if (Rank < Lowest)
        {
            Lowest = Rank;
            Slot = &Voice;
        }
    }
    if (!Slot) return;
    *Slot = FVoice{};
    Slot->Event = Event;
    Slot->Duration = FMath::RoundToInt(Lifetime(Event.Cue) * SampleRate);
    Slot->Pitch = 1.f + .075f * Noise(Seed);
    // Scramble adjacent generator states so paired breaks are not one sample apart.
    Slot->Seed = Seed * 2654435761u;
}

float FStormMixer::FVoice::Next()
{
    using namespace StormAudio;
    const float T = float(Age++) / SampleRate;
    const float A = T * UE_TWO_PI * Pitch;
    const float N = Noise(Seed);
    Bass += .044f * (N - Bass);
    Mid += .38f * (N - Mid);
    const float Edge = N - Mid;
    float Output = 0.f;
    switch (Event.Cue)
    {
        case EStormCue::Fastener:
        {
            // A spring clip slips against its washer. More tension shortens
            // the rebound interval and brings out a third, brighter contact.
            const float Load = FMath::Clamp((Event.Strength - .45f) / .55f, 0.f, 1.f);
            const float Gap = .068f - .043f * Load;
            const float Slip = Burst(T, 0.f, 94.f) + (.52f + .33f * Load) * Burst(T, Gap, 118.f)
                             + .72f * Load * Burst(T, Gap * 1.68f, 151.f);
            const float Washer = .23f * FMath::Sin(A * (1093.f + 185.f * Load))
                               + .11f * FMath::Sin(A * (3119.f + 313.f * Load));
            const float Flex = FMath::Sin(A * (406.f + 120.f * Load - 338.f * T) + .38f * Mid);
            Output = Slip * (.43f * Edge + Washer)
                   + (.18f * Flex + .16f * Mid) * FMath::Exp(-24.f * T);
            break;
        }
        case EStormCue::Strain:
        {
            const float Bolts = Burst(T, 0.f, 105.f) + .71f * Burst(T, .024f, 90.f)
                              + .44f * Burst(T, .067f, 73.f);
            Output = Bolts * (.34f * Edge + .19f * FMath::Sin(1470.f * A) + .14f * FMath::Sin(2280.f * A));
            break;
        }
        case EStormCue::Roof:
        {
            // A zipper of torn fasteners rides on a bending sheet resonance.
            const float Rip = FMath::Sin(A * (27.f - 13.f * T) + 1.9f * FMath::Sin(9.f * A));
            const float Flex = FMath::Sin(A * (385.f - 177.f * T) + Mid * .32f);
            Output = (.62f * Mid + .155f * Flex + Edge * (.08f + .48f * Rip * Rip))
                   * FMath::Exp(-3.9f * T) + .31f * N * Burst(T, .184f, 28.f);
            break;
        }
        case EStormCue::Frame:
        {
            const float Split = Burst(T, 0.f, 43.f) + .85f * Burst(T, .041f, 73.f)
                              + .67f * Burst(T, .127f, 41.f) + .47f * Burst(T, .238f, 52.f);
            Output = (.55f * N + .29f * FMath::Sin(A * 273.f)) * Split
                   + (1.37f * Bass + .29f * FMath::Sin(A * (85.f - 22.f * T))) * Burst(T, .104f, 5.f);
            break;
        }
        case EStormCue::Support:
        {
            const float Gravel = .34f + .66f * FMath::Abs(FMath::Sin(19.f * A + 2.f * FMath::Sin(A * 4.f)));
            Output = (.66f * Mid * Gravel + 1.6f * Bass) * FMath::Exp(-3.5f * T)
                   + .41f * FMath::Sin(A * (71.f - 13.f * T)) * FMath::Exp(-4.4f * T)
                   + .27f * N * Burst(T, .081f, 20.f);
            break;
        }
        case EStormCue::MetalImpact:
            Output = .49f * N * FMath::Exp(-47.f * T) + (.17f * FMath::Sin(537.f * A)
                + .078f * FMath::Sin(1361.f * A) + .046f * FMath::Sin(2218.f * A)) * FMath::Exp(-9.f * T);
            break;
        case EStormCue::WoodImpact:
            Output = (.76f * Mid + .29f * FMath::Sin(182.f * A))
                   * (FMath::Exp(-25.f * T) + .29f * Burst(T, .064f, 39.f));
            break;
        case EStormCue::Prop:
            Output = .52f * N * FMath::Exp(-39.f * T)
                   + .32f * FMath::Sin(A * (155.f - 120.f * T)) * FMath::Exp(-14.f * T);
            break;
        case EStormCue::Breaker:
            Output = (.56f * Edge + .46f * Mid) * (Burst(T, 0.f, 46.f) + .63f * Burst(T, .055f, 70.f))
                   + (.38f * FMath::Sin(A * (120.f - 66.f * T)) + .53f * Bass) * Burst(T, .015f, 6.7f);
            break;
        case EStormCue::Energize:
            Output = .35f * N * Burst(T, 0.f, 63.f) + .17f * N * Burst(T, .10f, 74.f)
                   + (.27f * FMath::Sin(A * 120.f + Mid * .35f) + .14f * FMath::Sin(A * 240.f)) *
                      FMath::SmoothStep(0.f, .22f, T) * Burst(T, .11f, 4.8f);
            break;
        case EStormCue::Latch:
            Output = (.47f * Mid + .14f * FMath::Sin(385.f * A)) *
                (Burst(T, 0.f, 35.f) + Burst(T, .12f, 39.f) + Burst(T, .24f, 39.f))
                + (1.1f * Bass + .25f * FMath::Sin(94.f * A)) * Burst(T, .34f, 12.f);
            break;
        case EStormCue::Reward:
        {
            // A single accelerating sweep. Higher chains raise the sweep's starting frequency.
            const float Start = 410.f + 97.f * FMath::Clamp(Event.Chain, 1, 3);
            const float Phase = UE_TWO_PI * T * (Start + 812.f * T);
            Output = (.24f * FMath::Sin(Phase) + .049f * FMath::Sin(Phase * 2.07f))
                   * FMath::Exp(-9.f * T) * FMath::Min(1.f, T * 94.f);
            break;
        }
        case EStormCue::Count: break;
    }
    return Output * FMath::Min(1.f, (Duration - Age) / 192.f);
}

void FStormMixer::Render(int16* Interleaved, int32 Frames, const FVector& Ground, float Yaw,
                         float Shape, float Zoom, float WindGain, float DamageGain, float RewardGain)
{
    using namespace StormAudio;
    const FVector Right = FRotator(0., Yaw, 0.).RotateVector(FVector::RightVector);
    struct FTarget { FVoice* Voice; float Left, Right; };
    FTarget Targets[UE_ARRAY_COUNT(Voices)];
    int32 Count = 0;
    for (FVoice& Voice : Voices)
    {
        if (!Voice.Active()) continue;
        const bool bReward = Voice.Event.Cue == EStormCue::Reward;
        const FVector Offset = Voice.Event.Location - Ground;
        const float Distance = float(Offset.Size2D());
        const float Pan = bReward ? 0.f : .91f * float(Offset | Right) / FMath::Max(180.f, Distance);
        const float Range = bReward ? 1.f : 1.f / FMath::Sqrt(1.f + FMath::Square(Distance / 3250.f));
        const float Level = Range * FMath::Clamp(Voice.Event.Strength, 0.f, 1.f);
        Targets[Count++] = {&Voice, Level * FMath::Sqrt(.5f - .5f * Pan), Level * FMath::Sqrt(.5f + .5f * Pan)};
    }

    for (int32 I = 0; I < Frames; ++I)
    {
        const float N = Noise(WindSeed);
        Rumble += .036f * (N - Rumble);
        Sub += .009f * (Rumble - Sub);
        Rush += .205f * (N - Rush);
        Side += .093f * (Noise(WindSeed) - Side);
        Gust += .00036f * (N - Gust);
        Whistle += UE_TWO_PI / SampleRate * (252.f - Shape * 118.f + 560.f * Gust);
        if (Whistle > UE_TWO_PI) Whistle -= UE_TWO_PI;
        const float Air = .98f * (Rumble - Sub) + .084f * Rush + .021f * FMath::Sin(Whistle);
        const float Swell = FMath::Clamp(.82f + 12.f * Gust, .46f, 1.24f);
        WindLevel += .005f * ((1.f - .29f * Zoom) * Swell - WindLevel);
        float L = (Air - .18f * Side) * WindLevel * WindGain;
        float R = (Air + .18f * Side) * WindLevel * WindGain;
        for (int32 J = 0; J < Count; ++J)
        {
            const FTarget& Target = Targets[J];
            FVoice& Voice = *Target.Voice;
            if (!Voice.Active()) continue;
            Voice.Left += .032f * (Target.Left - Voice.Left);
            Voice.Right += .032f * (Target.Right - Voice.Right);
            const float Sample = Voice.Next() * (Voice.Event.Cue == EStormCue::Reward ? RewardGain : DamageGain);
            L += Sample * Voice.Left;
            R += Sample * Voice.Right;
        }
        *Interleaved++ = Encode(L);
        *Interleaved++ = Encode(R);
    }
}
