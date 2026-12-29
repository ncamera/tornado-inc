#include "StormMaterialsCommandlet.h"

#if WITH_EDITOR
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/Texture.h"
#include "MaterialEditingLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionCameraVectorWS.h"
#include "Materials/MaterialExpressionConstant.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionDepthFade.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionTextureSampleParameter2D.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Materials/MaterialExpressionWorldPosition.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

namespace StormSurfaces
{
    // Sample a continuous seeded field. Average away features smaller than a pixel at aerial zoom.
    constexpr const TCHAR* Noise = TEXT(R"(
#ifndef TORNADO_SURFACE_FIELD
#define TORNADO_SURFACE_FIELD
float StormField(float2 p)
{
    float2 cell = floor(p);
    float2 t = frac(p);
    t = t * t * (3.0 - 2.0 * t);
    uint4 x = uint(int(cell.x)) + uint4(0, 1, 0, 1);
    uint4 y = uint(int(cell.y)) + uint4(0, 0, 1, 1);
    uint4 h = (x * 284803573u) ^ (y * 623139851u + 2917u);
    h = (h ^ (h >> 15)) * 1234662391u;
    float4 n = float4(h >> 8) / 16777216.0;
    float2 pair = lerp(n.xz, n.yw, t.x);
    float2 footprint = fwidth(p);
    return lerp(lerp(pair.x, pair.y, t.y), 0.5,
                smoothstep(0.42, 1.35, max(footprint.x, footprint.y)));
}
#endif
)");

    // World XY in centimeters keeps puddles continuous across intersecting roads and paint.
    constexpr const TCHAR* Asphalt = TEXT(R"(
float2 p = StormCoord.xy;
float low = StormField(p / float2(430.0, 260.0));
float mid = StormField(p / 119.0 + 12.0);
float chip = StormField(p / 15.0);
float grit = StormField(p / 3.5 + 46.0);
// Long shallow wheel ruts collect water along the travel direction. Average
// the wet/dry boundary over a pixel at altitude, retaining visible markings.
float dy = abs(p.y - clamp(round(p.y / 4210.0), -1.0, 1.0) * 4210.0);
float dx = abs(p.x - clamp(round(p.x / 7350.0), -1.0, 1.0) * 7350.0);
float lane = dy < 805.0 ? dy : dx;
float2 road = dy < 805.0 ? p : p.yx;
float wear = StormField(road / float2(390.0, 21.0));
float track = abs(frac((lane + 16.0 * (wear - 0.5)) / 350.0) - 0.5);
float rut = 1.0 - smoothstep(0.03, 0.12, abs(track - 0.235));
float level = low * 0.44 + mid * 0.25 + chip * 0.08 + grit * 0.03 + wear * 0.2 + rut * 0.055;
float pixel = max(fwidth(p.x), fwidth(p.y));
float aerial = smoothstep(8.0, 28.0, pixel);
float edge = 0.075 + 0.115 * aerial;
float pool = smoothstep(0.49 - edge, 0.49 + edge, level);
float2 gravel = float2(grit, chip) - 0.5;
float2 wave = float2(StormField(p / float2(50.0, 11.0)), mid) - 0.5;
StormN = normalize(float3(lerp(gravel * 0.34, wave * 0.036, pool), 1.0));
StormR = lerp(0.365 + grit * 0.18, 0.092 + 0.071 * mid, pool) + 0.06 * aerial;
StormM = 0.0;
float aggregate = 0.57 + 0.29 * grit + 0.38 * chip + 0.16 * mid;
float paint = smoothstep(0.28, 0.55, max(StormTint.r, StormTint.g));
// The translucent shelf is absent from the sky capture. Approximate its warm
// opening at -9 degrees azimuth and 12 degrees elevation in world space.
// Use the same ripples on every horizontal slab, independent of mesh tangents.
float3 water = normalize(float3(wave * 0.09 + gravel * 0.025, 1.0));
float3 reflected = reflect(-StormEye, water);
float2 heading = float2(0.987688, -0.156434);
float ahead = dot(reflected.xy, heading);
float offset = dot(reflected.xy, float2(-heading.y, heading.x));
float height = reflected.z - 0.207912;
float angular = offset * offset + 0.85 * height * height;
float bank = exp2(-5.0 * angular);
float slit = exp2(-115.0 * angular);
float gloss = 1.0 - smoothstep(0.11, 0.42, StormR);
float reflectedSky = smoothstep(0.43, 0.86, ahead) * smoothstep(0.0, 0.12, reflected.z);
float fresnel = 0.23 + 0.77 * pow(1.0 - saturate(dot(StormEye, water)), 3.0);
// A shallow film between stones spreads the bank over a wider angle than a
// deep puddle. At grazing incidence the existing sky reflection dominates.
float damp = smoothstep(0.21, 0.59, level);
float film = (0.21 + 0.34 * damp + 0.45 * gloss) * (0.45 + 0.65 * chip + 0.25 * wear);
float spread = smoothstep(0.13, 0.4, StormEye.z) * (1.0 - smoothstep(0.52, 0.81, StormEye.z));
float coating = pool * gloss * (0.68 + 0.32 * wear);
StormSky = reflectedSky * fresnel * (
    float3(0.78, 0.30, 0.062) * bank * film * spread +
    float3(0.16, 0.072, 0.020) * (bank + slit) * coating);
float value = lerp(aggregate, 0.59 + 0.08 * wear, pool);
value *= lerp(1.0, 0.89 + 0.13 * chip, rut);
return saturate(StormTint.rgb * lerp(value, 0.81 + 0.17 * chip, paint));
)");

