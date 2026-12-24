#include "render.hpp"
#include <iostream>
#include <optional>

struct App {
    GLFWwindow* window=nullptr;
    float yaw=0,pitch=26*pi/180,distance=18,halfFovTangent=std::tan(21*pi/180);
    double time=0,lastTime=0,pressX=0,pressY=0,lastX=0,lastY=0;
    bool paused=false,lighting=true,textures=true,orbits=true,pressed=false,dragged=false;
    int selected=-1,width=1200,height=800,fbWidth=1200,fbHeight=800;
    Vec3 eye{},forward{},right{},up{},target{1,0,0};Mat4 vp;
    std::array<Vec3,3> positions{};
    const std::array<float,3> radii{1.30f,.86f,.32f};
    const std::array<std::string,3> names{"Sun","Earth","Moon"};
    const std::array<std::string,3> chineseNames{"太阳","地球","月球"};
    void update(){
        glfwGetWindowSize(window,&width,&height);glfwGetFramebufferSize(window,&fbWidth,&fbHeight);
        eye=target+Vec3{std::cos(pitch)*std::sin(yaw),std::sin(pitch),std::cos(pitch)*std::cos(yaw)}*distance;
        forward=unit(target-eye);right=unit(cross(forward,{0,1,0}));up=cross(right,forward);
        float aspect=float(std::max(fbWidth,1))/std::max(fbHeight,1);
        halfFovTangent=std::tan(21*pi/180)*std::max(1.0f,1.5f/aspect);
        vp=perspective(2*std::atan(halfFovTangent),aspect,.1f,100)*lookAt(eye,target);
        float a=.32f+float(time)*.13f,m=.15f+float(time)*.60f;
        positions[0]={};positions[1]={5.2f*std::cos(a),0,5.2f*std::sin(a)};
        positions[2]=positions[1]+Vec3{1.65f*std::cos(m),.14f*std::sin(m),1.65f*std::sin(m)};
    }
    struct Screen {float x,y,radius;};
    std::optional<Screen> project(Vec3 p,float radius=0)const{
        auto c=transform(vp,p),edge=transform(vp,p+right*radius);
        if(c[3]<=0||c[2]<-c[3]||c[2]>c[3])return {};
        float x=c[0]/c[3];return Screen{(x+1)*width/2,(1-c[1]/c[3])*height/2,std::abs(edge[0]/edge[3]-x)*width/2};
    }
    void title(){
        std::string s="Solar Lab 2 | "+(selected<0?std::string("Sun - Earth - Moon"):names[selected]+" / "+chineseNames[selected]);
        s+=paused?" | Paused":" | Running";glfwSetWindowTitle(window,s.c_str());
    }
    void reset(){yaw=0;pitch=26*pi/180;distance=18;time=0;paused=true;lighting=textures=orbits=true;selected=-1;title();}
    void pick(double x,double y){
        update();float nx=float(2*x/std::max(width,1)-1),ny=float(1-2*y/std::max(height,1));
        float tangent=halfFovTangent,aspect=float(std::max(fbWidth,1))/std::max(fbHeight,1);
        Vec3 ray=unit(forward+right*(nx*aspect*tangent)+up*(ny*tangent));
        float nearest=std::numeric_limits<float>::infinity();selected=-1;
        for(int i=0;i<3;++i){float t=intersectSphere(eye,ray,positions[i],radii[i]);if(t<nearest){nearest=t;selected=i;}}
        title();std::cout<<"Selected: "<<(selected<0?"none":names[selected])<<std::endl;
    }
    static App& get(GLFWwindow* w){return *static_cast<App*>(glfwGetWindowUserPointer(w));}
    void callbacks(){
        glfwSetWindowUserPointer(window,this);
        glfwSetKeyCallback(window,[](GLFWwindow* w,int key,int,int action,int){
            if(action!=GLFW_PRESS)return;
            auto& a=get(w);
            switch(key){
                case GLFW_KEY_ESCAPE:glfwSetWindowShouldClose(w,true);break;
                case GLFW_KEY_SPACE:a.paused=!a.paused;a.title();break;
                case GLFW_KEY_R:a.reset();break;
                case GLFW_KEY_L:a.lighting=!a.lighting;break;
                case GLFW_KEY_T:a.textures=!a.textures;break;
                case GLFW_KEY_O:a.orbits=!a.orbits;break;
            }
        });
        glfwSetMouseButtonCallback(window,[](GLFWwindow* w,int button,int action,int){
            if(button!=GLFW_MOUSE_BUTTON_LEFT)return;
            auto& a=get(w);double x,y;glfwGetCursorPos(w,&x,&y);
            if(action==GLFW_PRESS){a.pressed=true;a.dragged=false;a.pressX=a.lastX=x;a.pressY=a.lastY=y;}
            if(action==GLFW_RELEASE){if(a.pressed&&!a.dragged)a.pick(x,y);a.pressed=false;}
        });
        glfwSetCursorPosCallback(window,[](GLFWwindow* w,double x,double y){auto& a=get(w);
            if(a.pressed){if(std::hypot(x-a.pressX,y-a.pressY)>5)a.dragged=true;
                if(a.dragged){a.yaw-=float(x-a.lastX)*.006f;a.pitch=std::clamp(a.pitch+float(y-a.lastY)*.006f,-1.35f,1.35f);}}
            a.lastX=x;a.lastY=y;
        });
        glfwSetScrollCallback(window,[](GLFWwindow* w,double,double y){auto& a=get(w);a.distance=std::clamp(a.distance*std::exp(float(-y)*.10f),8.0f,34.0f);});
        glfwSetWindowFocusCallback(window,[](GLFWwindow* w,int focused){if(!focused)get(w).pressed=false;});
    }

};

