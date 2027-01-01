#pragma once
#include <windows.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <cmath>
namespace reef {
class HarborOffice {
    GLUquadric* q=nullptr;
    GLuint grain=0;

    // [F2] المكتب مستقل عن كلاس الميناء. مكان الباب في العالم قرب (-4.38, 4)
    bool open=false;
    double door=0;
    // [F2] تحديد اللون والشفافية
    static void color(int c,double alpha=1){
        glColor4d(((c>>16)&255)/255.,((c>>8)&255)/255.,(c&255)/255.,alpha);
    }
    // [F2] حفظ المحاور ونقل القطعة
    static void at(double a,double b,double c){glPushMatrix();glTranslated(a,b,c);}
    // [F2] استعادة المحاور
    static void end(){glPopMatrix();}
    // [F2] رسم الكرة والشكل البيضوي
    void ball(double a,double b,double c,double w,double h,double d,int col,double opacity=1){
        at(a,b,c);color(col,opacity);glScaled(w,h,d);
        gluSphere(q,1,24,16);end();
    }
    // [F2] رسم أوجه الصندوق وإكسائها
    void box(double a,double b,double c,double w,double h,double d,int col,bool textured=false){
        at(a,b,c);glScaled(w/2,h/2,d/2);color(col);
        if(textured){glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,grain);}
        for(int i=0;i<6;i++){
            glPushMatrix();
            if(i<4)glRotated(i*90,0,1,0);else glRotated(i==4?90:-90,1,0,0);
            glBegin(GL_QUADS);glNormal3d(0,0,1);
            glTexCoord2d(0,0);glVertex3d(-1,-1,1);
            glTexCoord2d(1,0);glVertex3d(1,-1,1);
            glTexCoord2d(1,1);glVertex3d(1,1,1);
            glTexCoord2d(0,1);glVertex3d(-1,1,1);
            glEnd();glPopMatrix();
        }
        if(textured)glDisable(GL_TEXTURE_2D);
        end();
    }
    // [F2] رسم مكتب الميناء
    void office(bool glass){
        at(-6.5,0,4);
        // [F2] رسم زجاج النافذة
        if(glass){
            color(0x81edff,.32);glNormal3d(0,0,1);glBegin(GL_QUADS);
            glVertex3d(-1.5,1.36,1.6);glVertex3d(1.5,1.36,1.6);
            glVertex3d(1.5,2.34,1.6);glVertex3d(-1.5,2.34,1.6);glEnd();
            end();return;
        }
        box(0,1.55,-1.6,4,3.1,.14,0x197c85,true);
        box(-2,1.55,0,.14,3.1,3.2,0x187687,true);
        box(0,.68,1.6,4,1.36,.15,0x1b979a,true);
        box(0,2.72,1.6,4,.76,.15,0x1b979a,true);
        for(int j=-1;j<=1;j+=2){
            box(j*1.75,1.85,1.6,.5,1,.15,0xffebbd);
            box(2,1.55,j*1.15,.14,3.1,.9,0x18828a);
            box(j*.57,1.85,1.62,.06,1,.08,0xffebbd);
        }
        box(2,2.77,0,.16,.66,1.4,0xffebbd);
        // [F2] إزاحة الباب المنزلق
        box(2.12,1.2,-1.48*door,.09,2.4,1.4,0xe85237,true);
        ball(2.2,1.15,.5-1.48*door,.075,.075,.075,0xffdc55);
        box(0,3.16,0,4.6,.2,3.8,0x153950);
        for(int j=0;j<12;j++)box(-2.2+.4*j,3.35,0,.4,.21,4,j%2?0xffdb9a:0xe74c39);
        // [F2] رسم الأثاث والشاشة والخريطة
        box(-1,.52,-.65,1.65,1,.72,0x694331,true);
        box(-1,1.08,-.65,1.8,.12,.87,0xffca7f);
        box(-1,1.52,-.78,.85,.7,.13,0x183852);
        box(-1,1.53,-.7,.74,.57,.04,0x57d8c0);
        box(-1,.4,.4,.65,.8,.65,0xe4553d);
        box(-1,1,.72,.65,.7,.12,0xff8745);
        box(.66,1.8,-1.5,1.28,1,.06,0xffe6a3);
        for(int i=0;i<9;i++)ball(.18+i*.12,1.8+.23*sin(i),-1.45,.055,.055,.03,0x116c79);
        end();
    }
public:
    // [F2] توليد خامة الخشب
    void init(){
        q=gluNewQuadric();
        unsigned char pixels[128][128];
        for(int j=0;j<128;j++)for(int i=0;i<128;i++)
            pixels[j][i]=(unsigned char)(225+14*sin(.65*j+2*sin(i*.1))+(i*13+j*7+i*j)%16);
        glGenTextures(1,&grain);glBindTexture(GL_TEXTURE_2D,grain);
        glTexImage2D(GL_TEXTURE_2D,0,GL_LUMINANCE,128,128,0,GL_LUMINANCE,GL_UNSIGNED_BYTE,pixels);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glBindTexture(GL_TEXTURE_2D,0);
    }
    // [F2] تحرير موارد الرسم
    void release(){gluDeleteQuadric(q);q=nullptr;glDeleteTextures(1,&grain);}

    // [F2] استدعي هذا التابع مرة واحدة عند ضغط E ومرري إحداثيات اللاعب
    void toggleDoor(double x,double z){
        if(!open || fabs(x+4.38)>.42 || fabs(z-4)>1.85) open=!open;
    }
    // [F2] تحديث حركة الباب بالثواني
    void update(double dt){
        door+=open?dt*1.6:-dt*1.6;
        if(door>1)door=1;
        if(door<0)door=0;
    }
    // [F2] اختبار الجدران والباب والأثاث قبل نقل اللاعب
    bool blocked(double a,double c)const{
        if(a> -8.85&&a< -4.16){
            if(a< -8.15||fabs(c-4)>1.25)return true;
            if(a> -4.85&&(fabs(c-4)>.42||door<.98))return true;
            // [F2] منع اختراق الأثاث
            if(a< -6.38&&c<5.1)return true;
        }
        return false;
    }

    // [F2] بعد تفعيل OpenGL استدعي init مرة، ثم draw بكل إطار وrelease قبل الإغلاق
    // [F2] اضبطي الكاميرا والإضاءة في مشروعك قبل الرسم
    void draw(){
        glPushAttrib(GL_ALL_ATTRIB_BITS);
        glEnable(GL_DEPTH_TEST);glEnable(GL_NORMALIZE);
        glDisable(GL_TEXTURE_2D);glDisable(GL_CULL_FACE);
        glEnable(GL_COLOR_MATERIAL);
        glColorMaterial(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE);
        office(false);
        glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);office(true);glDepthMask(GL_TRUE);
        glPopAttrib();
    }
};
}
