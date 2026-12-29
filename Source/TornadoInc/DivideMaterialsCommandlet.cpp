#include "DivideMaterialsCommandlet.h"

#if WITH_EDITOR
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/Texture.h"
#include "MaterialEditingLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionAdd.h"
#include "Materials/MaterialExpressionCameraVectorWS.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionTextureSampleParameter2D.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialExpressionWorldPosition.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

namespace DivideMaterials
{
    constexpr const TCHAR* Preamble = TEXT(R"(
#ifndef DIVIDE_FIELD
#define DIVIDE_FIELD
float4 DivideCorners(float2 p)
{
    uint4 a = uint(int(p.x)) + uint4(0, 1, 0, 1);
    uint4 b = uint(int(p.y)) + uint4(0, 0, 1, 1);
    uint4 h = (a * 2246822519u) ^ (b * 3266489917u + 1337u);
    h = (h ^ (h >> 16)) * 668265263u;
    return float4(h >> 8) / 16777216.;
}
float DivideField(float2 p)
{
    float2 d = fwidth(p);
    float2 f = frac(p);
    f = f*f*(3.-2.*f);
    float4 corners = DivideCorners(floor(p));
    float2 rows = lerp(corners.xz, corners.yw, f.x);
    return lerp(lerp(rows.x, rows.y, f.y), .5, smoothstep(.45, 1.5, max(d.x, d.y)));
}
float DividePane(float2 p, float2 margin, float2 footprint)
{
    float2 aa = max(.5 * footprint, .0001);
    float2 inside = smoothstep(margin - aa, margin + aa, .5 - abs(frac(p) - .5));
    float2 coverage = lerp(inside, 1. - 2. * margin, smoothstep(.4, 1., footprint));
    return coverage.x * coverage.y;
}
#endif
)");

