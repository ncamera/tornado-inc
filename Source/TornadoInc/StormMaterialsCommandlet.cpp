#include "StormMaterialsCommandlet.h"

#if WITH_EDITOR
#include "AssetRegistry/AssetRegistryModule.h"
#include "MaterialEditingLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionConstant.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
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
float value = lerp(aggregate, 0.59 + 0.08 * wear, pool);
value *= lerp(1.0, 0.89 + 0.13 * chip, rut);
return saturate(StormTint.rgb * lerp(value, 0.81 + 0.17 * chip, paint));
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

        UMaterialExpression* Coordinates = Recipe == Asphalt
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
        return Graph::ConnectMaterialProperty(Surface, TEXT(""), MP_BaseColor)
            && Graph::ConnectMaterialProperty(Surface, TEXT("StormR"), MP_Roughness)
            && Graph::ConnectMaterialProperty(Surface, TEXT("StormM"), MP_Metallic)
            && Graph::ConnectMaterialProperty(Surface, TEXT("StormN"), MP_Normal);
    }

    bool Write(const TCHAR* Name, const TCHAR* Recipe)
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
        if (!Build(Material, Recipe))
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
    if (FParse::Param(*Params, TEXT("PavementOnly")))
        return Write(TEXT("M_Asphalt"), Asphalt) ? 0 : 1;
    if (Write(TEXT("M_Asphalt"), Asphalt) && Write(TEXT("M_Steel"), Steel)
        && Write(TEXT("M_Timber"), Timber) && Write(TEXT("M_Leaves"), nullptr))
        return 0;
    UE_LOG(LogTemp, Error, TEXT("Could not author the Crossing surface graphs."));
#endif
    return 1;
}
