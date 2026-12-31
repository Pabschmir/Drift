// Coordinates and distances in physical pixels. Foreground is a separate D2D pass.
cbuffer Params : register(b0) {
    float4 canvas; // width, height, scene, time
    float4 bounds; // centre.xy, half extent.xy
    float4 optical; // tint opacity, blur radius, refraction, thickness
    float4 tone; // curvature, saturation, luminosity, specular
    float4 edge; // reflection width, dispersion, noise, shadow softness
    float4 pigment; // linear controls in display RGB, corner radius
    float4 mode; // material, quality, Fresnel, caustic
    float4 light;
    float4 notch; // light vector, sample count, split synthetic scene
};
Texture2D source : register(t0);
Texture2D diffused : register(t1);
SamplerState linearClamp : register(s0);

float4 vs(uint id : SV_VertexID) : SV_Position {
    return float4(id==1?3:-1,id==2?-3:1,0,1);
}
float hash(float2 p) {
    float3 h=frac(p.xyx*.1031);
    h+=dot(h,h.yzx+33.33);
    return frac((h.x+h.y)*h.z);
}
float4 scene(float4 position:SV_Position):SV_Target {
    float2 p=position.xy;
    p.x=fmod(p.x,canvas.x*.5);
    float2 uv=p/float2(canvas.x*.5,canvas.y);
    float2 q=uv*float2(560,448);
    int style=(int)canvas.z;
    if(style==5)q+=float2(72,36)*canvas.w;
    if(style==1)return float4((fmod(floor(q.x/36)+floor(q.y/36),2)).xxx,1);
    if(style==0||style==5) {
        float2 d=abs(frac((q-8)/32+.5)-.5)*32;
        float grid=1-smoothstep(.55,1.5,min(d.x,d.y));
        float3 bg=lerp(float3(.028,.092,.155),float3(.08,.22,.31),uv.y);
        float3 lineColor=lerp(float3(.34,.82,.94),float3(.78,.96,1),uv.x);
        return float4(lerp(bg,lineColor,grid*.9),1);
    }
    float x=uv.x,y=uv.y;
    float f=y+.39*sin(4.4*x+2.2*y)+.17*cos(6*y-1.6*x)+.28*x;
    float t=frac(f*3.14+.22*x);
    float3 c=lerp(float3(.006,.043,.14),float3(.02,.66,.83),pow(t,2));
    c=lerp(c,float3(.74,1,1),smoothstep(.68,1,t));
    c+=float3(.5,.08,.32)*smoothstep(.32,.89,x)*(.5+.5*cos(6*f+2.1));
    c+=float3(.83,.28,.04)*exp(-abs(f-.56)*55);
    if(style==3)c=lerp(float3(.72,.82,.96),float3(1,.99,.91),saturate(.55+.38*cos(f*11)+.15*x));
    if(style==4)c*=float3(.14,.23,.31);
    if(style==3||style==4){
        // Synthetic desktop with an offset window, a sidebar and repeated document rows.
        float3 paper=style==3?float3(.99,.99,1):float3(.07,.10,.14);
        float3 ink=style==3?float3(.41,.49,.61):float3(.47,.6,.72);
        float2 doc=abs(q-float2(306,212))-float2(168,138);
        if(length(max(doc,0))<12){
            c=paper;
            if(q.x<211)c=lerp(paper,ink,.15);
            if(q.y<98)c=lerp(paper,ink,.23);
            if(q.y>100&&fmod(q.y-100,26)<4&&q.x>146&&q.x<195)c=lerp(paper,ink,.58);
            if(q.y>100&&fmod(q.y-100,20)<3&&q.x>233&&q.x<405+45*sin(floor((q.y-100)/20)))c=lerp(paper,ink,.52);
            if(q.y<98&&q.x<197&&length(float2(fmod(q.x-145,16)-8,q.y-80))<4)c=ink;
        }
    }
    return float4(c,1);
}
float4 blur(float2 p,float2 axis) {
    float2 uv=p/canvas.xy;
    float3 sum=source.SampleLevel(linearClamp,uv,0).rgb;
    float weight=1;
    int taps=(int)light.z;
    [loop] for(int i=1;i<=taps;++i) {
        float u=(float)i/taps;
        float2 delta=axis*(u*optical.y)/canvas.xy;
        float k=exp(-3.125*u*u);
        sum+=k*(source.SampleLevel(linearClamp,uv+delta,0).rgb+source.SampleLevel(linearClamp,uv-delta,0).rgb);
        weight+=2*k;
    }
    return float4(sum/weight,1);
}
float4 blurX(float4 p:SV_Position):SV_Target{return blur(p.xy,float2(1,0));}
float4 blurY(float4 p:SV_Position):SV_Target{return blur(p.xy,float2(0,1));}

