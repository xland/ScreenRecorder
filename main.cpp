#include <windows.h>
#include "Gif.hpp"
#include "VideoSimple.hpp"
#include "Video.hpp"



int APIENTRY wWinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPTSTR lpCmdLine, _In_ int nCmdShow)
{
    {
        //Gif gif;
        //gif.start();
    }
    {
        //VideoSimple vs;
        //vs.start();
    }
    {
        Video v;
		//获取音频设备列表
        auto devs = v.getAudioDevices();
		//可以同时使用多个音频设备
        //此方法阻塞，应在独立的线程中运行
        v.start({ devs[0].first }); 
        v.stop();
    }
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
}