    // Cover the long verge and the cultivated plots in centimeters. Blend
    // furrows out before a row spacing drops below a few screen pixels.
    constexpr const TCHAR* Soil = TEXT(R"(
float2 p = StormCoord.xy;
float field = smoothstep(0.15, 0.24, StormTint.r);
float basin = StormField(p / float2(810.0, 470.0));
float drift = StormField(p / float2(305.0, 110.0) + 11.0);
float clod = StormField(p / 31.0);
float pebble = StormField(p / 8.0 + 9.0);
float grit = StormField(p / 4.0 - 18.0);
float2 pixel = fwidth(p);
float phase = (p.x + 13.0 * drift + 3.0 * clod) * (6.283185 / 78.0);
float planted = field * (1.0 - smoothstep(10.0, 31.0, pixel.x));
float ridge = cos(phase) * planted;
// Compressed shoulder tracks run beside the streets and collect moisture.
float dx = abs(p.x - 7350.0 * clamp(round(p.x / 7350.0), -1.0, 1.0));
float dy = abs(p.y - 4210.0 * clamp(round(p.y / 4210.0), -1.0, 1.0));
float rut = abs(abs(min(dx, dy) - 1030.0 + 19.0 * drift) - 77.0);
float track = (1.0 - field) * (1.0 - smoothstep(9.0, 27.0, rut)) *
              (1.0 - smoothstep(8.0, 31.0, max(pixel.x, pixel.y)));
float wet = smoothstep(0.37, 0.76, 0.52 * basin + 0.31 * drift + 0.17 * clod + 0.24 * track - 0.1 * ridge);
float stone = smoothstep(0.63, 0.87, pebble * 0.74 + grit * 0.26);
float2 slope = float2(clod - 0.5, pebble - 0.5) * 0.55 + float2(grit - 0.5, drift - 0.5) * 0.19;
slope.x += sin(phase) * planted * 0.21;
StormN = normalize(float3(slope * (1.0 - 0.58 * track), 1.0));
StormR = clamp(0.92 - 0.25 * wet - 0.08 * track - 0.08 * stone, 0.55, 0.94);
StormM = 0.0;
float value = (0.34 + 0.38 * clod + 0.23 * grit + 0.21 * drift + 0.13 * ridge) *
              (1.0 - 0.39 * wet - 0.17 * track);
float3 earth = StormTint.rgb * value * lerp(float3(1.12, 0.94, 0.87), float3(0.81, 0.96, 0.82), basin);
return saturate(lerp(earth, float3(0.22, 0.193, 0.16), stone * (0.6 - 0.39 * field)));
)");

    // Grain follows U. Keep broad changes in the wood even when fine growth rings fade.
    constexpr const TCHAR* Timber = TEXT(R"(
float2 uv = StormCoord.xy;
float band = StormField(uv * float2(3.0, 8.0));
float2 knot = (frac(uv + 0.13) - float2(0.54, 0.62)) * float2(8.0, 3.0);
float eye = saturate(1.0 - dot(knot, knot));
float v = uv.y + band * 0.046 + eye * knot.y * 0.22;
float ray = StormField(float2(uv.x * 10.0, v * 72.0));
float ring = 0.5 + 0.5 * sin(v * 127.0) * saturate(1.0 - fwidth(v) * 47.0);
StormN = normalize(float3(0.036 * (band - 0.5), 0.2 * (ray - ring), 1.0));
StormR = 0.44 + 0.18 * band + 0.12 * ray;
StormM = 0.0;
return saturate(StormTint.rgb * (0.53 + 0.46 * band + 0.31 * ray + 0.22 * ring - 0.35 * eye));
)");