// Test-only occlusion query. Returns a count of matching samples, never pixel data.
float4 probe(float4 pos:SV_Position):SV_Target {
    float3 rgb=source.Load(int3(pos.xy,0)).rgb;
    clip((mode.w>0?rgb.r-rgb.b:rgb.b-rgb.r)-.55);
    return 0;
}
float4 lens(float4 position:SV_Position):SV_Target {
    float2 pixel=position.xy;
    float3 behind=source.Load(int3(pixel,0)).rgb;
    float2 p=pixel-bounds.xy;
    float radius=min(pigment.w,min(bounds.z,bounds.w));
    float2 q=abs(p)-bounds.zw+radius;
    float2 v=max(q,0);
    float len=length(v);
    float sd=len+min(max(q.x,q.y),0)-radius;
    if(notch.x!=0){
        float t=saturate(.5+p.y*notch.x/(2*bounds.w));
        float u=2*min(t,1-t), k=sqrt(u*(2-u));
        float side=abs(p.x)-bounds.z+notch.z+notch.y*(t<=.5?k:2-k);
        sd=max(abs(p.y)-bounds.w,side);
    }
    float2 shapeNormal=normalize(float2(ddx(sd),ddy(sd))+float2(0,.00001));
    float shadow=edge.w>0?exp(-max(sd,0)*3/max(edge.w,.1))*.26*(1-smoothstep(.65,1,max(sd,0)/max(edge.w,.1))):0;
    behind*=1-shadow;
    if(sd>.5){if(light.w>0)discard;return float4(behind,1);}
    float coverage=saturate(.5-sd);
    int material=(int)mode.x;
    if(material==1)return float4(lerp(behind,float3(.009,.009,.011),coverage),1);
    float2 normal=sign(p)*(len>.001?v/max(len,.001):(q.x>q.y?float2(1,0):float2(0,1)));
    if(notch.x!=0)normal=shapeNormal;
    float depth=max(-sd,0);
    float corner=2*abs(normal.x*normal.y);
    float facing=dot(normal,normalize(light.xy));
    if(material==2){
        float sheen=.5+.5*cos(dot(p/bounds.zw,-light.xy*1.45)+.65);
        float3 satin=(pigment.rgb+.095+sheen*.14*tone.w)*tone.z;
        return float4(lerp(behind,satin,coverage),1);
    }
    // Snell refraction through a rounded lip fading into a planar slab.
    float band=min(optical.w,min(bounds.z,bounds.w));
    // When the lens extends beyond the rounded arc, the nearest side flips
    // across the diagonal. Blend the two active sides inside the lip only.
    if(notch.x==0 && band>radius && depth<band) {
        float2 weight=saturate(1-(bounds.zw-abs(p))/max(.01,band));
        weight*=weight;
        float2 smoothNormal=sign(p)*weight/max(length(weight),.00001);
        float curved=smoothstep(0,max(.01,min(radius,band*.25)),len);
        float2 mixed=lerp(smoothNormal,normal,curved);
        normal=mixed/max(length(mixed),.00001);
        corner=2*abs(normal.x*normal.y);
        facing=dot(normal,normalize(light.xy));
    }
    float slope=band>0?pow(saturate(1-depth/max(.01,band)),lerp(2.8,.63,tone.x)):0;
    // Keep the signed distance and corner normals shared with the reference.
    // Ease the lip to zero derivative at both the crown and the footprint.
    bool refined=notch.w>0;
    if(refined)slope=slope*slope*(3-2*slope);
    float theta=slope*1.18;
    float bend=tan(theta-asin(sin(theta)/1.47))/.568;
    // A shallow crown tilts the normals along the long sides as well as at the corners.
    float2 crown=p/bounds.zw;
    float2 dir=normal+crown*(1.4*tone.x);
    float2 opticalNormal=dir/max(length(dir),.001);
    float2 offset=opticalNormal*bend;
    // Bend actual background samples near the lip, keeping the planar middle clear.
    float2 displacement=(offset*1.09+crown*.035*slope)*optical.z;
    float2 uv=clamp(pixel-displacement,.5,canvas.xy-.5)/canvas.xy;
    float3 c=diffused.SampleLevel(linearClamp,uv,0).rgb;
    if(edge.y>0) {
        float2 shift=offset*edge.y/canvas.xy;
        // Split wavelengths only when the source has chroma. Grey edges stay grey.
        float chroma=saturate(6*(max(c.r,max(c.g,c.b))-min(c.r,min(c.g,c.b))));
        c.r=lerp(c.r,diffused.SampleLevel(linearClamp,uv-shift,0).r,chroma);
        c.b=lerp(c.b,diffused.SampleLevel(linearClamp,uv+shift,0).b,chroma);
    }
    c=lerp(dot(c,float3(.2126,.7152,.0722)).xxx,c,tone.y)*tone.z;
    c=lerp(c,pigment.rgb,optical.x);
    // Live panels choose contrast from the foreground palette, never a coloured scrim.
    if(light.w==1.5){
        c*=1+.16*(.5-dot(c,float3(.2126,.7152,.0722)));
    }else if(light.w>=2){
        float luma=dot(c,float3(.2126,.7152,.0722));
        bool lightSurface=light.w==3 || light.w==5;
        if(light.w>=4)c*=1+.16*(.5-luma);
        if(refined){
            // Compress only the part of the range that competes with the ink.
            float y=dot(c,float3(.2126,.7152,.0722));
            if(lightSurface)c=lerp(c,1,.56*(1-smoothstep(.08,.80,y)));
            else {
                // Bound saturated highlights that a display-space mean underestimates.
                float peak=max(max(c.r,c.g),c.b);
                float chroma=saturate(2*(peak-y));
                c*=1-.59*smoothstep(.18,.91,y)-.09*chroma*smoothstep(.55,.92,peak);
            }
        }
        else if(lightSurface)c=lerp(c,1,.45*(1-smoothstep(.25,.76,luma)));
        else c*=1-.48*smoothstep(.26,.89,luma);
    }
    float rim=edge.x>0?1-smoothstep(.0,edge.x,depth):0;
    float reflection=pow(saturate(.5+.5*facing),5)+.59*pow(saturate(-facing),6);
    float fresnel=mode.z*pow(1-cos(theta),3);
    float focus=mode.w*exp(-abs(depth-.38*band)*.48)*slope;
    if(refined){
        float sky=saturate(.5+.5*facing);
        float glint=sky*sky; glint*=glint;
        float bounce=saturate(-facing);
        float inner=1-smoothstep(0,max(.5,edge.x*1.55),abs(depth-.23*band));
        // Opposing internal return and falloff are tied to the existing controls.
        float ambient=.095-.037*facing;
        c*=1-ambient*slope*(1-.65*rim);
        c+=tone.w*(rim*(.09+.62*glint+.17*bounce*bounce+.054*corner)
            +fresnel*(.46+.33*glint)+inner*slope*mode.w*(.16+.48*bounce));
    }else{
    c*=1-.23*slope*(1-rim)*(.75-.25*facing);
    c+=tone.w*(rim*(.08+reflection*(1+.45*corner))+fresnel*(.3+reflection)+focus*max(-facing,0));
    }
    c+=edge.z*(hash(floor(pixel))-0.5);
    if(light.w>0){
        // sd already includes the straight edges at pixel centres. Applying
        // a second box ramp halves the first and last row and column.
        return float4(saturate(c)*coverage,coverage);
    }
    return float4(lerp(behind,c,coverage),1);
}
