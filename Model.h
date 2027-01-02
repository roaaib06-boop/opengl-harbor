#pragma once
#include <string>
#include <filesystem>
#include <fstream>
#include <vector>
#include <cmath>
#include <windows.h>
#include <GL/gl.h>
namespace reef {
// [F2] دعم الموديلين المرفقين: شبكة واحدة ومادة واحدة وصورة BMP
class Model {
    struct Point {
        double x,y,z;
        Point operator-(Point b)const{return {x-b.x,y-b.y,z-b.z};}
    };
    struct UV {float u,v;};
    struct Face {unsigned short a,b,c; Point n;};
    std::vector<Point> vertices;
    std::vector<UV> uv;
    std::vector<Face> faces;
    std::string bitmap;
    GLuint texture=0;
    // 3DS uses little-endian fields on Windows x64.
    template<class T> static T read(std::ifstream& in){
        T value{};
        in.read(reinterpret_cast<char*>(&value),sizeof(value));
        return value;
    }
    static std::string name(std::ifstream& in){
        std::string value;
        if(!std::getline(in,value,'\0')||in.eof())return {};
        return value;
    }
    // [F2] قراءة أقسام الملف حسب رقم كل قسم وطوله
    bool chunks(std::ifstream& in,std::streamoff end,int depth=0){
        if(depth>10)return false;
        while(in && in.tellg()<end){
            std::streamoff start=in.tellg();
            auto id=read<unsigned short>(in);
            auto length=read<unsigned int>(in);
            auto next=start+length;
            if(!in||length<6||next>end)return false;
            switch(id){
            case 0x4000:
                if(name(in).empty())return false;
                [[fallthrough]];
            case 0x4d4d: case 0x3d3d: case 0x4100: case 0xafff: case 0xa200:
                if(!chunks(in,next,depth+1))return false;
                break;
            case 0xa300: bitmap=name(in);break;
            case 0x4110: // تحويل المحور العمودي من Z إلى Y
                if(!vertices.empty())return false;
                vertices.resize(read<unsigned short>(in));
                for(auto& p:vertices){
                    float x=read<float>(in), y=read<float>(in), z=read<float>(in);
                    p={x,z,-y};
                }
                break;
            case 0x4120: // فهارس رؤوس المثلثات
                if(!faces.empty())return false;
                faces.resize(read<unsigned short>(in));
                for(auto& f:faces){
                    f.a=read<unsigned short>(in);
                    f.b=read<unsigned short>(in);
                    f.c=read<unsigned short>(in);
                    read<unsigned short>(in); // edge flags
                }
                break;
            case 0x4140: // إحداثيات الإكساء
                uv.resize(read<unsigned short>(in));
                for(auto& p:uv){p.u=read<float>(in);p.v=read<float>(in);}
                break;
            }
            if(!in||in.tellg()>next)return false;
            in.seekg(next);
        }
        return in && in.tellg()==end;
    }
    bool loadBMP(const std::filesystem::path& path){
        std::ifstream in(path,std::ios::binary);
        if(read<unsigned short>(in)!=0x4d42)return false;
        in.seekg(10);
        auto offset=read<unsigned int>(in);
        if(read<unsigned int>(in)!=40||read<int>(in)!=128||read<int>(in)!=128||
           read<unsigned short>(in)!=1||read<unsigned short>(in)!=24||read<int>(in)!=0)return false;
        in.seekg(offset);
        std::vector<unsigned char> data(128*128*3);
        if(!in.read(reinterpret_cast<char*>(data.data()),data.size()))return false;
        for(size_t i=0;i<data.size();i+=3)std::swap(data[i],data[i+2]);
        glGenTextures(1,&texture);
        glBindTexture(GL_TEXTURE_2D,texture);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,128,128,0,GL_RGB,GL_UNSIGNED_BYTE,data.data());
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glBindTexture(GL_TEXTURE_2D,0);
        return texture!=0;
    }
public:
    void release(){
        if(texture)glDeleteTextures(1,&texture);
        texture=0;
    }
    bool load(const std::filesystem::path& path){
        release();vertices.clear();faces.clear();uv.clear();bitmap.clear();
        std::ifstream in(path,std::ios::binary|std::ios::ate);
        auto end=in.tellg();
        in.seekg(0);
        if(end<=0||end>4000000||!chunks(in,end)||faces.empty()||uv.size()!=vertices.size())return false;
        if(bitmap!="Boat.bmp" && bitmap!="Sub.bmp")return false;
        for(auto& f:faces){
            if(f.a>=vertices.size()||f.b>=vertices.size()||f.c>=vertices.size())return false;
            Point u=vertices[f.b]-vertices[f.a],v=vertices[f.c]-vertices[f.a];
            Point n={u.y*v.z-u.z*v.y,u.z*v.x-u.x*v.z,u.x*v.y-u.y*v.x};
            double len=std::sqrt(n.x*n.x+n.y*n.y+n.z*n.z);
            if(len<1e-12||!std::isfinite(len))return false;
            f.n={n.x/len,n.y/len,n.z/len};
        }
        return loadBMP(path.parent_path()/bitmap);
    }
    bool draw()const{
        if(!texture)return false;
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D,texture);
        glColor4d(1,1,1,1);
        glBegin(GL_TRIANGLES);
        for(const auto& f:faces){
            glNormal3d(f.n.x,f.n.y,f.n.z);
            for(auto i:{f.a,f.b,f.c}){
                glTexCoord2d(uv[i].u,uv[i].v);
                glVertex3d(vertices[i].x,vertices[i].y,vertices[i].z);
            }
        }
        glEnd();
        glBindTexture(GL_TEXTURE_2D,0);
        glDisable(GL_TEXTURE_2D);
        return true;
    }
};
}