    // Streaks run down V. Chipped paint exposes a more conductive zinc surface.
    constexpr const TCHAR* Steel = TEXT(R"(
float2 uv = StormCoord.xy;
float stain = StormField(uv * float2(9.0, 5.0));
float drip = StormField(uv * float2(76.0, 5.0));
float pit = StormField(uv * 94.0);
float edge = saturate(1.0 - min(frac(uv.x), 1.0 - frac(uv.x)) * 61.0);
float wear = smoothstep(0.71, 0.85, stain * 0.47 + pit * 0.35 + drip * 0.18 + edge * 0.19);
StormN = normalize(float3((drip - 0.5) * 0.097, (pit - 0.5) * 0.066, 1.0));
StormR = 0.19 + 0.12 * stain + 0.15 * drip + 0.13 * wear;
StormM = lerp(0.015, 0.88, wear);
float3 paint = StormTint.rgb * (0.65 + 0.36 * stain + 0.21 * drip + 0.13 * pit);
return saturate(lerp(paint, float3(0.37, 0.39, 0.4), wear));
)");

    using Graph = UMaterialEditingLibrary;

    template<typename T>
    T* Node(UMaterial* Material, int32 X, int32 Y)
    {
        return CastChecked<T>(Graph::CreateMaterialExpression(Material, T::StaticClass(), X, Y));
    }

    bool BuildVortex(UMaterial* Material)
    {
        Graph::DeleteAllMaterialExpressions(Material);
        Material->BlendMode = BLEND_Translucent;
        Material->SetShadingModel(MSM_Unlit);
        Material->TwoSided = true;

        auto* Atlas = Node<UMaterialExpressionTextureSampleParameter2D>(Material, -900, -260);
        Atlas->ParameterName = TEXT("StormAtlas");
        Atlas->SetDefaultTexture();
        if (!Atlas->Texture || !Atlas->Texture->SRGB) return false;
        Atlas->SamplerType = SAMPLERTYPE_Color;
        auto* Vertex = Node<UMaterialExpressionVertexColor>(Material, -900, 140);
        auto* Light = Node<UMaterialExpressionMultiply>(Material, -540, -180);
        auto* Density = Node<UMaterialExpressionMultiply>(Material, -540, 100);
        Light->A.Connect(0, Atlas);
        Light->B.Connect(0, Vertex);
        Density->A.Connect(4, Atlas);
        Density->B.Connect(4, Vertex);
        auto* Fade = Node<UMaterialExpressionDepthFade>(Material, -270, 100);
        Fade->InOpacity.Connect(0, Density);
        Fade->FadeDistanceDefault = 32.f;
        return Graph::ConnectMaterialProperty(Light, TEXT(""), MP_EmissiveColor)
            && Graph::ConnectMaterialProperty(Fade, TEXT(""), MP_Opacity);
    }

    bool Build(UMaterial* Material, const TCHAR* Recipe)
    {
        Graph::DeleteAllMaterialExpressions(Material);
        Material->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes, true);
        Material->TwoSided = Recipe == Steel || !Recipe;

        auto* Tint = Node<UMaterialExpressionVectorParameter>(Material, -860, -200);
        Tint->ParameterName = TEXT("Color");
        Tint->DefaultValue = FLinearColor::White;

        if (!Recipe)
        {
            auto* Vertex = Node<UMaterialExpressionVertexColor>(Material, -860, 120);
            auto* Product = Node<UMaterialExpressionMultiply>(Material, -360, 0);
            auto* Matte = Node<UMaterialExpressionConstant>(Material, -360, 200);
            Matte->R = 0.72f;
            Product->A.Connect(0, Vertex);
            Product->B.Connect(0, Tint);
            return Graph::ConnectMaterialProperty(Product, TEXT(""), MP_BaseColor)
                && Graph::ConnectMaterialProperty(Matte, TEXT(""), MP_Roughness);
        }