fs::path assets(int argc,char** argv){
    if(argc==3&&std::string(argv[1])=="--assets")return fs::absolute(argv[2]);
    if(argc!=1)throw std::runtime_error("Usage: solar_lab2 [--assets <directory>]");
    std::error_code error;auto executable=fs::read_symlink("/proc/self/exe",error);
    if(error)executable=fs::absolute(argv[0]);
    for(auto candidate:{executable.parent_path(),fs::current_path(),fs::path(SOLAR_SOURCE_DIR)})
        if(fs::exists(candidate/"shaders/planet.vert")&&fs::exists(candidate/"textures/sun.bmp"))return candidate;
    throw std::runtime_error("Assets not found. Keep shaders/ and textures/ beside solar_lab2.");
}
void run(App& app,const fs::path& root){
    auto shader=[&](const char* n){return root/"shaders"/n;};
    Program planet(shader("planet.vert"),shader("planet.frag")),flat(shader("flat.vert"),shader("flat.frag")),
        sky(shader("screen.vert"),shader("sky.frag")),glow(shader("screen.vert"),shader("glow.frag"));
    Texture sun(root/"textures/sun.bmp"),earth(root/"textures/earth.bmp"),moon(root/"textures/moon.bmp");
    const Texture* maps[]={&sun,&earth,&moon};Mesh sphere,circle,screen;sphere.sphere();circle.circle();
    app.callbacks();app.title();app.lastTime=glfwGetTime();
    std::cout<<"OpenGL: "<<glGetString(GL_VERSION)<<"\nRenderer: "<<glGetString(GL_RENDERER)<<"\nAssets: "<<root<<std::endl;
    while(!glfwWindowShouldClose(app.window)){
        double now=glfwGetTime(),dt=std::min(now-app.lastTime,.1);app.lastTime=now;
        if(!app.paused)app.time+=dt;
        app.update();
        if(app.fbWidth<=0||app.fbHeight<=0){glfwWaitEventsTimeout(.1);continue;}
        glViewport(0,0,app.fbWidth,app.fbHeight);glDepthMask(GL_TRUE);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        glDisable(GL_DEPTH_TEST);glDisable(GL_BLEND);glDisable(GL_CULL_FACE);
        sky.use();sky.pair("resolution",float(app.fbWidth),float(app.fbHeight));glapi::BindVertexArray(screen.vao);glDrawArrays(GL_TRIANGLES,0,3);
        if(auto s=app.project({},app.radii[0])){
            glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE);
            glow.use();glow.pair("sunPixel",s->x*app.fbWidth/app.width,(app.height-s->y)*app.fbHeight/app.height);
            glow.set("sunRadius",s->radius*app.fbWidth/app.width);glDrawArrays(GL_TRIANGLES,0,3);
        }
        glEnable(GL_DEPTH_TEST);glEnable(GL_CULL_FACE);glCullFace(GL_BACK);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        if(app.orbits){
            glDepthMask(GL_FALSE);flat.use();flat.set("transform",app.vp*scale(5.2f));flat.color(.20f,.38f,.49f,.55f);circle.draw(GL_LINE_LOOP);
            flat.set("transform",app.vp*translate(app.positions[1])*rotateX(-std::atan(.14f/1.65f))*scale(1.65f));
            flat.color(.28f,.43f,.50f,.6f);circle.draw(GL_LINE_LOOP);glDepthMask(GL_TRUE);
        }
        glDisable(GL_BLEND);planet.use();planet.set("viewProjection",app.vp);planet.set("cameraPosition",app.eye);
        planet.set("surfaceMap",0);planet.set("lightingEnabled",int(app.lighting));planet.set("textureEnabled",int(app.textures));
        for(int i=0;i<3;++i){
            float spin=i==0?float(app.time)*.12f:i==1?float(app.time)*1.3f+1.1f:-.15f-float(app.time)*.6f;
            Mat4 model=translate(app.positions[i])*rotateZ(i==1?-23.4f*pi/180:0)*rotateY(spin)*scale(app.radii[i]);
            planet.set("model",model);planet.set("body",i);planet.set("selected",int(app.selected==i));maps[i]->bind();sphere.draw();
        }
        glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE);glDepthMask(GL_FALSE);
        planet.set("body",3);planet.set("model",translate(app.positions[1])*scale(app.radii[1]*1.025f));sphere.draw();
        glDepthMask(GL_TRUE);
        GLenum error=glGetError();if(error!=GL_NO_ERROR)throw std::runtime_error("OpenGL error: "+std::to_string(error));
        glfwSwapBuffers(app.window);
        // 暂停时保留窗口、输入事件响应，降低空闲 CPU 占用。
        if(app.paused)glfwWaitEvents();else glfwPollEvents();
    }
}
int main(int argc,char** argv){
    glfwSetErrorCallback([](int code,const char* message){std::cerr<<"GLFW "<<code<<": "<<message<<'\n';});
    if(!glfwInit()){std::cerr<<"GLFW initialization failed. A graphical desktop is required.\n";return 1;}
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT,GL_TRUE);
    glfwWindowHint(GLFW_SAMPLES,4);glfwWindowHint(GLFW_DEPTH_BITS,24);
    App app;app.window=glfwCreateWindow(1200,800,"Solar Lab 2",nullptr,nullptr);
    if(!app.window){glfwTerminate();return 1;}
    glfwSetWindowSizeLimits(app.window,720,480,GLFW_DONT_CARE,GLFW_DONT_CARE);
    glfwMakeContextCurrent(app.window);glfwSwapInterval(1);int result=0;
    try{glapi::load();run(app,assets(argc,argv));}catch(const std::exception& e){std::cerr<<"Error: "<<e.what()<<std::endl;result=1;}
    glfwDestroyWindow(app.window);glfwTerminate();return result;
}
