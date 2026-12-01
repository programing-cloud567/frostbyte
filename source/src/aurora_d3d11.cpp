#include "aurora_d3d11.h"

#include <QDebug>

#include <d3d11.h>
#include <d3dcompiler.h>

namespace {

constexpr int kWidth = 640;
constexpr int kHeight = 360;

const char* kShaderSource = R"(
cbuffer Params : register(b0)
{
    float uTime;
    float uAspect;
    float2 uPad;
    float4 uColA;
    float4 uColB;
    float4 uColC;
};

struct VSOut
{
    float4 pos : SV_Position;
    float2 uv  : TEXCOORD0;
};

VSOut VSMain(uint id : SV_VertexID)
{
    VSOut o;
    float2 uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(uv * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);
    o.uv = uv;
    return o;
}

float hash21(float2 p)
{
    return frac(sin(dot(p, float2(127.1, 311.7))) * 43758.5453);
}

float vnoise(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    float2 u = f * f * (3.0 - 2.0 * f);
    return lerp(lerp(hash21(i), hash21(i + float2(1, 0)), u.x),
                lerp(hash21(i + float2(0, 1)), hash21(i + float2(1, 1)), u.x), u.y);
}

float fbm(float2 p)
{
    float v = 0.0;
    float a = 0.5;
    for (int k = 0; k < 5; ++k)
    {
        v += a * vnoise(p);
        p *= 2.03;
        a *= 0.5;
    }
    return v;
}

float4 PSMain(VSOut i) : SV_Target
{
    float2 uv = i.uv;
    float2 p = uv * float2(uAspect, 1.0) * 2.2;
    float t = uTime * 0.05;

    float curtain = fbm(float2(p.x * 1.6 + t * 1.7, p.y * 0.5 - t));
    float veil    = fbm(float2(p.x * 2.9 - t * 1.2, p.y * 1.4 + t * 0.6));

    float band = smoothstep(0.48, 0.95, curtain * 0.8 + veil * 0.45);
    band *= smoothstep(1.15, 0.05, uv.y);

    float3 emerald = uColA.rgb;
    float3 gold    = uColC.rgb;
    float3 ice     = uColB.rgb;

    float3 col = lerp(emerald, ice, smoothstep(0.15, 0.9, uv.x));
    col = lerp(col, gold, saturate(smoothstep(0.45, 0.95, veil) * 0.75));

    float3 base = float3(0.016, 0.021, 0.030);
    float3 outc = base + col * band * 0.55;

    float halo = exp(-pow((uv.x - 0.5) * 2.4, 2.0) * 2.0) * smoothstep(0.7, 0.0, uv.y) * 0.10;
    outc += float3(1.0, 0.82, 0.45) * halo;

    float vignette = smoothstep(1.25, 0.25, length((uv - 0.5) * float2(1.2, 1.5)));
    outc *= lerp(0.55, 1.0, vignette);

    return float4(outc, 1.0);
}
)";

template <typename T>
void releasePtr(T*& p)
{
    if (p) {
        p->Release();
        p = nullptr;
    }
}

} // namespace

struct AuroraD3D11::Impl
{
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    ID3D11Texture2D* target = nullptr;
    ID3D11RenderTargetView* targetView = nullptr;
    ID3D11Texture2D* staging = nullptr;
    ID3D11VertexShader* vs = nullptr;
    ID3D11PixelShader* ps = nullptr;
    ID3D11Buffer* constants = nullptr;
};

AuroraD3D11::AuroraD3D11() = default;

void AuroraD3D11::setColors(const QColor& a, const QColor& b, const QColor& c)
{
    const QVector<QPair<const QColor&, float*>> pairs = { { a, m_colA }, { b, m_colB }, { c, m_colC } };
    for (const auto& pair : pairs) {
        pair.second[0] = static_cast<float>(pair.first.redF());
        pair.second[1] = static_cast<float>(pair.first.greenF());
        pair.second[2] = static_cast<float>(pair.first.blueF());
    }
}

AuroraD3D11::~AuroraD3D11()
{
    shutdown();
}

