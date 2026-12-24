#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace math {
constexpr float pi=3.14159265358979323846f;
struct Vec3 { float x=0,y=0,z=0; };
inline Vec3 operator+(Vec3 a,Vec3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline Vec3 operator-(Vec3 a,Vec3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline Vec3 operator*(Vec3 a,float s){return {a.x*s,a.y*s,a.z*s};}
inline float dot(Vec3 a,Vec3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline Vec3 cross(Vec3 a,Vec3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline Vec3 unit(Vec3 a){float d=std::sqrt(dot(a,a));return d>1e-8f?a*(1/d):Vec3{};}
// 列主序矩阵，与 OpenGL 的 uniform 矩阵布局一致。
struct Mat4 {
    std::array<float,16> v{};
    static Mat4 identity(){Mat4 m; m.v[0]=m.v[5]=m.v[10]=m.v[15]=1; return m;}
};
inline Mat4 operator*(const Mat4& a,const Mat4& b){
    Mat4 c;
    for(int col=0;col<4;++col)for(int row=0;row<4;++row)for(int k=0;k<4;++k)
        c.v[col*4+row]+=a.v[k*4+row]*b.v[col*4+k];
    return c;
}
inline Mat4 translate(Vec3 p){Mat4 m=Mat4::identity();m.v[12]=p.x;m.v[13]=p.y;m.v[14]=p.z;return m;}
inline Mat4 scale(float s){Mat4 m=Mat4::identity();m.v[0]=m.v[5]=m.v[10]=s;return m;}
inline Mat4 rotateY(float a){Mat4 m=Mat4::identity();m.v[0]=m.v[10]=std::cos(a);m.v[8]=std::sin(a);m.v[2]=-std::sin(a);return m;}
inline Mat4 rotateZ(float a){Mat4 m=Mat4::identity();m.v[0]=m.v[5]=std::cos(a);m.v[1]=std::sin(a);m.v[4]=-std::sin(a);return m;}
inline Mat4 rotateX(float a){Mat4 m=Mat4::identity();m.v[5]=m.v[10]=std::cos(a);m.v[6]=std::sin(a);m.v[9]=-std::sin(a);return m;}
inline Mat4 perspective(float fov,float aspect,float nearPlane,float farPlane){
    Mat4 m;float f=1/std::tan(fov/2);
    m.v[0]=f/aspect;m.v[5]=f;m.v[10]=(farPlane+nearPlane)/(nearPlane-farPlane);
    m.v[11]=-1;m.v[14]=2*farPlane*nearPlane/(nearPlane-farPlane);return m;
}
inline Mat4 lookAt(Vec3 eye,Vec3 target){
    Vec3 f=unit(target-eye),r=unit(cross(f,{0,1,0})),u=cross(r,f);
    Mat4 m=Mat4::identity();
    m.v[0]=r.x;m.v[4]=r.y;m.v[8]=r.z;m.v[12]=-dot(r,eye);
    m.v[1]=u.x;m.v[5]=u.y;m.v[9]=u.z;m.v[13]=-dot(u,eye);
    m.v[2]=-f.x;m.v[6]=-f.y;m.v[10]=-f.z;m.v[14]=dot(f,eye);return m;
}
inline std::array<float,4> transform(const Mat4& m,Vec3 p){
    return {m.v[0]*p.x+m.v[4]*p.y+m.v[8]*p.z+m.v[12],
            m.v[1]*p.x+m.v[5]*p.y+m.v[9]*p.z+m.v[13],
            m.v[2]*p.x+m.v[6]*p.y+m.v[10]*p.z+m.v[14],
            m.v[3]*p.x+m.v[7]*p.y+m.v[11]*p.z+m.v[15]};
}
// 返回射线第一次进入球体的位置；重叠天体取最小正距离。
inline float intersectSphere(Vec3 origin,Vec3 direction,Vec3 center,float radius){
    Vec3 q=origin-center;float b=dot(q,direction),c=dot(q,q)-radius*radius;
    float d=b*b-c;if(d<0)return std::numeric_limits<float>::infinity();
    float t=-b-std::sqrt(d);if(t<0)t=-b+std::sqrt(d);
    return t>=0?t:std::numeric_limits<float>::infinity();
}
} // namespace math
