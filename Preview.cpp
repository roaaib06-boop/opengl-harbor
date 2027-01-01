#include "Zone.h"
#include <chrono>
#pragma comment(lib,"opengl32.lib")
#pragma comment(lib,"glu32.lib")
// [F2] تعريف الميناء للمعاينة
reef::Zone zone;
LRESULT CALLBACK windowProc(HWND w,UINT m,WPARAM k,LPARAM l){
    static POINT last;
    if(m==WM_DESTROY){PostQuitMessage(0);return 0;}
    if(m==WM_KEYDOWN && !(l&(1<<30))){
        if(k==VK_ESCAPE) PostQuitMessage(0);
        else zone.key(int(k));
    }
    // [F2] تدوير الكاميرا بسحب الماوس
    if(m==WM_MOUSEMOVE){
        POINT p={short(LOWORD(l)),short(HIWORD(l))};
        if(k&MK_LBUTTON) zone.look((p.x-last.x)*.005,(last.y-p.y)*.005);
        last=p;
    }
    return DefWindowProcW(w,m,k,l);
}
int WINAPI WinMain(HINSTANCE h,HINSTANCE,LPSTR,int){
    WNDCLASSW wc={};
    wc.style=CS_OWNDC; wc.lpfnWndProc=windowProc; wc.hInstance=h;
    wc.lpszClassName=L"ReefPreview"; wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
    RegisterClassW(&wc);
    // [F2] إنشاء نافذة العرض
    HWND w=CreateWindowW(wc.lpszClassName,L"Harbor | WASD - Drag to look - 1 Walk   2 Orbit   3 Helm   E Door   L Lights   P Pause - Esc",
        WS_OVERLAPPEDWINDOW|WS_VISIBLE,50,50,1180,740,nullptr,nullptr,h,nullptr);
    HDC dc=GetDC(w);
    PIXELFORMATDESCRIPTOR p={};
    p.nSize=sizeof p;p.nVersion=1;p.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;
    p.iPixelType=PFD_TYPE_RGBA;p.cColorBits=32;p.cDepthBits=24;
    if(!SetPixelFormat(dc,ChoosePixelFormat(dc,&p),&p))return 1;
    // [F2] إنشاء سياق الرسم
    HGLRC rc=wglCreateContext(dc);
    if(!rc||!wglMakeCurrent(dc,rc))return 2;
    // [F2] تهيئة الميناء
    zone.init();
    using Clock=std::chrono::steady_clock;
    auto previous=Clock::now();
    MSG msg={};
    // [F2] تشغيل حلقة العرض
    while(msg.message!=WM_QUIT){
        if(PeekMessage(&msg,nullptr,0,0,PM_REMOVE)){
            TranslateMessage(&msg);DispatchMessage(&msg);continue;
        }
        auto now=Clock::now();
        double dt=std::chrono::duration<double>(now-previous).count();
        previous=now;
        if(IsIconic(w)){Sleep(30);continue;}
        RECT r;GetClientRect(w,&r);
        if(r.bottom<1||r.right<1)continue;
        // [F2] تقييد الخطوة الزمنية لمنع تجاوز الحواجز
        BYTE keys[256]={};
        if(GetForegroundWindow()==w)GetKeyboardState(keys);
        zone.update(dt>.04?.04:dt,keys);
        glViewport(0,0,r.right,r.bottom);
        glClearColor(.035f,.37f,.49f,1);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        glMatrixMode(GL_PROJECTION);glLoadIdentity();
        // [F2] ضبط المنظور
        gluPerspective(62,double(r.right)/r.bottom,.06,160);
        glMatrixMode(GL_MODELVIEW);glLoadIdentity();
        // [F2] تطبيق الكاميرا ورسم الميناء
        zone.camera();zone.draw();
        // [F2] إظهار الإطار الجديد
        SwapBuffers(dc);Sleep(5);
    }
    zone.release();
    wglMakeCurrent(nullptr,nullptr);wglDeleteContext(rc);ReleaseDC(w,dc);
    return 0;
}