        UMaterialExpression* Coordinates = (Recipe == Asphalt || Recipe == Soil)
            ? static_cast<UMaterialExpression*>(Node<UMaterialExpressionWorldPosition>(Material, -860, 140))
            : Node<UMaterialExpressionTextureCoordinate>(Material, -860, 140);
        auto* Surface = Node<UMaterialExpressionCustom>(Material, -420, 0);
        Surface->Description = Material->GetName();
        Surface->OutputType = CMOT_Float3;
        Surface->Preamble = Noise;
        Surface->Code = Recipe;
        Surface->Inputs.SetNum(2);
        Surface->Inputs[0].InputName = TEXT("StormTint");
        Surface->Inputs[0].Input.Connect(0, Tint);
        Surface->Inputs[1].InputName = TEXT("StormCoord");
        Surface->Inputs[1].Input.Connect(0, Coordinates);
        Graph::AddCustomOutput(Surface, TEXT("StormR"), CMOT_Float1);
        Graph::AddCustomOutput(Surface, TEXT("StormM"), CMOT_Float1);
        Graph::AddCustomOutput(Surface, TEXT("StormN"), CMOT_Float3);
        if (Recipe == Asphalt)
        {
            auto* Eye = Node<UMaterialExpressionCameraVectorWS>(Material, -860, 360);
            auto& Input = Surface->Inputs.AddDefaulted_GetRef();
            Input.InputName = TEXT("StormEye");
            Input.Input.Connect(0, Eye);
            Graph::AddCustomOutput(Surface, TEXT("StormSky"), CMOT_Float3);
            if (!Graph::ConnectMaterialProperty(Surface, TEXT("StormSky"), MP_EmissiveColor))
                return false;
        }
        return Graph::ConnectMaterialProperty(Surface, TEXT(""), MP_BaseColor)
            && Graph::ConnectMaterialProperty(Surface, TEXT("StormR"), MP_Roughness)
            && Graph::ConnectMaterialProperty(Surface, TEXT("StormM"), MP_Metallic)
            && Graph::ConnectMaterialProperty(Surface, TEXT("StormN"), MP_Normal);
    }

    bool WriteGraph(const TCHAR* Name, TFunctionRef<bool(UMaterial*)> MakeGraph)
    {
        const FString LongName = FString(TEXT("/Game/Storm/")) + Name;
        const FString Filename = FPackageName::LongPackageNameToFilename(LongName, FPackageName::GetAssetPackageExtension());
        UMaterial* Material = nullptr;
        if (FPackageName::DoesPackageExist(LongName))
        {
            Material = LoadObject<UMaterial>(nullptr, *(LongName + TEXT(".") + Name));
            if (!Material)
                return false;
        }
        else
        {
            UPackage* Package = CreatePackage(*LongName);
            Material = NewObject<UMaterial>(Package, Name, RF_Public | RF_Standalone | RF_Transactional);
            FAssetRegistryModule::AssetCreated(Material);
        }
        Material->GetOutermost()->FullyLoad();
        Material->PreEditChange(nullptr);
        if (!MakeGraph(Material))
            return false;
        Material->PostEditChange();
        Material->MarkPackageDirty();

        FSavePackageArgs Args;
        Args.TopLevelFlags = RF_Public | RF_Standalone;
        if (!UPackage::SavePackage(Material->GetOutermost(), Material, *Filename, Args))
            return false;
        UE_LOG(LogTemp, Display, TEXT("Authored %s"), *LongName);
        return true;
    }

    bool Write(const TCHAR* Name, const TCHAR* Recipe)
    {
        return WriteGraph(Name, [Recipe](UMaterial* Material) { return Build(Material, Recipe); });
    }
}
#endif

UStormMaterialsCommandlet::UStormMaterialsCommandlet(const FObjectInitializer& Initializer)
    : Super(Initializer)
{
    IsClient = IsServer = false;
    IsEditor = LogToConsole = ShowErrorCount = true;
}

int32 UStormMaterialsCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
    using namespace StormSurfaces;
    if (FParse::Param(*Params, TEXT("VortexOnly")))
        return WriteGraph(TEXT("M_Vortex"), BuildVortex) ? 0 : 1;
    if (FParse::Param(*Params, TEXT("PavementOnly")))
        return Write(TEXT("M_Asphalt"), Asphalt) ? 0 : 1;
    if (FParse::Param(*Params, TEXT("SoilOnly")))
        return Write(TEXT("M_Soil"), Soil) ? 0 : 1;
    if (Write(TEXT("M_Asphalt"), Asphalt) && Write(TEXT("M_Steel"), Steel)
        && Write(TEXT("M_Soil"), Soil)
        && Write(TEXT("M_Timber"), Timber) && Write(TEXT("M_Leaves"), nullptr)
        && WriteGraph(TEXT("M_Vortex"), BuildVortex))
        return 0;
    UE_LOG(LogTemp, Error, TEXT("Could not author the Crossing surface graphs."));
#endif
    return 1;
}