    // All distances here are in centimetres. Derive the principal projection
    // from the face, keeping joints continuous between neighbouring instances.
    constexpr const TCHAR* SurfaceShader = TEXT(R"(
float3 albedo = Dye.rgb;
DGlow = Lamp.rgb;
DRough = Rough;
DMetal = Conductivity;
DNormal = float3(0,0,1);
if (Finish < .5) return albedo;

float3 w = WorldPoint.xyz;
float3 axis = abs(cross(ddx(w), ddy(w)));
bool top = axis.z >= max(axis.x, axis.y);
float2 p = top ? w.xy : float2(axis.x > axis.y ? w.y : w.x, w.z);
float2 pixel = fwidth(p);
float3 n = float3(DivideField(p / 503.), DivideField(p / 67.), DivideField(p / 9.));
float streak = DivideField(p / float2(23.,175.));
float2 slope = float2(n.z - .5, streak - .5);
float weather = .64 + .32*n.x + .26*n.y + .20*n.z;

if (Finish < 1.5)
{
    float2 tile = p / float2(23., 8.2);
    float2 footprint = fwidth(tile);
    tile.x += .5 * (floor(tile.y) - 2.*floor(tile.y * .5));
    float aa = 1.-smoothstep(.5, 1.2, max(footprint.x, footprint.y));
    float body = DividePane(tile, float2(.025,.066), footprint);
    float fired = (DivideCorners(floor(tile)).x - .5) * aa;
    float2 edge = frac(tile)-.5;
    float2 bevel = smoothstep(float2(.35,.25),float2(.49,.46),abs(edge))*sign(edge);
    albedo *= weather * float3(.92+fired*.65,.84+fired*.35,.79+fired*.2);
    albedo = lerp(float3(.22,.19,.165)*weather, albedo, body);
    slope = slope*.13 + bevel*aa*.14;
    DRough = clamp(Rough + .2*(streak-.35),.27,.96);
}
else if (Finish < 2.5)
{
    float wave = sin(p.x * .39269908) * (1.-smoothstep(2., 8., pixel.x));
    float panel = DividePane(p / float2(124.,410.),float2(.005,.002),pixel/float2(124.,410.));
    float rust = smoothstep(.69,.86,.56*streak+.27*n.z+.17*n.x);
    albedo = lerp(albedo*weather*(.68+.32*panel),float3(.14,.052,.019),rust*.63);
    slope = slope*.085 + float2(.33*wave,0.);
    DRough = clamp(Rough+.14*(n.y-.5)+.33*rust,.12,.89);
    DMetal *= 1.-.78*rust;
}
else if (Finish < 3.5)
{
    float rut = DivideField(p / float2(440.,23.));
    float water = smoothstep(.40,.61,dot(n,float3(.42,.28,.11))+.19*rut);
    float2 ripple = float2(DivideField(p / float2(33.,11.)),n.y)-.5;
    slope = lerp(slope*.36, ripple*.055, water);
    DRough = lerp(clamp(Rough+.1*n.z,.29,.67),.085+.06*n.y,water);
    albedo *= weather*(1.-.40*water);
}
else if (Finish < 4.5)
{
    float joint = DividePane(p / float2(310.,149.),float2(.003,.007),pixel/float2(310.,149.));
    float stain = smoothstep(.54,.87,streak*.62+n.y*.38);
    albedo *= weather*(.54+.46*joint)*(1.-.29*stain);
    slope *= .18;
    DRough = clamp(Rough+.14*(n.x-.4),.28,.95);
}
else
{
    // One circuit drives every bay on a facade. Different offices share a
    // light level, while a few individual blinds stay down within that group.
    DGlow = 0.;
    slope *= .025;
    if (!top)
    {
        // Cool glass curtain walls have narrower bays than the brick blocks.
        float tower = Dye.b > Dye.r ? 1. : 0.;
        float2 size = float2(lerp(221.,142.,tower),327.);
        float2 bay = (p - float2(0.,300.)) / size;
        float2 footprint = pixel / size;
        float2 address = floor(bay);
        float face = floor((axis.x > axis.y ? w.x : w.y) / 100.);
        float4 floorPlan = DivideCorners(float2(face,address.y));
        float4 office = DivideCorners(float2(floor(address.x/5.)+face,address.y));
        float4 blind = DivideCorners(address + face + 731.);
        float occupancy = lerp(.15,.25,tower) + .39*floorPlan.x*floorPlan.x;
        float lit = step(1.-occupancy,office.x)*step(.23,blind.x);
        float fade = smoothstep(.34,1.,max(footprint.x/5.,footprint.y));
        float2 frame = lerp(float2(.224,.255),float2(.106,.207),tower);
        float glass = DividePane(bay,frame,footprint);
        float ceiling = DividePane(bay-float2(0.,.17),float2(frame.x,.452),footprint);
        float mullion = DividePane(float2(2.,1.)*bay,float2(.034,0.),footprint*float2(2.,1.));
        float3 hue = lerp(float3(1.,.54,.21),float3(.68,.82,1.),step(.86,office.y));
        float3 lamps = hue * lit * (.20+.47*office.z+.27*blind.y);
        float intensity = max(Lamp.r,max(Lamp.g,Lamp.b));
        float3 average = float3(.095,.059,.033) * (.68+.32*tower);
        DGlow = intensity * lerp(lamps,average,fade) * (.46*glass+.99*ceiling) * mullion;
        float slab = DividePane(bay,float2(.0,.047),footprint);
        albedo *= (.62+.38*slab) * weather * lerp(1.13,.36,glass);
        DMetal = lerp(.04+.22*tower,.54,glass);
        DRough = lerp(.65-.24*tower,.16+.075*streak,glass);
    }
}
DNormal = normalize(float3(slope,1.));
return saturate(albedo);
)");

