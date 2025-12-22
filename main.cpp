#include <windows.h>
#include <initguid.h>
#include <mfidl.h>
#include <mfapi.h>
#include <mfreadwrite.h>
#include <mferror.h>
#include <shlwapi.h>
#include <vector>
#include <iostream>
#include <string>
#include "gifski.h"

const int x = 0;
const int y = 0;
const int width = 640;
const int height = 480;
const int fps = 30;
const UINT32 frameCount = fps * 5; // 5秒

void ConvertBgrToNv12(const uint8_t* bgr, int width, int height, int bgr_stride,
    uint8_t* y_data, uint8_t* uv_data, int y_stride, int uv_stride)
{
    // Y 分量
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            uint8_t b = bgr[y * bgr_stride + x * 3 + 0];
            uint8_t g = bgr[y * bgr_stride + x * 3 + 1];
            uint8_t r = bgr[y * bgr_stride + x * 3 + 2];
            y_data[y * y_stride + x] = static_cast<uint8_t>(
                0.299 * r + 0.587 * g + 0.114 * b
                );
        }
    }

    // UV 分量（下采样 2x2 → 1 UV）
    for (int y = 0; y < height; y += 2) {
        for (int x = 0; x < width; x += 2) {
            int count = 0;
            float sum_u = 0, sum_v = 0;
            for (int dy = 0; dy < 2 && y + dy < height; ++dy) {
                for (int dx = 0; dx < 2 && x + dx < width; ++dx) {
                    uint8_t b = bgr[(y + dy) * bgr_stride + (x + dx) * 3 + 0];
                    uint8_t g = bgr[(y + dy) * bgr_stride + (x + dx) * 3 + 1];
                    uint8_t r = bgr[(y + dy) * bgr_stride + (x + dx) * 3 + 2];
                    float u = -0.169 * r - 0.331 * g + 0.500 * b + 128;
                    float v = 0.500 * r - 0.419 * g - 0.081 * b + 128;
                    sum_u += u;
                    sum_v += v;
                    count++;
                }
            }
            int uv_index = (y / 2) * uv_stride + (x / 2) * 2;
            uv_data[uv_index + 0] = static_cast<uint8_t>(sum_u / count); // U
            uv_data[uv_index + 1] = static_cast<uint8_t>(sum_v / count); // V
        }
    }
}

void drawCursor(HDC hMemDC) {
    //// 手动绘制光标
    CURSORINFO cursorInfo = { sizeof(CURSORINFO) };
    if (GetCursorInfo(&cursorInfo)) {
        if (cursorInfo.flags == CURSOR_SHOWING) {
            // 转换为相对于截图区域的坐标
            int localX = cursorInfo.ptScreenPos.x - x;
            int localY = cursorInfo.ptScreenPos.y - y;
            // 检查光标是否在截图区域内
            if (localX >= 0 && localX < width && localY >= 0 && localY < height) {
                // 将图标绘制到内存 DC 上
                DrawIconEx(hMemDC, localX, localY,cursorInfo.hCursor,0,0,0,
                    nullptr,DI_NORMAL|DI_DEFAULTSIZE);
            }
        }
    }
}