bool AuroraD3D11::init()
{
    if (m_ok)
        return true;

    m_impl = new Impl;

    UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
    D3D_FEATURE_LEVEL levels[] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0 };

    HRESULT hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags, levels,
                                   ARRAYSIZE(levels), D3D11_SDK_VERSION, &m_impl->device, nullptr,
                                   &m_impl->context);
    if (FAILED(hr)) {
        hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, flags, levels,
                               ARRAYSIZE(levels), D3D11_SDK_VERSION, &m_impl->device, nullptr,
                               &m_impl->context);
    }
    if (FAILED(hr)) {
        m_error = QStringLiteral("D3D11CreateDevice: 0x%1").arg(quint32(hr), 8, 16, QChar('0'));
        shutdown();
        return false;
    }

    D3D11_TEXTURE2D_DESC desc{};
    desc.Width = kWidth;
    desc.Height = kHeight;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_RENDER_TARGET;

    hr = m_impl->device->CreateTexture2D(&desc, nullptr, &m_impl->target);
    if (FAILED(hr)) {
        m_error = QStringLiteral("CreateTexture2D");
        shutdown();
        return false;
    }

    hr = m_impl->device->CreateRenderTargetView(m_impl->target, nullptr, &m_impl->targetView);
    if (FAILED(hr)) {
        m_error = QStringLiteral("CreateRenderTargetView");
        shutdown();
        return false;
    }

    desc.Usage = D3D11_USAGE_STAGING;
    desc.BindFlags = 0;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    hr = m_impl->device->CreateTexture2D(&desc, nullptr, &m_impl->staging);
    if (FAILED(hr)) {
        m_error = QStringLiteral("CreateTexture2D (staging)");
        shutdown();
        return false;
    }

    D3D11_BUFFER_DESC cb{};
    cb.ByteWidth = 16;
    cb.Usage = D3D11_USAGE_DEFAULT;
    cb.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    hr = m_impl->device->CreateBuffer(&cb, nullptr, &m_impl->constants);
    if (FAILED(hr)) {
        m_error = QStringLiteral("CreateBuffer");
        shutdown();
        return false;
    }

    ID3DBlob* vsBlob = nullptr;
    ID3DBlob* psBlob = nullptr;
    ID3DBlob* errors = nullptr;

    hr = D3DCompile(kShaderSource, strlen(kShaderSource), "aurora", nullptr, nullptr, "VSMain",
                    "vs_4_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &vsBlob, &errors);
    if (FAILED(hr)) {
        if (errors) {
            qWarning("Frostbyte/Aurora: VS compile failed: %s",
                     static_cast<const char*>(errors->GetBufferPointer()));
            errors->Release();
            errors = nullptr;
        }
        m_error = QStringLiteral("компиляция VS");
        shutdown();
        return false;
    }

    hr = D3DCompile(kShaderSource, strlen(kShaderSource), "aurora", nullptr, nullptr, "PSMain",
                    "ps_4_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &psBlob, &errors);
    if (FAILED(hr)) {
        if (errors) {
            qWarning("Frostbyte/Aurora: PS compile failed: %s",
                     static_cast<const char*>(errors->GetBufferPointer()));
            errors->Release();
            errors = nullptr;
        }
        vsBlob->Release();
        m_error = QStringLiteral("компиляция PS");
        shutdown();
        return false;
    }

    hr = m_impl->device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(),
                                            nullptr, &m_impl->vs);
    if (SUCCEEDED(hr))
        hr = m_impl->device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(),
                                               nullptr, &m_impl->ps);

    vsBlob->Release();
    psBlob->Release();

    if (FAILED(hr)) {
        m_error = QStringLiteral("CreateShader");
        shutdown();
        return false;
    }

    m_ok = true;
    return true;
}

void AuroraD3D11::shutdown()
{
    if (!m_impl)
        return;

    releasePtr(m_impl->constants);
    releasePtr(m_impl->ps);
    releasePtr(m_impl->vs);
    releasePtr(m_impl->staging);
    releasePtr(m_impl->targetView);
    releasePtr(m_impl->target);
    releasePtr(m_impl->context);
    releasePtr(m_impl->device);

    delete m_impl;
    m_impl = nullptr;
    m_ok = false;
}

bool AuroraD3D11::render(double seconds, QImage* out)
{
    if (!m_ok || !m_impl || !out)
        return false;

    struct Params {
        float time;
        float aspect;
        float pad[2];
        float colA[4];
        float colB[4];
        float colC[4];
    } params {};

    params.time = static_cast<float>(seconds);
    params.aspect = static_cast<float>(kWidth) / static_cast<float>(kHeight);
    params.pad[0] = 0.0f;
    params.pad[1] = 0.0f;
    for (int i = 0; i < 3; ++i) {
        params.colA[i] = m_colA[i];
        params.colB[i] = m_colB[i];
        params.colC[i] = m_colC[i];
    }
    params.colA[3] = params.colB[3] = params.colC[3] = 1.0f;

    ID3D11DeviceContext* ctx = m_impl->context;
    ctx->UpdateSubresource(m_impl->constants, 0, nullptr, &params, 0, 0);

    const float clear[4] = { 0.02f, 0.025f, 0.035f, 1.0f };
    ctx->ClearRenderTargetView(m_impl->targetView, clear);
    ctx->OMSetRenderTargets(1, &m_impl->targetView, nullptr);

    D3D11_VIEWPORT viewport{ 0.0f, 0.0f, static_cast<float>(kWidth), static_cast<float>(kHeight), 0.0f, 1.0f };
    ctx->RSSetViewports(1, &viewport);
    ctx->IASetInputLayout(nullptr);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ctx->VSSetShader(m_impl->vs, nullptr, 0);
    ctx->PSSetShader(m_impl->ps, nullptr, 0);
    ctx->PSSetConstantBuffers(0, 1, &m_impl->constants);
    ctx->Draw(3, 0);

    ctx->CopyResource(m_impl->staging, m_impl->target);

    D3D11_MAPPED_SUBRESOURCE mapped{};
    if (FAILED(ctx->Map(m_impl->staging, 0, D3D11_MAP_READ, 0, &mapped)))
        return false;

    if (out->size() != QSize(kWidth, kHeight) || out->format() != QImage::Format_ARGB32_Premultiplied)
        *out = QImage(kWidth, kHeight, QImage::Format_ARGB32_Premultiplied);

    for (int y = 0; y < kHeight; ++y) {
        memcpy(out->scanLine(y),
               static_cast<const BYTE*>(mapped.pData) + static_cast<size_t>(mapped.RowPitch) * y,
               kWidth * 4);
    }

    ctx->Unmap(m_impl->staging, 0);
    return true;
}