    // Two drifting scales refract projected light into individual streaks.
    // Time is supplied by the district clock, including during pause and retry.
    constexpr const TCHAR* RiverShader = TEXT(R"(
float2 p = WorldPoint.xy*.01;
float2 delta = p - Vortex.xy;
float radialDistance = length(delta);
float2 outward = delta/max(.01,radialDistance);
float2 across = float2(-outward.y,outward.x);
float radius = max(Vortex.z,1.);
float t = Weather.x;
float wind = (1.-smoothstep(.15,1.95,radialDistance/radius))*Weather.z;
float2 drift = float2(t*.87,-t*.31);
float2 swirled = p + across*wind*2.9 - outward*wind*1.3;
float swell = DivideField((swirled + drift) / float2(5.,13.));
float chop = DivideField((swirled - drift) / float2(1.14,5.9));
float ripple = DivideField((swirled + drift*.48) / float2(.42,2.57));
float grain = .5;
if (Weather.y > .5)
    grain = DivideField((swirled - drift*.62) / float2(.19,.59));
float turbulence = (swell-.5)*.42+(chop-.5)*.75+(ripple-.5)*.66+(grain-.5)*.34;
float2 offset = float2(turbulence, chop-ripple) * (3.1+wind*3.5);
float2 disturbed = p + offset;
float2 uv = float2(.5+.75*disturbed.x/(abs(disturbed.x)+425.), (disturbed.y-57.)/160.);
float bank = smoothstep(.0,.09,min(ChannelUV.y,1.-ChannelUV.y));
float under = 1.-smoothstep(5.,10.,abs(p.x-60.));
float fresnel = pow(saturate(1.-Observer.z),3.);
float sheen = smoothstep(.08,.69,turbulence+.1*wind);
float foam = smoothstep(.18,.49,turbulence+.11)*wind;
float3 base = lerp(float3(.006,.016,.027),float3(.029,.058,.087),saturate(.19+swell*.52+chop*.25));
base += float3(.075,.12,.152)*(fresnel + sheen*.52);
base *= (.52+.48*bank)*(1.-.58*under);
RiverColor = lerp(base,float3(.27,.45,.54),foam*.84);
Glint = (.14+2.12*smoothstep(-.16,.41,turbulence))*(.70+.30*bank)*(1.-.70*under)*(1.-.58*foam);
return saturate(uv);
)");
    using Graph = UMaterialEditingLibrary;

    template<typename T>
    T* Node(UMaterial* Material, int32 X, int32 Y)
    {
        return CastChecked<T>(Graph::CreateMaterialExpression(Material, T::StaticClass(), X, Y));
    }

    bool Build(UMaterial* Material, bool bRiver)
    {
        Graph::DeleteAllMaterialExpressions(Material);
        Material->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes, !bRiver);
        Material->BlendMode = BLEND_Opaque;
        Material->SetShadingModel(bRiver ? MSM_Unlit : MSM_DefaultLit);
        Material->TwoSided = bRiver;

        auto* Shader = Node<UMaterialExpressionCustom>(Material, -560, 0);
        Shader->Description = Material->GetName();
        Shader->OutputType = bRiver ? CMOT_Float2 : CMOT_Float3;
        Shader->Preamble = Preamble;
        Shader->Code = bRiver ? RiverShader : SurfaceShader;
        Shader->Inputs.Reset();

        auto Wire = [Shader](const TCHAR* Name, UMaterialExpression* Source)
        {
            auto& Input = Shader->Inputs.AddDefaulted_GetRef();
            Input.InputName = Name;
            Input.Input.Connect(0, Source);
        };
        auto Vector = [&](const TCHAR* Name, const FLinearColor& Value, int32 Y)
        {
            auto* Parameter = Node<UMaterialExpressionVectorParameter>(Material, -1160, Y);
            Parameter->ParameterName = Name;
            Parameter->DefaultValue = Value;
            return Parameter;
        };
        auto Scalar = [&](const TCHAR* Name, float Value, int32 Y)
        {
            auto* Parameter = Node<UMaterialExpressionScalarParameter>(Material, -1160, Y);
            Parameter->ParameterName = Name;
            Parameter->DefaultValue = Value;
            return Parameter;
        };

        Wire(TEXT("WorldPoint"), Node<UMaterialExpressionWorldPosition>(Material, -1160, 0));
        if (!bRiver)
        {
            Wire(TEXT("Dye"), Vector(TEXT("Color"), FLinearColor::White, 170));
            Wire(TEXT("Lamp"), Vector(TEXT("Glow"), FLinearColor::Black, 390));
            Wire(TEXT("Rough"), Scalar(TEXT("Roughness"), .6f, 620));
            Wire(TEXT("Conductivity"), Scalar(TEXT("Metal"), 0.f, 780));
            Wire(TEXT("Finish"), Scalar(TEXT("Detail"), 0.f, 940));
            Graph::AddCustomOutput(Shader, TEXT("DGlow"), CMOT_Float3);
            Graph::AddCustomOutput(Shader, TEXT("DRough"), CMOT_Float1);
            Graph::AddCustomOutput(Shader, TEXT("DMetal"), CMOT_Float1);
            Graph::AddCustomOutput(Shader, TEXT("DNormal"), CMOT_Float3);
            return Graph::ConnectMaterialProperty(Shader, TEXT(""), MP_BaseColor)
                && Graph::ConnectMaterialProperty(Shader, TEXT("DGlow"), MP_EmissiveColor)
                && Graph::ConnectMaterialProperty(Shader, TEXT("DRough"), MP_Roughness)
                && Graph::ConnectMaterialProperty(Shader, TEXT("DMetal"), MP_Metallic)
                && Graph::ConnectMaterialProperty(Shader, TEXT("DNormal"), MP_Normal);
        }

