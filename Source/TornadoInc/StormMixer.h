#pragma once

#include "StormEvent.h"

// All state belongs to the game thread. Only rendered stereo PCM crosses into UE audio.
class FStormMixer
{
public:
    static constexpr int32 SampleRate = 24000;
    void Reset();
    void Push(const FStormEvent& Event);
    void Render(int16* Interleaved, int32 Frames, const FVector& Ground, float Yaw,
                float Shape, float Zoom, float WindGain, float DamageGain, float RewardGain);
    int32 ActiveVoices() const;

private:
    struct FVoice
    {
        FStormEvent Event{};
        int32 Age = 0;
        int32 Duration = 0;
        float Bass = 0.f;
        float Mid = 0.f;
        float Left = 0.f;
        float Right = 0.f;
        float Pitch = 1.f;
        uint32 Seed = 0;

        bool Active() const { return Age < Duration; }
        float Next();
    };

    FVoice Voices[12];
    uint32 Seed = 13077;
    uint32 WindSeed = 77013;
    float Rumble = 0.f;
    float Sub = 0.f;
    float Rush = 0.f;
    float Side = 0.f;
    float Gust = 0.f;
    float Whistle = 0.f;
    float WindLevel = 0.f;
};
