#pragma once
#include <d3dcompiler.h>
namespace optics {
enum Finish {Liquid,Matte,Satin,Frost,Smoke,Clear};
struct Preset {float v[16];UINT tint;};
constexpr Preset defaults[]={
    {{24,5,19,35,74,123,102,78,2.3f,.45f,.55f,34,46,42,18,0},0x808080},
    {{100,0,0,0,0,100,100,0,0,0,0,18,32,0,0,0},0x020203},
    {{100,0,0,0,0,100,95,64,0,0,0,26,32,0,0,0},0x263348},
    {{38,33,2,16,42,82,110,32,2,0,1.2f,25,36,14,0,0},0x536981},
    {{50,12,4,24,42,143,81,28,1.6f,0,.5f,32,38,21,0,0},0x0b1320},
    {{7,1,1,12,30,102,100,24,1.7f,0,0,17,34,12,0,0},0x183844}
};
struct Texture {
    Ptr<ID3D11Texture2D> tex;
    Ptr<ID3D11ShaderResourceView> srv;
    Ptr<ID3D11RenderTargetView> rtv;
    void make(ID3D11Device* d,UINT w,UINT h){
        D3D11_TEXTURE2D_DESC desc{w,h,1,1,DXGI_FORMAT_B8G8R8A8_UNORM,{1,0},D3D11_USAGE_DEFAULT,
            D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE,0,0};
        check(d->CreateTexture2D(&desc,nullptr,tex.ReleaseAndGetAddressOf()));
        check(d->CreateRenderTargetView(tex.Get(),nullptr,rtv.ReleaseAndGetAddressOf()));
        check(d->CreateShaderResourceView(tex.Get(),nullptr,srv.ReleaseAndGetAddressOf()));
    }
};
struct Renderer{
    Ptr<ID3D11DeviceContext> ctx;
    Ptr<ID3D11VertexShader> vertex;
    Ptr<ID3D11PixelShader> scene,horizontal,vertical,lens,probe;
    Ptr<ID3D11Buffer> uniforms;
    Ptr<ID3D11SamplerState> sampler;
    Ptr<ID3D11RasterizerState> raster;
    Texture input,temp,soft;
    UINT width=0,height=0;
    int previous=-2;
    float previousBlur=-1,previousTaps=-1;
    struct Params {
        float canvas[4],bounds[4],optical[4],tone[4],edge[4],pigment[4],mode[4],light[4],notch[4];
    } params{};
    void init(ID3D11Device* d){
        d->GetImmediateContext(&ctx);
        auto res=FindResourceW(nullptr,MAKEINTRESOURCEW(201),RT_RCDATA);
        if(!res)throw E_FAIL;
        auto src=LockResource(LoadResource(nullptr,res));
        auto compile=[&](const char* name,const char* profile){
            Ptr<ID3DBlob> shader,errors;
            auto hr=D3DCompile(src,SizeofResource(nullptr,res),"Optics.hlsl",nullptr,nullptr,name,profile,
                D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&shader,&errors);
            if(FAILED(hr)&&errors)fprintf(stderr,"%s\n",(char*)errors->GetBufferPointer());
            check(hr);return shader;
        };
        auto vs=compile("vs","vs_4_0");
        check(d->CreateVertexShader(vs->GetBufferPointer(),vs->GetBufferSize(),nullptr,&vertex));
        auto pixel=[&](const char* entry,Ptr<ID3D11PixelShader>& ps){
            auto b=compile(entry,"ps_4_0");
            check(d->CreatePixelShader(b->GetBufferPointer(),b->GetBufferSize(),nullptr,&ps));
        };
        pixel("probe",probe);pixel("scene",scene);pixel("blurX",horizontal);pixel("blurY",vertical);pixel("lens",lens);
        D3D11_BUFFER_DESC cb{sizeof(Params),D3D11_USAGE_DEFAULT,D3D11_BIND_CONSTANT_BUFFER,0,0,0};
        check(d->CreateBuffer(&cb,nullptr,&uniforms));
        D3D11_SAMPLER_DESC s{};s.Filter=D3D11_FILTER_MIN_MAG_LINEAR_MIP_POINT;
        s.AddressU=s.AddressV=s.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;
        s.ComparisonFunc=D3D11_COMPARISON_NEVER;s.MaxLOD=D3D11_FLOAT32_MAX;
        check(d->CreateSamplerState(&s,&sampler));
        D3D11_RASTERIZER_DESC rs{};rs.FillMode=D3D11_FILL_SOLID;rs.CullMode=D3D11_CULL_NONE;
        rs.ScissorEnable=TRUE;rs.DepthClipEnable=TRUE;
        check(d->CreateRasterizerState(&rs,&raster));
    }
    void resize(ID3D11Device* device,UINT w,UINT h){
        if(width==w&&height==h)return;
        input.make(device,w,h);temp={};soft={};
        width=w;height=h;previous=-2;
    }
    void pass(ID3D11PixelShader* shader,ID3D11RenderTargetView* dst,ID3D11ShaderResourceView* a=nullptr,ID3D11ShaderResourceView* b=nullptr){
        ID3D11ShaderResourceView* srvs[]={a,b};
        ctx->OMSetRenderTargets(1,&dst,nullptr);
        ctx->PSSetShaderResources(0,2,srvs);
        ctx->PSSetShader(shader,nullptr,0);
        ctx->UpdateSubresource(uniforms.Get(),0,nullptr,&params,0,0);
        ctx->Draw(3,0);
        ID3D11ShaderResourceView* empty[2]{};
        ctx->PSSetShaderResources(0,2,empty);ctx->OMSetRenderTargets(0,nullptr,nullptr);
    }
    // The caller supplies the GPU backdrop in input, or selects a generated test scene.
    // Target must be a separate texture. Render text only after all lenses.
    void prepare(ID3D11Texture2D* dst,int pattern,float time,const Preset& p,int material,int quality,float scale,bool overlay=false,treatment::Kind kind=treatment::selected){
        auto a=p.v;
        bool refine=material==Liquid&&kind!=treatment::Reference;
        auto& finish=treatment::profile(kind);
        bool opaque=material==Matte||material==Satin;
        float blur=quality&&!opaque?a[1]*scale:0;
        if(refine)blur=min(60.f*scale,blur*finish.diffusion);
        if(blur>0&&!temp.tex){
            Ptr<ID3D11Device> device;ctx->GetDevice(&device);
            temp.make(device.Get(),width,height);soft.make(device.Get(),width,height);
        }else if(blur==0&&temp.tex){temp={};soft={};}
        params={{float(width),float(height),float(pattern),time},{},
            {a[0]/100,blur,quality?a[2]*scale:0,a[3]*scale},
            {a[4]/100,a[5]/100,a[6]/100,a[7]/100},
            {a[8]*scale,quality==2?a[9]*scale:0,a[10]/100,a[11]*scale},
            {float(p.tint>>16)/255,float((p.tint>>8)&255)/255,float(p.tint&255)/255,a[12]*scale},
            {float(material),float(quality),a[13]/100,a[14]/100},
            {cosf(a[15]*.01745329f-2.25f),sinf(a[15]*.01745329f-2.25f),min(quality==2?36.f:9.f,max(1.f,ceilf(blur*.65f))),overlay?1.f:0.f}};
        if(refine){
            params.optical[0]=treatment::density(params.optical[0],kind);
            params.optical[2]*=finish.bend;
            params.optical[3]*=finish.band;
            params.tone[1]*=finish.saturation;
            params.tone[3]*=finish.specular;
            params.edge[0]*=finish.rim;
            params.edge[1]*=finish.dispersion;
            params.edge[2]*=finish.grain;
            params.edge[3]*=finish.shadow;
            params.notch[3]=scale; // reserved component, independent of island geometry
        }
        D3D11_VIEWPORT vp{0,0,float(width),float(height),0,1};
        D3D11_RECT rect{0,0,LONG(width),LONG(height)};
        ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        ctx->VSSetShader(vertex.Get(),nullptr,0);
        ctx->RSSetState(raster.Get());ctx->RSSetViewports(1,&vp);ctx->RSSetScissorRects(1,&rect);
        ctx->PSSetSamplers(0,1,sampler.GetAddressOf());ctx->PSSetConstantBuffers(0,1,uniforms.GetAddressOf());
        const bool changed=pattern!=previous||pattern<0||pattern==5;
        if(changed&&pattern>=0)pass(scene.Get(),input.rtv.Get());
        if(blur>0&&(changed||blur!=previousBlur||params.light[2]!=previousTaps)){
            pass(horizontal.Get(),temp.rtv.Get(),input.srv.Get());
            pass(vertical.Get(),soft.rtv.Get(),temp.srv.Get());
        }
        previous=pattern;previousBlur=blur;previousTaps=params.light[2];
        if(overlay)return;
        D3D11_BOX box{0,0,0,width,height,1};
        ctx->CopySubresourceRegion(dst,0,0,0,0,input.tex.Get(),0,&box);
    }
    void draw(ID3D11RenderTargetView* dst,float x,float y,float w,float h,bool enabled=true){
        auto saved=params;
        params.bounds[0]=x+w/2;params.bounds[1]=y+h/2;params.bounds[2]=w/2;params.bounds[3]=h/2;
        if(!enabled){params.optical[2]=0;params.edge[1]=0;}
        if(params.notch[3]>0){
            float extent=min(w,h)/params.notch[3];
            params.edge[0]*=clamp(.65f+extent*.004f,.70f,1.18f);
            params.optical[3]=min(params.optical[3],min(w,h)*.36f);
            params.optical[2]=min(params.optical[2],params.optical[3]*.72f);
        }
        float margin=params.edge[3]+2;
        D3D11_RECT rect{max(0L,LONG(x-margin)),max(0L,LONG(y-margin)),
            min(LONG(width),LONG(x+w+margin)),min(LONG(height),LONG(y+h+margin))};
        ctx->RSSetScissorRects(1,&rect);
        pass(lens.Get(),dst,input.srv.Get(),params.optical[1]>0?soft.srv.Get():input.srv.Get());
        params=saved;
    }
};
}
