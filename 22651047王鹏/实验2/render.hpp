#pragma once
#include "gl_api.hpp"
#include "math.hpp"
#include <filesystem>
#include <fstream>
#include <vector>
#include <cstdint>
#include <iterator>
#include <utility>
namespace fs=std::filesystem;
using namespace math;

inline std::string readText(const fs::path& path){
    std::ifstream in(path);if(!in)throw std::runtime_error("Cannot read: "+path.string());
    return {std::istreambuf_iterator<char>(in),{}};
}
struct Program {
    GLuint id=0;
    Program(const fs::path& vertex,const fs::path& fragment){
        auto compile=[](const fs::path& path,GLenum type){
            auto source=readText(path);const char* data=source.c_str();
            GLuint shader=glapi::CreateShader(type);glapi::ShaderSource(shader,1,&data,nullptr);glapi::CompileShader(shader);
            GLint ok;glapi::GetShaderiv(shader,GL_COMPILE_STATUS,&ok);
            if(!ok){char log[4096]{};glapi::GetShaderInfoLog(shader,sizeof(log),nullptr,log);glapi::DeleteShader(shader);throw std::runtime_error(path.string()+": "+log);}
            return shader;
        };
        GLuint v=compile(vertex,GL_VERTEX_SHADER),f=0;
        try{f=compile(fragment,GL_FRAGMENT_SHADER);}catch(...){glapi::DeleteShader(v);throw;}
        id=glapi::CreateProgram();glapi::AttachShader(id,v);glapi::AttachShader(id,f);glapi::LinkProgram(id);
        glapi::DeleteShader(v);glapi::DeleteShader(f);
        GLint ok;glapi::GetProgramiv(id,GL_LINK_STATUS,&ok);
        if(!ok){char log[4096]{};glapi::GetProgramInfoLog(id,sizeof(log),nullptr,log);glapi::DeleteProgram(id);id=0;throw std::runtime_error(std::string("Shader link: ")+log);}
    }
    ~Program(){if(id)glapi::DeleteProgram(id);}
    Program(const Program&)=delete;Program& operator=(const Program&)=delete;
    void use()const{glapi::UseProgram(id);}
    GLint location(const char* n)const{return glapi::GetUniformLocation(id,n);}
    void set(const char* n,int v)const{glapi::Uniform1i(location(n),v);}
    void set(const char* n,float v)const{glapi::Uniform1f(location(n),v);}
    void set(const char* n,Vec3 v)const{glapi::Uniform3f(location(n),v.x,v.y,v.z);}
    void set(const char* n,const Mat4& v)const{glapi::UniformMatrix4fv(location(n),1,GL_FALSE,v.v.data());}
    void pair(const char* n,float a,float b)const{glapi::Uniform2f(location(n),a,b);}
    void color(float r,float g,float b,float a)const{glapi::Uniform4f(location("color"),r,g,b,a);}
};
struct Texture {
    GLuint id=0;
    explicit Texture(const fs::path& path,bool srgb=true){
        std::ifstream in(path,std::ios::binary);if(!in)throw std::runtime_error("Missing texture: "+path.string());
        std::vector<unsigned char> file{std::istreambuf_iterator<char>(in),{}};
        auto u16=[&](size_t o){return unsigned(file.at(o))|(unsigned(file.at(o+1))<<8);};
        auto u32=[&](size_t o){return uint32_t(u16(o))|(uint32_t(u16(o+2))<<16);};
        if(file.size()<54||file[0]!='B'||file[1]!='M'||u32(14)<40||u16(26)!=1||u16(28)!=24||u32(30)!=0)
            throw std::runtime_error("Expected uncompressed 24-bit BMP: "+path.string());
        int32_t w=int32_t(u32(18)),signedH=int32_t(u32(22));
        if(w<=0||w>8192||signedH==0||signedH>8192||signedH< -8192)throw std::runtime_error("Invalid BMP dimensions");
        int h=std::abs(signedH);size_t stride=(size_t(w)*3+3)&~size_t(3),offset=u32(10);
        if(offset<54||offset>file.size()||stride*size_t(h)>file.size()-offset)throw std::runtime_error("Truncated BMP: "+path.string());
        std::vector<unsigned char> pixels(size_t(w)*h*3);
        for(int y=0;y<h;++y){size_t row=offset+size_t(signedH>0?y:h-1-y)*stride;
            for(int x=0;x<w;++x)for(int c=0;c<3;++c)pixels[(size_t(y)*w+x)*3+c]=file[row+size_t(x)*3+2-c];}
        glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);glPixelStorei(GL_UNPACK_ALIGNMENT,1);
        glTexImage2D(GL_TEXTURE_2D,0,srgb?GL_SRGB8:GL_RGB8,w,h,0,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,srgb?GL_REPEAT:GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,srgb?GL_LINEAR_MIPMAP_LINEAR:GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        if(srgb)glapi::GenerateMipmap(GL_TEXTURE_2D);
    }
    ~Texture(){if(id)glDeleteTextures(1,&id);}
    Texture(const Texture&)=delete;Texture& operator=(const Texture&)=delete;
    void bind()const{glapi::ActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,id);}
};
struct Mesh {
    GLuint vao=0,vbo=0,ebo=0;GLsizei count=0;bool indexed=false;
    Mesh(){glapi::GenVertexArrays(1,&vao);glapi::GenBuffers(1,&vbo);glapi::GenBuffers(1,&ebo);}
    ~Mesh(){glapi::DeleteBuffers(1,&ebo);glapi::DeleteBuffers(1,&vbo);glapi::DeleteVertexArrays(1,&vao);}
    Mesh(const Mesh&)=delete;Mesh& operator=(const Mesh&)=delete;
    void upload(const std::vector<float>& vertices,const std::vector<unsigned>& indices={}){
        indexed=!indices.empty();count=GLsizei(indexed?indices.size():vertices.size()/8);
        glapi::BindVertexArray(vao);glapi::BindBuffer(GL_ARRAY_BUFFER,vbo);
        glapi::BufferData(GL_ARRAY_BUFFER,GLsizeiptr(vertices.size()*sizeof(float)),vertices.data(),GL_STATIC_DRAW);
        if(indexed){glapi::BindBuffer(GL_ELEMENT_ARRAY_BUFFER,ebo);glapi::BufferData(GL_ELEMENT_ARRAY_BUFFER,GLsizeiptr(indices.size()*sizeof(unsigned)),indices.data(),GL_STATIC_DRAW);}
        const int sizes[3]={3,3,2};int offset=0;
        for(int i=0;i<3;++i){glapi::EnableVertexAttribArray(i);glapi::VertexAttribPointer(i,sizes[i],GL_FLOAT,GL_FALSE,8*sizeof(float),reinterpret_cast<void*>(size_t(offset)*sizeof(float)));offset+=sizes[i];}
    }
    void draw(GLenum mode=GL_TRIANGLES)const{glapi::BindVertexArray(vao);if(indexed)glDrawElements(mode,count,GL_UNSIGNED_INT,nullptr);else glDrawArrays(mode,0,count);}
    void sphere(){
        constexpr unsigned columns=96,rows=48;std::vector<float> v;std::vector<unsigned> e;
        for(unsigned y=0;y<=rows;++y)for(unsigned x=0;x<=columns;++x){
            float u=float(x)/columns,t=float(y)/rows;float a=u*2*pi,b=t*pi;
            Vec3 p{std::sin(b)*std::cos(a),std::cos(b),std::sin(b)*std::sin(a)};
            v.insert(v.end(),{p.x,p.y,p.z,p.x,p.y,p.z,u,1-t});
        }
        for(unsigned y=0;y<rows;++y)for(unsigned x=0;x<columns;++x){unsigned a=y*(columns+1)+x,b=a+columns+1;
            if(y>0)e.insert(e.end(),{a,a+1,b});
            if(y+1<rows)e.insert(e.end(),{a+1,b+1,b});
        }
        upload(v,e);
    }
    void circle(){std::vector<float> v;for(int i=0;i<256;++i){float a=2*pi*i/256;v.insert(v.end(),{std::cos(a),0,std::sin(a),0,1,0,0,0});}upload(v);}
};
