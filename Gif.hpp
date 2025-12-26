#include <windows.h>
#include <vector>
#include <string>
#include "gifski.h"

class Gif
{
public:
    Gif() = default;
    ~Gif() = default;
    void start() {
        GifskiSettings setting;
        setting.fast = true;
        setting.height = height;
        setting.width = width;
        setting.repeat = true;
        setting.quality = 80;
        gifski* encoder = gifski_new(&setting);
        gifski_set_file_output(encoder, outputFile.data());
        uint32_t rowBytes = width * 3;
        std::vector<unsigned char> bgr_buffer(rowBytes * height);
        HDC hScreenDC = GetDC(nullptr);
        HDC hMemDC = CreateCompatibleDC(hScreenDC);
        HBITMAP hBitmap = CreateCompatibleBitmap(hScreenDC, width, height);
        HGDIOBJ hOldBitmap = SelectObject(hMemDC, hBitmap);
        BITMAPINFO bmi = { sizeof(BITMAPINFOHEADER), width, -height, 1, 24, BI_RGB, (DWORD)width * 4 * height, 0, 0, 0, 0 };
        const UINT32 frameCount = fps * 5;
        for (UINT32 i = 0; i < frameCount; ++i) {
            BitBlt(hMemDC, 0, 0, width, height, hScreenDC, x, y, SRCCOPY);
            drawCursor(hMemDC);
            GetDIBits(hMemDC, hBitmap, 0, height, (void*)bgr_buffer.data(), &bmi, DIB_RGB_COLORS);
            for (size_t i = 0; i < bgr_buffer.size(); i += 3) {
                std::swap(bgr_buffer[i], bgr_buffer[i + 2]);
            }
            double timestamp_sec = static_cast<double>(i) / fps;
            gifski_add_frame_rgb(encoder, i, width, rowBytes, height, bgr_buffer.data(), timestamp_sec);
            Sleep(1000 / fps);
        }
        gifski_finish(encoder);
        SelectObject(hMemDC, hOldBitmap);
        DeleteObject(hBitmap);
        DeleteDC(hMemDC);
        ReleaseDC(nullptr, hScreenDC);
    }
public:
    int width{800};
    int height{600};
    int x{80};
    int y{60};
    int fps{30};
    std::string outputFile{ "output.gif" };
private:
    void drawCursor(HDC hMemDC) {
        CURSORINFO cursorInfo = { sizeof(CURSORINFO) };
        GetCursorInfo(&cursorInfo);
        if (cursorInfo.flags == CURSOR_SHOWING) {
            // 转换为相对于截图区域的坐标
            int localX = cursorInfo.ptScreenPos.x - x;
            int localY = cursorInfo.ptScreenPos.y - y;
            // 检查光标是否在截图区域内
            if (localX >= 0 && localX < width && localY >= 0 && localY < height) {
                // 将图标绘制到内存 DC 上
                DrawIconEx(hMemDC, localX, localY, cursorInfo.hCursor, 0, 0, 0,
                    nullptr, DI_NORMAL | DI_DEFAULTSIZE);
            }
        }
    }
};