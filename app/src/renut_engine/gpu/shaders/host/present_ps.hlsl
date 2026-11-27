#include "utility.hlsli"

struct PSInput
{
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
};

float3 FsrLoad(uint texIdx, int2 p, int2 maxCoord)
{
    int2 c = clamp(p, int2(0, 0), maxCoord);
    return g_Textures[NonUniformResourceIndex(texIdx)].Load(int3(c, 0)).rgb;
}

float FsrLuma(float3 c)
{
    return 0.5 * c.g + 0.25 * (c.r + c.b);
}

void FsrEasuTap(inout float3 aC, inout float aW, float2 off, float2 dir, float2 len, float lob, float clp, float3 c)
{
    float2 v = float2(dot(off, dir), dot(off, float2(-dir.y, dir.x)));
    v *= len;
    float d2 = min(dot(v, v), clp);
    // Approximate 2-lobe Lanczos2 window: (2/5 * x^2 - 1)^2 ... simplified polynomial from FidelityFX FSR1 EASU
    float wB = (2.0 / 5.0) * d2 - 1.0;
    float wA = lob * d2 - 1.0;
    wB *= wB;
    wA *= wA;
    wB = (25.0 / 16.0) * wB - (25.0 / 16.0 - 1.0);
    float w = wB * wA;
    aC += c * w;
    aW += w;
}

void FsrEasuSet(inout float2 dir, inout float len, float2 pp, bool biS, bool biT, bool biU, bool biV,
                float lA, float lB, float lC, float lD, float lE)
{
    float w = 0.0;
    if (biS) w = (1.0 - pp.x) * (1.0 - pp.y);
    if (biT) w = pp.x * (1.0 - pp.y);
    if (biU) w = (1.0 - pp.x) * pp.y;
    if (biV) w = pp.x * pp.y;

    float dc = lD - lC;
    float cb = lC - lB;
    float lenX = max(abs(dc), abs(cb));
    lenX = lenX > 0.0 ? rcp(lenX) : 0.0;
    float dirX = lD - lB;
    dir.x += dirX * w;
    lenX = saturate(abs(dirX) * lenX);
    lenX *= lenX;
    len += lenX * w;

    float ec = lE - lC;
    float ca = lC - lA;
    float lenY = max(abs(ec), abs(ca));
    lenY = lenY > 0.0 ? rcp(lenY) : 0.0;
    float dirY = lE - lA;
    dir.y += dirY * w;
    lenY = saturate(abs(dirY) * lenY);
    lenY *= lenY;
    len += lenY * w;
}

