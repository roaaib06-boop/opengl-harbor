#pragma once
#include <windows.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <cmath>
namespace reef {
class Zone {
    GLUquadric* q=nullptr;
    GLuint grain=0;
    double t=0,x=0,z=20,yaw=0,pitch=-.12;
    int mode=2;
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
    // [F2] رسم الأسطوانة والمخروط
    void tube(double a,double b,double c,double r,double top,double h,int col){
        at(a,b,c);color(col);glRotated(-90,1,0,0);
        gluCylinder(q,r,top,h,28,1);
        if(top>0){glTranslated(0,0,h);gluDisk(q,0,top,28,1);glTranslated(0,0,-h);}
        glRotated(180,1,0,0);gluDisk(q,0,r,28,1);end();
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
    // [F2] تعديل زاوية النظر
    void look(double dx,double dy){
        yaw+=dx; pitch+=dy;
        if(pitch>1.3)pitch=1.3;
        if(pitch< -1.3)pitch=-1.3;
    }
    // [F2] ضبط الإضاءة والضباب
    void lighting(){
        glEnable(GL_DEPTH_TEST);glEnable(GL_NORMALIZE);
        glDisable(GL_TEXTURE_2D);glDisable(GL_CULL_FACE);
        glEnable(GL_COLOR_MATERIAL);glColorMaterial(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE);
        glEnable(GL_LIGHTING);glEnable(GL_LIGHT0);
        GLfloat sun[]={-.4f,1,.6f,0},ambient[]={.43f,.52f,.58f,1},white[]={.82f,.84f,.8f,1};
        glLightfv(GL_LIGHT0,GL_POSITION,sun);
        glLightfv(GL_LIGHT0,GL_DIFFUSE,white);
        glLightModelfv(GL_LIGHT_MODEL_AMBIENT,ambient);
        GLfloat sea[]={.035f,.37f,.49f,1};
        glEnable(GL_FOG);glFogi(GL_FOG_MODE,GL_LINEAR);
        glFogfv(GL_FOG_COLOR,sea);glFogf(GL_FOG_START,12);glFogf(GL_FOG_END,56);
    }
    // [F2] رسم الفقاعات الشفافة
    void bubbles(){
        glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        for(int i=0;i<55;i++){
            double a=(i*17%37)-18+sin(t+i)*.35;
            double b=fmod(i*3.71+t*.85,15.);
            double c=(i*23%29)-16;
            double r=.05+.025*(i%5);
            ball(a,b,c,r,r,r,0x9cefff,.23);
            ball(a-r*.35,b+r*.5,c+r*.7,r*.21,r*.21,r*.21,0xffffff,.8);
        }
        glDepthMask(GL_TRUE);glDisable(GL_BLEND);
    }
    // [F2] ضبط حالة المصابيح والباب والحركة
    bool lamps=true,open=false,paused=false;
    double door=0,clockSea=0,speed=1;
    // [F2] رسم عمود الرسو والمصباح
    void post(double a,double c,bool lit){
        tube(a,-4,c,.19,.16,4.96,0x684338);
        tube(a,.61,c,.18,.18,.15,0xffdb91);
        tube(a,.96,c,.21,.21,.09,0x183950);
        if(lit){
            if(lamps)glDisable(GL_LIGHTING);
            ball(a,1.22,c,.16,.22,.16,lamps?0xffda73:0x54677a);
            glEnable(GL_LIGHTING);
            tube(a,1.41,c,.23,.04,.16,0x174357);
        }
    }
    // [F2] رسم المرسى الخشبي
    void pier(){
        // [F2] رسم مدخل المرسى وأرصفة الرسو
        for(int i=0;i<30;i++)box(0,-.16,6.25+i*.5,6,.32,.49,i%3?0xcb884c:0xe6a45f,true);
        for(int i=0;i<48;i++)box(-11.75+i*.5,-.16,4,.49,.32,4,i%3?0xcd8c55:0xe5a567,true);
        for(int side=-1;side<=1;side+=2){
            for(int i=0;i<16;i++)box(side*10,-.16,1.75-i*.5,3,.32,.49,i%2?0xd09054:0xedb677,true);
            for(int i=0;i<=5;i++){
                double z0=6+i*3;
                post(side*2.9,z0,i%2==0);
                // [F2] رسم انحناء الحبل
                if(i<5)for(int j=0;j<20;j++){
                    double u=j/20.;
                    box(side*2.9,.78-.33*sin(3.14159*u),z0+3*u,.065,.065,.17,0xf5d699);
                }
            }
            for(int i=0;i<=2;i++){
                post(side*11.4,1.8-3.8*i,true);
                post(side*8.6,1.8-3.8*i,false);
            }
        }
        // [F2] رسم صناديق الشحن
        for(int i=0;i<3;i++){
            at(5+i%2*1.25,.57+(i/2)*1.14,3);
            box(0,0,0,1.14,1.14,1.14,0xcf7741,true);
            for(int j=-1;j<=1;j+=2)box(j*.36,0,0,.09,1.16,1.16,0x315064);
            end();
        }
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
    // [F2] تخزين موقع المركبة واتجاهها
    struct Pose {double a,b,c,angle;};
    // [F2] حساب مسار القارب والغواصة
    Pose vessel(bool sub)const{
        double u=clockSea*(sub?-.42:.29)+(sub?2.7:0);
        double rx=sub?8:16,rz=sub?2:5;
        // [F2] حساب المماس لتوجيه المركبة
        double dx=-rx*sin(u),dz=rz*cos(u);
        if(sub){dx=-dx;dz=-dz;}
        return {rx*cos(u),(sub?-.75:.36)+.15*sin(3*u),-13+rz*sin(u),atan2(-dz,dx)};
    }
    // [F2] تدوير المروحة
    void propeller(double rear){
        at(rear,0,0);glRotated(clockSea*660,1,0,0);
        for(int i=0;i<3;i++){
            glRotated(120,1,0,0);ball(0,.27,0,.07,.29,.12,0xffb43d);
        }
        end();
    }
    // [F2] رسم القارب السريع
    void boat(){
        ball(0,0,0,2.52,.62,1.04,0xe73926);
        ball(0,.25,0,2.48,.46,1.06,0xfff0cf);
        box(-.12,.62,0,3.55,.14,1.45,0xc58245,true);
        for(int j=-1;j<=1;j+=2){
            box(-.25,.78,j*.79,3.5,.19,.12,0x114264);
            box(-.9,1.15,j*.69,.09,1.2,.09,0xffeee0);
            ball(-.5,.23,j*1.01,.26,.26,.09,0x143d57);
            ball(-.5,.23,j*1.08,.18,.18,.04,0x72dbe6);
        }
        box(-.9,1.8,0,1.5,.12,1.8,0x10a4a7);
        box(-.57,.84,0,.56,.31,1.1,0x254967);
        box(-.86,1.13,0,.15,.57,1.1,0x254967);
        // [F2] رسم عدادات القيادة
        box(.67,.92,0,.35,.47,1.15,0x183750);
        for(int i=-1;i<=1;i++)ball(.48,1.04,i*.29,.04,.085,.085,i?0xffbe38:0x68fbd4);
        propeller(-2.51);
    }
    // [F2] رسم الغواصة والمنظار والزعانف
    void submarine(){
        ball(0,0,0,2.18,.88,.86,0xffac13);
        tube(0,.52,0,.55,.42,.67,0xeb6421);
        tube(0,1.19,0,.1,.1,.49,0x17425c);
        box(.13,1.66,0,.42,.2,.2,0x17425c);
        for(int side=-1;side<=1;side+=2){
            box(-1.57,0,side*.73,.73,.11,.73,0xde5529);
            for(int i=-1;i<=1;i++){
                double d=side*(i==0?.83:.76);
                ball(i*.84,0,d,.32,.32,.11,0x154764);
                ball(i*.84,0,d+side*.07,.236,.236,.09,0x56dbe5);
            }
        }
        propeller(-2.22);
    }
    // [F2] نقل المركبة وتدويرها على المسار
    void transport(bool sub){
        Pose p=vessel(sub);
        at(p.a,p.b,p.c);glRotated(p.angle*57.29578,0,1,0);
        if(sub)submarine();else boat();
        end();
    }
    // [F2] رسم المنارة
    void beacon(){
        at(10,0,4);
        for(int i=0;i<5;i++)tube(0,i*.92,0,1.26-.1*i,1.16-.1*i,.92,i%2?0xf04730:0xfff1cc);
        tube(0,4.6,0,1.04,1.04,.22,0x203d59);
        if(lamps)glDisable(GL_LIGHTING);
        tube(0,4.82,0,.63,.63,1.12,lamps?0xffe273:0x334052);
        glEnable(GL_LIGHTING);
        for(int i=0;i<6;i++){
            glRotated(60,0,1,0);tube(.65,4.82,0,.045,.045,1.12,0x1e3952);
        }
        tube(0,5.94,0,1.04,.08,.72,0xd63c2b);end();
    }
    // [F2] ضبط الإضاءة النقطية
    void pointLight(){
        if(!lamps){glDisable(GL_LIGHT1);return;}
        GLfloat pos[]={8,3,5,1},warm[]={1,.64f,.24f,1};
        glEnable(GL_LIGHT1);glLightfv(GL_LIGHT1,GL_POSITION,pos);
        glLightfv(GL_LIGHT1,GL_DIFFUSE,warm);
        glLightf(GL_LIGHT1,GL_QUADRATIC_ATTENUATION,.075f);
    }
    // [F2] اختيار وضع الكاميرا
    void camera(){
        // [F2] الدوران حول الميناء
        if(mode==2){
            double distance=27-9*sin(pitch);
            gluLookAt(distance*sin(yaw),10-8*sin(pitch),distance*cos(yaw)-3,0,0,-3,0,1,0);
        }else if(mode==3){
            // [F2] ربط كاميرا السائق بالقارب
            Pose p=vessel(false);
            gluLookAt(p.a,p.b+1.53,p.c,p.a+cos(p.angle-yaw),p.b+1.53+tan(pitch),p.c-sin(p.angle-yaw),0,1,0);
        }else gluLookAt(x,1.75,z,x+sin(yaw),1.75+tan(pitch),z-cos(yaw),0,1,0);
    }
    // [F2] معالجة الأزرار
    void key(int k){
        if(k>='1'&&k<='3'){mode=k-'0';yaw=0;pitch=-.12;}
        // [F2] فتح الباب ومنع إغلاقه على اللاعب
        if(k=='E' && (open==false || fabs(x+4.38)>.42 || fabs(z-4)>1.85))open=!open;
        // [F2] تبديل إضاءة المصابيح
        if(k=='L')lamps=!lamps;
        // [F2] إيقاف المركبتين واستئناف الحركة
        if(k=='P')paused=!paused;
        // [F2] العودة إلى المدخل
        if(k=='H'){x=0;z=20;mode=1;yaw=0;pitch=-.12;}
    }
    // [F2] كشف التصادم في الميناء
    bool blocked(double a,double c)const{
        // [F2] تحديد حدود المشي على الرصيف
        bool floor=(fabs(a)<2.57&&c>2.3&&c<20.7)
            ||(fabs(a)<11.7&&c>2.3&&c<5.7)
            ||(fabs(fabs(a)-10)<1.02&&c> -5.48&&c<5);
        if(!floor)return true;
        // [F2] منع اختراق المنارة
        if(hypot(a-10,c-4)<1.56)return true;
        // [F2] منع اختراق الصناديق
        if(a>4.15&&a<7.1&&c<3.86)return true;
        if(a> -8.85&&a< -4.16){
            if(a< -8.15||fabs(c-4)>1.25)return true;
            if(a> -4.85&&(fabs(c-4)>.42||door<.98))return true;
            // [F2] منع اختراق الأثاث
            if(a< -6.38&&c<5.1)return true;
        }
        return false;
    }
    // [F2] تحديث الحركة مع الزمن
    void update(double dt,const BYTE* keys){
        t+=dt;
        // [F2] تحريك الباب تدريجياً
        door+=open?dt*1.6:-dt*1.6;
        if(door>1)door=1;
        if(door<0)door=0;
        auto down=[&](int k){return (keys[k]&128)!=0;};
        look((down(VK_RIGHT)-down(VK_LEFT))*dt*1.6,(down(VK_UP)-down(VK_DOWN))*dt);
        // [F2] تغيير سرعة المركبتين من مقعد السائق
        if(mode==3){
            speed+=dt*(down('W')-down('S'));
            if(speed<.15)speed=.15;
            if(speed>2)speed=2;
        }
        // [F2] تحديث زمن المركبتين
        if(!paused)clockSea+=dt*speed;
        if(mode!=1)return;
        // [F2] قراءة اتجاه المشي
        double f=down('W')-down('S'),r=down('D')-down('A');
        double step=dt*5/(f*r!=0?sqrt(2.):1.);
        double a=x+step*(f*sin(yaw)+r*cos(yaw));
        double c=z+step*(r*sin(yaw)-f*cos(yaw));
        // [F2] فحص التصادم لكل محور على حدة
        if(!blocked(a,z))x=a;
        if(!blocked(x,c))z=c;
    }
    // [F2] تجميع عناصر المشهد
    void draw(){
        glPushAttrib(GL_ALL_ATTRIB_BITS);
        lighting();
        pointLight();
        // [F2] رسم أرضية الميناء
        box(0,-4.21,0,100,.4,100,0xe6c78d,true);
        pier();office(false);beacon();
        transport(false);transport(true);
        glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);office(true);glDepthMask(GL_TRUE);
        bubbles();
        glPopAttrib();
    }
};
}