int recordMP4() {
    MFStartup(MF_VERSION);
    // 1. 创建 Sink Writer
    IMFSinkWriter* sinkWriter = nullptr;
    MFCreateSinkWriterFromURL(L"output.mp4", nullptr, nullptr, &sinkWriter);

    // 2. 设置输入媒体类型（我们提供 NV12）
    IMFMediaType* inputType = nullptr;
    MFCreateMediaType(&inputType);
    inputType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
    inputType->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12);
    //inputType->SetUINT32(MF_MT_WIDTH, width);
    //inputType->SetUINT32(MF_MT_HEIGHT, height);
    inputType->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
    MFSetAttributeSize(inputType, MF_MT_FRAME_SIZE, width, height);
    MFSetAttributeRatio(inputType, MF_MT_FRAME_RATE, fps, 1);
    MFSetAttributeRatio(inputType, MF_MT_PIXEL_ASPECT_RATIO, 1, 1);

    // 3. 设置输出媒体类型（H.264 编码）
    IMFMediaType* outputType = nullptr;
    MFCreateMediaType(&outputType);
    outputType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
    outputType->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_H264);
    outputType->SetUINT32(MF_MT_AVG_BITRATE, 2000000); // 2 Mbps
    outputType->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
    MFSetAttributeSize(outputType, MF_MT_FRAME_SIZE, width, height);
    MFSetAttributeRatio(outputType, MF_MT_FRAME_RATE, fps, 1);
    MFSetAttributeRatio(outputType, MF_MT_PIXEL_ASPECT_RATIO, 1, 1);

    // 4. 添加流
    DWORD streamIndex;
    sinkWriter->AddStream(outputType, &streamIndex);
    sinkWriter->SetInputMediaType(streamIndex, inputType, nullptr);

    // 5. 开始写入
    sinkWriter->BeginWriting();

    // 分配 NV12 缓冲区
    int y_stride = width;
    int uv_stride = width;
    int y_size = y_stride * height;
    int uv_size = uv_stride * (height / 2);
    std::vector<uint8_t> nv12_buffer(y_size + uv_size);
    uint8_t* y_plane = nv12_buffer.data();
    uint8_t* uv_plane = nv12_buffer.data() + y_size;

    // 模拟你的 BGR 图像（每帧）
    std::vector<uint8_t> bgr_buffer(width * height * 3);

    HDC hScreenDC = GetDC(nullptr);               // 屏幕 DC
    HDC hMemDC = CreateCompatibleDC(hScreenDC);   // 内存 DC
    HBITMAP hBitmap = CreateCompatibleBitmap(hScreenDC, width, height);
    HGDIOBJ hOldBitmap = SelectObject(hMemDC, hBitmap);

    // 位图信息（用于 GetDIBits）
    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = width;
    bmi.bmiHeader.biHeight = -height;  // top-down DIB（避免倒置）
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 24;
    bmi.bmiHeader.biCompression = BI_RGB;

    for (UINT32 i = 0; i < frameCount; ++i) {
        BitBlt(hMemDC, 0, 0, width, height, hScreenDC, x, y, SRCCOPY);
        drawCursor(hMemDC);
        GetDIBits(hMemDC, hBitmap, 0, height, bgr_buffer.data(), &bmi, DIB_RGB_COLORS);
        // 转换 BGR → NV12
        ConvertBgrToNv12(bgr_buffer.data(), width, height, width * 3,
            y_plane, uv_plane, y_stride, uv_stride);

        // 创建 Sample
        IMFSample* sample = nullptr;
        MFCreateSample(&sample);
        IMFMediaBuffer* buffer = nullptr;
        MFCreateMemoryBuffer(y_size + uv_size, &buffer);
        BYTE* pData = nullptr;
        buffer->Lock(&pData, nullptr, nullptr);
        memcpy(pData, nv12_buffer.data(), nv12_buffer.size());
        buffer->Unlock();
        buffer->SetCurrentLength(y_size + uv_size);
        sample->AddBuffer(buffer);
        sample->SetSampleTime(static_cast<LONGLONG>(i) * 10000000 / fps); // 100ns 单位
        sample->SetSampleDuration(10000000 / fps);

        // 写入
        sinkWriter->WriteSample(streamIndex, sample);

        // 清理
        buffer->Release();
        sample->Release();
        Sleep(1000 / fps);
    }
    SelectObject(hMemDC, hOldBitmap);
    DeleteObject(hBitmap);
    DeleteDC(hMemDC);
    ReleaseDC(nullptr, hScreenDC);
    // 6. 完成
    sinkWriter->Finalize();

    // 清理
    sinkWriter->Release();
    inputType->Release();
    outputType->Release();
	return 0;
}

void recordGIF() {
    GifskiSettings setting;
    setting.fast = true;
    setting.height = height;
    setting.width = width;
    setting.repeat = true;
    setting.quality = 80;
    gifski* encoder = gifski_new(&setting);
    gifski_set_file_output(encoder, "output.gif");
    std::vector<unsigned char> rgba_buffer(width * height * 4);
    HDC hScreenDC = GetDC(nullptr);               // 屏幕 DC
    HDC hMemDC = CreateCompatibleDC(hScreenDC);   // 内存 DC
    HBITMAP hBitmap = CreateCompatibleBitmap(hScreenDC, width, height);
    HGDIOBJ hOldBitmap = SelectObject(hMemDC, hBitmap);
    BITMAPINFO bmi = { sizeof(BITMAPINFOHEADER), width, -height, 1, 32, BI_RGB, (DWORD)width * 4 * height, 0, 0, 0, 0 };
    for (UINT32 i = 0; i < frameCount; ++i) {
        BitBlt(hMemDC, 0, 0, width, height, hScreenDC, x, y, SRCCOPY);
		drawCursor(hMemDC);
        GetDIBits(hMemDC, hBitmap, 0, height, (void*)rgba_buffer.data(), &bmi, DIB_RGB_COLORS);
        for (size_t i = 0; i < rgba_buffer.size(); i += 4) {
            std::swap(rgba_buffer[i], rgba_buffer[i + 2]); 
            rgba_buffer[i + 3] = 255; 
        }
        double timestamp_sec = static_cast<double>(i) / fps;
        gifski_add_frame_rgba(encoder,i, width , height, rgba_buffer.data(),timestamp_sec);
        Sleep(1000/fps);
    }
    gifski_finish(encoder);
    SelectObject(hMemDC, hOldBitmap);
    DeleteObject(hBitmap);
    DeleteDC(hMemDC);
    ReleaseDC(nullptr, hScreenDC);
}

int APIENTRY wWinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPTSTR lpCmdLine, _In_ int nCmdShow)
{
    auto hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (FAILED(hr))
    {
        MessageBox(NULL, L"Failed to initialize COM library", L"Error", MB_OK | MB_ICONERROR);
    }
    //recordMP4();
    recordGIF();

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    CoUninitialize();
}