// 1-pass AMD FidelityFX FSR 1 EASU upscaler from texCoord in full texture dimensions.
float3 FsrEasu(uint texIdx, float2 uv, float2 texSize, int2 maxCoord)
{
    // Center of texel space (0..srcW-1, 0..srcH-1) -> align to top-left of 2x2 quad
    float2 pp = uv * texSize - 0.5;
    float2 fp = floor(pp);
    pp -= fp;
    int2 sp = int2(fp);

    // 12-tap neighborhood (FidelityFX EASU layout: b c / e f g h / i j k l / n o)
    float3 b = FsrLoad(texIdx, sp + int2(0, -1), maxCoord);
    float3 c = FsrLoad(texIdx, sp + int2(1, -1), maxCoord);
    float3 e = FsrLoad(texIdx, sp + int2(-1, 0), maxCoord);
    float3 f = FsrLoad(texIdx, sp + int2(0, 0), maxCoord);
    float3 g = FsrLoad(texIdx, sp + int2(1, 0), maxCoord);
    float3 h = FsrLoad(texIdx, sp + int2(2, 0), maxCoord);
    float3 i = FsrLoad(texIdx, sp + int2(-1, 1), maxCoord);
    float3 j = FsrLoad(texIdx, sp + int2(0, 1), maxCoord);
    float3 k = FsrLoad(texIdx, sp + int2(1, 1), maxCoord);
    float3 l = FsrLoad(texIdx, sp + int2(2, 1), maxCoord);
    float3 n = FsrLoad(texIdx, sp + int2(0, 2), maxCoord);
    float3 o = FsrLoad(texIdx, sp + int2(1, 2), maxCoord);

    float bL = FsrLuma(b), cL = FsrLuma(c);
    float eL = FsrLuma(e), fL = FsrLuma(f), gL = FsrLuma(g), hL = FsrLuma(h);
    float iL = FsrLuma(i), jL = FsrLuma(j), kL = FsrLuma(k), lL = FsrLuma(l);
    float nL = FsrLuma(n), oL = FsrLuma(o);

    float2 dir = float2(0.0, 0.0);
    float len = 0.0;
    FsrEasuSet(dir, len, pp, true,  false, false, false, bL, eL, fL, gL, jL);
    FsrEasuSet(dir, len, pp, false, true,  false, false, cL, fL, gL, hL, kL);
    FsrEasuSet(dir, len, pp, false, false, true,  false, fL, iL, jL, kL, nL);
    FsrEasuSet(dir, len, pp, false, false, false, true,  gL, jL, kL, lL, oL);

    float2 dir2 = dir * dir;
    float dirR = dir2.x + dir2.y;
    bool zro = dirR < (1.0 / 32768.0);
    dirR = rsqrt(max(dirR, 1.0 / 32768.0));
    dir = zro ? float2(1.0, 0.0) : (dir * dirR);

    len = len * 0.5;
    len *= len;
    float stretch = dot(dir, dir) * rcp(max(abs(dir.x), abs(dir.y)));
    float2 len2 = float2(1.0 + (stretch - 1.0) * len, 1.0 - 0.5 * len);
    float lob = 0.5 + ((1.0 / 4.0 - 0.04) - 0.5) * len;
    float clp = rcp(lob);

    float3 min4 = min(min(f, g), min(j, k));
    float3 max4 = max(max(f, g), max(j, k));

    float3 aC = float3(0.0, 0.0, 0.0);
    float aW = 0.0;
    FsrEasuTap(aC, aW, float2(0.0, -1.0) - pp, dir, len2, lob, clp, b);
    FsrEasuTap(aC, aW, float2(1.0, -1.0) - pp, dir, len2, lob, clp, c);
    FsrEasuTap(aC, aW, float2(-1.0, 1.0) - pp, dir, len2, lob, clp, i);
    FsrEasuTap(aC, aW, float2(0.0,  1.0) - pp, dir, len2, lob, clp, j);
    FsrEasuTap(aC, aW, float2(0.0,  0.0) - pp, dir, len2, lob, clp, f);
    FsrEasuTap(aC, aW, float2(-1.0, 0.0) - pp, dir, len2, lob, clp, e);
    FsrEasuTap(aC, aW, float2(1.0,  0.0) - pp, dir, len2, lob, clp, g);
    FsrEasuTap(aC, aW, float2(2.0,  0.0) - pp, dir, len2, lob, clp, h);
    FsrEasuTap(aC, aW, float2(1.0,  1.0) - pp, dir, len2, lob, clp, k);
    FsrEasuTap(aC, aW, float2(2.0,  1.0) - pp, dir, len2, lob, clp, l);
    FsrEasuTap(aC, aW, float2(0.0,  2.0) - pp, dir, len2, lob, clp, n);
    FsrEasuTap(aC, aW, float2(1.0,  2.0) - pp, dir, len2, lob, clp, o);

    return clamp(aC * rcp(max(aW, 1e-5)), min4, max4);
}

float4 main(PSInput input) : SV_Target0
{
    float4 color;
    if (g_Push.param2 > 0.5)
    {
        uint packedMax = asuint(g_Push.param5);
        int2 maxCoord = int2(int(packedMax & 0xFFFFu), int(packedMax >> 16u));
        color = float4(FsrEasu(g_Push.textureIndex, input.uv, float2(g_Push.param3, g_Push.param4), maxCoord), 1.0);
    }
    else
    {
        color = SampleBindless(g_Push.textureIndex, g_Push.samplerIndex, input.uv);
    }

    // sa2-nx (2026-10-20): param1's bits, when not 0, = the bindless slot of the game's display gamma ramp.
    const uint ramp = asuint(g_Push.param1);
    if (ramp != 0u)
    {
        const uint3 i = uint3(saturate(color.rgb) * 255.0 + 0.5);
        color.rgb = float3(g_Textures[NonUniformResourceIndex(ramp)].Load(int3(i.x, 0, 0)).x,
                           g_Textures[NonUniformResourceIndex(ramp)].Load(int3(i.y, 0, 0)).y,
                           g_Textures[NonUniformResourceIndex(ramp)].Load(int3(i.z, 0, 0)).z);
    }
    if (g_Push.param0 != 1.0)
        color.rgb = pow(saturate(color.rgb), g_Push.param0);
    return float4(color.rgb, 1.0);
}