        Wire(TEXT("ChannelUV"), Node<UMaterialExpressionTextureCoordinate>(Material, -1160, 180));
        Wire(TEXT("Observer"), Node<UMaterialExpressionCameraVectorWS>(Material, -1160, 340));
        Wire(TEXT("Vortex"), Vector(TEXT("Vortex"), FLinearColor::Black, 520));
        Wire(TEXT("Weather"), Vector(TEXT("Weather"), FLinearColor::Black, 750));
        Graph::AddCustomOutput(Shader, TEXT("RiverColor"), CMOT_Float3);
        Graph::AddCustomOutput(Shader, TEXT("Glint"), CMOT_Float1);
        auto* Map = Node<UMaterialExpressionTextureSampleParameter2D>(Material, -340, -270);
        Map->ParameterName = TEXT("Radiance");
        Map->SetDefaultTexture();
        if (!Map->Texture) return false;
        Map->SamplerType = SAMPLERTYPE_Color;
        Map->Coordinates.Connect(0, Shader);
        auto* Light = Node<UMaterialExpressionMultiply>(Material, -190, 15);
        Light->A.Connect(0, Map);
        Light->B.Connect(2, Shader);
        auto* Sum = Node<UMaterialExpressionAdd>(Material, -100, 180);
        Sum->A.Connect(1, Shader);
        Sum->B.Connect(0, Light);
        return Graph::ConnectMaterialProperty(Sum, TEXT(""), MP_EmissiveColor);
    }

    bool Write(bool bRiver)
    {
        const TCHAR* Name = bRiver ? TEXT("M_DivideRiver") : TEXT("M_DivideSurface");
        const FString Path = FString(TEXT("/Game/Storm/")) + Name;
        UMaterial* Material = nullptr;
        if (FPackageName::DoesPackageExist(Path))
        {
            Material = LoadObject<UMaterial>(nullptr, *(Path + TEXT(".") + Name));
            if (!Material) return false;
        }
        else
        {
            Material = NewObject<UMaterial>(CreatePackage(*Path), Name, RF_Public | RF_Standalone | RF_Transactional);
            FAssetRegistryModule::AssetCreated(Material);
        }
        Material->GetOutermost()->FullyLoad();
        Material->PreEditChange(nullptr);
        if (!Build(Material, bRiver)) return false;
        Material->PostEditChange();
        Material->MarkPackageDirty();

        FSavePackageArgs Args;
        Args.TopLevelFlags = RF_Public | RF_Standalone;
        const FString Filename = FPackageName::LongPackageNameToFilename(Path, FPackageName::GetAssetPackageExtension());
        if (!UPackage::SavePackage(Material->GetOutermost(), Material, *Filename, Args)) return false;
        UE_LOG(LogTemp, Display, TEXT("Authored %s"), *Path);
        return true;
    }
}
#endif

UDivideMaterialsCommandlet::UDivideMaterialsCommandlet(const FObjectInitializer& Initializer)
    : Super(Initializer)
{
    IsClient = IsServer = false;
    IsEditor = LogToConsole = ShowErrorCount = true;
}

int32 UDivideMaterialsCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
    const bool bRiver = FParse::Param(*Params, TEXT("RiverOnly"));
    const bool bSurface = FParse::Param(*Params, TEXT("SurfaceOnly"));
    if (!(bRiver && bSurface) && (bRiver || DivideMaterials::Write(false)) &&
        (bSurface || DivideMaterials::Write(true))) return 0;
    UE_LOG(LogTemp, Error, TEXT("Could not author requested Divide materials. Use at most one filter."));
#endif
    return 1;
}
