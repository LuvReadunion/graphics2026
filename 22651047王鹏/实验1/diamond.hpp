#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

namespace diamond {
constexpr float pi=3.14159265358979323846f;
struct Vec3 { float x,y,z; };
inline Vec3 operator+(Vec3 a,Vec3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline Vec3 operator-(Vec3 a,Vec3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline Vec3 operator-(Vec3 a){return {-a.x,-a.y,-a.z};}
inline Vec3 operator*(Vec3 a,float k){return {a.x*k,a.y*k,a.z*k};}
inline float dot(Vec3 a,Vec3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline Vec3 cross(Vec3 a,Vec3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline Vec3 unit(Vec3 a){return a*(1.0f/std::sqrt(std::max(dot(a,a),1e-12f)));}
inline float clamp(float x,float a,float b){return std::max(a,std::min(x,b));}
inline Vec3 mix(Vec3 a,Vec3 b,float t){return a*(1-t)+b*t;}
struct Face {std::vector<Vec3> vertices; Vec3 normal; int kind;};
inline Vec3 ring(float radius,float y,int i,int count)
{
    float a=2*pi*static_cast<float>(i)/static_cast<float>(count);
    return {radius*std::cos(a),y,radius*std::sin(a)};
}
inline void addFace(std::vector<Face>& faces,std::vector<Vec3> vertices,int kind)
{
    Vec3 n=unit(cross(vertices[1]-vertices[0],vertices[2]-vertices[0])), center={0,0,0};
    for(Vec3 p:vertices) center=center+p;
    // 原点在模型内部，用来统一外法线和顶点绕序。
    if(dot(n,center)<0){std::reverse(vertices.begin(),vertices.end()); n=-n;}
    faces.push_back({vertices,n,kind});
}
inline std::vector<Face> makeDiamond()
{
    std::vector<Face> faces;
    std::vector<Vec3> table;
    for(int i=0;i<8;++i) table.push_back(ring(0.49f,0.62f,i,8));
    addFace(faces,table,0);
    // 台面 1 面、冠部 24 面、腰棱 16 面、亭部 16 面，共 57 面。
    for(int i=0;i<8;++i){
        Vec3 a=ring(0.49f,0.62f,i,8),b=ring(0.49f,0.62f,i+1,8);
        Vec3 u=ring(1,0.17f,2*i,16),v=ring(1,0.17f,2*i+1,16),w=ring(1,0.17f,2*i+2,16);
        addFace(faces,{a,u,v},1); addFace(faces,{a,v,b},1); addFace(faces,{b,v,w},1);
    }
    for(int i=0;i<16;++i){
        Vec3 a=ring(1,0.17f,i,16),b=ring(1,0.17f,i+1,16);
        Vec3 c=ring(1,0.10f,i,16),d=ring(1,0.10f,i+1,16);
        addFace(faces,{a,b,d,c},2); addFace(faces,{c,d,{0,-1.18f,0}},3);
    }
    return faces;
}
inline Vec3 rotate(Vec3 p,float pitch,float yaw)
{
    float a=yaw*pi/180,b=pitch*pi/180;
    Vec3 q={std::cos(a)*p.x+std::sin(a)*p.z,p.y,-std::sin(a)*p.x+std::cos(a)*p.z};
    return {q.x,std::cos(b)*q.y-std::sin(b)*q.z,std::sin(b)*q.y+std::cos(b)*q.z};
}
// 程序生成的摄影棚环境：背景、柔光箱、冷暖补光和窄灯带。
inline Vec3 environment(Vec3 direction)
{
    Vec3 d=unit(direction);
    Vec3 c=mix({0.004f,0.009f,0.018f},{0.045f,0.075f,0.11f},clamp(d.y*0.5f+0.5f,0,1));
    const Vec3 lights[]={{-0.65f,0.65f,0.40f},{0.72f,0.32f,0.5f},{0.15f,0.90f,-0.42f},{-0.40f,-0.45f,-0.78f}};
    const Vec3 colors[]={{1,0.98f,0.93f},{0.60f,0.86f,1},{0.9f,0.95f,1},{0.65f,0.48f,0.92f}};
    for(int i=0;i<4;++i){
        float facing=std::max(0.0f,dot(d,unit(lights[i])));
        c=c+colors[i]*(3.5f*std::pow(facing,52.0f)+0.06f*std::pow(facing,5.0f));
    }
    float strip=std::exp(-std::pow((d.x+0.22f)/0.065f,2.0f))*clamp((d.y+0.15f)*2,0,1);
    const float azimuth=std::atan2(d.z,d.x);
    const float panels=std::pow(std::max(0.0f,std::cos(azimuth*5+0.6f)),16.0f);
    c=c+Vec3{0.90f,0.96f,1}*(panels*2.5f);
    return c+Vec3{0.85f,0.94f,1}*(strip*2.8f);
}
inline Vec3 refract(Vec3 incident,Vec3 normal,float eta)
{
    float cosine=-dot(normal,incident),k=1-eta*eta*(1-cosine*cosine);
    return k>0 ? incident*eta+normal*(eta*cosine-std::sqrt(k)) : incident-normal*(2*dot(normal,incident));
}
struct Material{Vec3 color;float alpha;};
inline Material shade(Vec3 point,Vec3 outward,int kind)
{
    Vec3 view=unit(-point);
    bool front=dot(outward,view)>0;
    Vec3 n=front?outward:-outward;
    float cosine=clamp(dot(n,view),0,1);
    float fresnel=0.172f+0.828f*std::pow(1-cosine,5.0f);
    Vec3 reflected=n*(2*dot(n,view))-view;
    Vec3 transmission=refract(-view,n,1.0f/2.42f);
    // RGB 略微偏移采样方向，近似色散；内部反射同样为视觉近似。
    Vec3 red=environment(transmission+Vec3{0.026f,0,0});
    Vec3 green=environment(transmission),blue=environment(transmission-Vec3{0.026f,0,0});
    Vec3 inside={red.x,green.y,blue.z};
    Vec3 bounce=environment(transmission-n*(2*dot(transmission,n)));
    Vec3 c=inside*0.12f+bounce*0.55f+environment(reflected)*(0.85f+0.85f*fresnel);
    if(kind==2)c=c*1.15f;
    c={clamp(c.x*1.35f,0,1),clamp(c.y*1.35f,0,1),clamp(c.z*1.35f,0,1)};
    return {c,front?0.76f+fresnel*0.20f:0.16f+fresnel*0.12f};
}
inline void draw(const std::vector<Face>& mesh,float pitch,float yaw,float distance,bool wire)
{
    struct DrawFace{std::vector<Vec3> vertices;Vec3 normal;float depth;int kind;};
    std::vector<DrawFace> faces;
    for(const Face& f:mesh){
        DrawFace tf={{},rotate(f.normal,pitch,yaw),0,f.kind};
        for(Vec3 p:f.vertices){
            Vec3 q=rotate(p,pitch,yaw)+Vec3{0,0.12f,-distance};
            tf.vertices.push_back(q);tf.depth+=q.z;
        }
        tf.depth/=static_cast<float>(tf.vertices.size()); faces.push_back(tf);
    }
    // 透明面从远到近混合，关闭深度写入，避免后层被前层挡掉。
    std::stable_sort(faces.begin(),faces.end(),[](const DrawFace& a,const DrawFace& b){return a.depth<b.depth;});
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);
    for(const DrawFace& f:faces){
        glBegin(GL_POLYGON);
        for(Vec3 p:f.vertices){
            Material m=shade(p,f.normal,f.kind);
            glColor4f(m.color.x,m.color.y,m.color.z,m.alpha);glVertex3f(p.x,p.y,p.z);
        }
        glEnd();
        bool front=dot(f.normal,-f.vertices[0])>0;
        glColor4f(0.72f,0.91f,1,wire?0.65f:(front?0.16f:0.035f));
        glBegin(GL_LINE_LOOP);
        for(Vec3 p:f.vertices)glVertex3f(p.x,p.y,p.z);
        glEnd();
    }
    // 在冠部朝向灯光的顶点上绘制很小的十字高光。
    glBlendFunc(GL_SRC_ALPHA,GL_ONE);
    for(int i=0;i<8;++i){
        Vec3 p=rotate(ring(0.49f,0.62f,i,8),pitch,yaw)+Vec3{0,0.12f,-distance};
        Vec3 n=rotate(unit(ring(1,0.7f,i,8)),pitch,yaw);
        float strength=std::pow(std::max(0.0f,dot(n,unit(Vec3{-0.5f,0.8f,1}))),18.0f);
        if(dot(n,-p)<=0 || strength<0.08f)continue;
        float length=0.035f+strength*0.16f,thickness=0.006f;
        for(int axis=0;axis<2;++axis){
            glBegin(GL_TRIANGLE_FAN);
            glColor4f(1,1,1,strength);glVertex3f(p.x,p.y,p.z);
            glColor4f(0.65f,0.85f,1,0);
            float x=axis==0?length:thickness,y=axis==0?thickness:length;
            glVertex3f(p.x-x,p.y,p.z);glVertex3f(p.x,p.y+y,p.z);
            glVertex3f(p.x+x,p.y,p.z);glVertex3f(p.x,p.y-y,p.z);glVertex3f(p.x-x,p.y,p.z);
            glEnd();
        }
    }
    glDepthMask(GL_TRUE);glDisable(GL_BLEND);
}
} // namespace diamond
