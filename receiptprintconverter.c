#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "gdi32.lib")

// --- 設定値 ---
typedef struct {
    wchar_t gs_exe_path[MAX_PATH];
    wchar_t target_printer_name[MAX_PATH];
    int printer_max_width_px;
    double print_scale;
    wchar_t post_exec_cmd[MAX_PATH * 2];
    int debug_mode;
    int ignore_left;
    int ignore_bottom;
} AppConfig;

AppConfig g_config;

// デフォルト値
const wchar_t* DEFAULT_GS_EXE_PATH = L"C:\\Program Files\\gs\\gs10.07.1\\bin\\gswin64c.exe";
const wchar_t* DEFAULT_TARGET_PRINTER_NAME = L"TSP800II";
const int DEFAULT_PRINTER_MAX_WIDTH_PX = 832;
const double DEFAULT_PRINT_SCALE = 0.65;

// --- ログ出力処理 ---
void LogError(const wchar_t* message) {
    wchar_t exePath[MAX_PATH];
    wchar_t logPath[MAX_PATH];
    
    // 実行ファイルのフルパスを取得
    GetModuleFileNameW(NULL, exePath, MAX_PATH);
    
    // パスからファイル名を除去してディレクトリパスを取得
    wchar_t* lastSlash = wcsrchr(exePath, L'\\');
    if (lastSlash != NULL) {
        *lastSlash = L'\0';
    }
    
    // ログファイル名を結合
    swprintf(logPath, MAX_PATH, L"%s\\errorlog.txt", exePath);

    SYSTEMTIME st;
    GetLocalTime(&st);
    
    // ログ行をワイド文字列で構築
    wchar_t fullMsg[MAX_PATH * 2];
    swprintf(fullMsg, MAX_PATH * 2, L"[%04d-%02d-%02d %02d:%02d:%02d] %s\n",
             st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, message);

    // UTF-8 に変換
    int len = WideCharToMultiByte(CP_UTF8, 0, fullMsg, -1, NULL, 0, NULL, NULL);
    if (len > 0) {
        char* utf8Msg = (char*)malloc(len);
        if (utf8Msg) {
            WideCharToMultiByte(CP_UTF8, 0, fullMsg, -1, utf8Msg, len, NULL, NULL);
            
            // バイナリモードで追記
            FILE* fp = _wfopen(logPath, L"ab");
            if (fp) {
                fwrite(utf8Msg, 1, len - 1, fp); // ヌル終端を含めない
                fclose(fp);
            }
            free(utf8Msg);
        }
    }
}

// --- 外部コマンド実行処理 ---
void ExecutePostCmd() {
    if (g_config.post_exec_cmd[0] == L'\0') {
        return;
    }

    // ShellExecuteW を使用してコマンドを実行
    //- verb: "open" (デフォルト)
    //- file: コマンド文字列
    //- parameters: NULL (コマンド文字列に引数が含まれているため)
    ShellExecuteW(NULL, L"open", g_config.post_exec_cmd, NULL, NULL, SW_HIDE);
}

// --- 設定読み込み処理 ---
BOOL LoadConfig() {
    wchar_t iniPath[MAX_PATH];
    wchar_t exePath[MAX_PATH];
    
    // 実行ファイルのフルパスを取得
    GetModuleFileNameW(NULL, exePath, MAX_PATH);
    
    // パスからファイル名を除去してディレクトリパスを取得し、INIファイル名を結合
    wchar_t* lastSlash = wcsrchr(exePath, L'\\');
    if (lastSlash == NULL) return FALSE;
    *lastSlash = L'\0';
    swprintf(iniPath, MAX_PATH, L"%s\\receiptprintconverter.ini", exePath);
    
    // ファイルが存在するかチェック
    if (GetFileAttributesW(iniPath) == INVALID_FILE_ATTRIBUTES) {
        // 存在しない場合はデフォルト値で作成
        WritePrivateProfileStringW(L"Settings", L"GS_EXE_PATH", DEFAULT_GS_EXE_PATH, iniPath);
        WritePrivateProfileStringW(L"Settings", L"TARGET_PRINTER_NAME", DEFAULT_TARGET_PRINTER_NAME, iniPath);
        
        wchar_t widthBuf[32];
        swprintf(widthBuf, 32, L"%d", DEFAULT_PRINTER_MAX_WIDTH_PX);
        WritePrivateProfileStringW(L"Settings", L"PRINTER_MAX_WIDTH_PX", widthBuf, iniPath);
        
        wchar_t scaleBuf[32];
        swprintf(scaleBuf, 32, L"%.2f", DEFAULT_PRINT_SCALE);
        WritePrivateProfileStringW(L"Settings", L"PRINT_SCALE", scaleBuf, iniPath);

        // POSTEXEC の空行を生成
        WritePrivateProfileStringW(L"Settings", L"POSTEXEC", L"", iniPath);
        WritePrivateProfileStringW(L"Settings", L"IGNORE_LEFT", L"0", iniPath);
        WritePrivateProfileStringW(L"Settings", L"IGNORE_BOTTOM", L"0", iniPath);
    }

    // 値の読み込み
    GetPrivateProfileStringW(L"Settings", L"GS_EXE_PATH", DEFAULT_GS_EXE_PATH, g_config.gs_exe_path, MAX_PATH, iniPath);
    GetPrivateProfileStringW(L"Settings", L"TARGET_PRINTER_NAME", DEFAULT_TARGET_PRINTER_NAME, g_config.target_printer_name, MAX_PATH, iniPath);
    
    wchar_t widthBuf[32];
    wchar_t defaultWidthBuf[32];
    swprintf(defaultWidthBuf, 32, L"%d", DEFAULT_PRINTER_MAX_WIDTH_PX);
    GetPrivateProfileStringW(L"Settings", L"PRINTER_MAX_WIDTH_PX", defaultWidthBuf, widthBuf, 32, iniPath);
    g_config.printer_max_width_px = _wtoi(widthBuf);
    
    wchar_t scaleBuf[32];
    wchar_t defaultScaleBuf[32];
    swprintf(defaultScaleBuf, 32, L"%.2f", DEFAULT_PRINT_SCALE);
    GetPrivateProfileStringW(L"Settings", L"PRINT_SCALE", defaultScaleBuf, scaleBuf, 32, iniPath);
    g_config.print_scale = _wtof(scaleBuf);

    // POSTEXEC の読み込み
    GetPrivateProfileStringW(L"Settings", L"POSTEXEC", L"", g_config.post_exec_cmd, MAX_PATH * 2, iniPath);

    // DEBUG の読み込み (自動生成はしない)
    wchar_t debugBuf[32];
    GetPrivateProfileStringW(L"Settings", L"DEBUG", L"0", debugBuf, 32, iniPath);
    g_config.debug_mode = _wtoi(debugBuf);

    wchar_t ignoreLeftBuf[32];
    GetPrivateProfileStringW(L"Settings", L"IGNORE_LEFT", L"0", ignoreLeftBuf, 32, iniPath);
    g_config.ignore_left = _wtoi(ignoreLeftBuf);

    wchar_t ignoreBottomBuf[32];
    GetPrivateProfileStringW(L"Settings", L"IGNORE_BOTTOM", L"0", ignoreBottomBuf, 32, iniPath);
    g_config.ignore_bottom = _wtoi(ignoreBottomBuf);

    return TRUE;
}

// --- GDI+ C-Flat API 定義 ---
typedef DWORD Status;
typedef DWORD PixelFormat;
typedef INT InterpolationMode;
typedef INT Unit;

#define PixelFormat24bppRGB 0x00021808
#define ImageLockModeRead 0x0001
#define InterpolationModeHighQualityBicubic 7
#define UnitPixel 2

typedef struct {
    UINT GdiplusVersion;
    void* DebugEventCallback;
    BOOL SuppressBackgroundThread;
    BOOL SuppressExternalCodecs;
} GdiplusStartupInput;

typedef struct {
    UINT Width;
    UINT Height;
    INT Stride;
    PixelFormat PixelFormat;
    VOID* Scan0;
    UINT_PTR Reserved;
} BitmapData;

typedef struct {
    INT X;
    INT Y;
    INT Width;
    INT Height;
} GpRect;

// GDI+ フラット関数群の宣言
Status WINAPI GdiplusStartup(ULONG_PTR *token, const GdiplusStartupInput *input, void *output);
void   WINAPI GdiplusShutdown(ULONG_PTR token);
Status WINAPI GdipCreateBitmapFromFile(const WCHAR *filename, void **bitmap);
Status WINAPI GdipDisposeImage(void *image);
Status WINAPI GdipGetImageWidth(void *image, UINT *width);
Status WINAPI GdipGetImageHeight(void *image, UINT *height);
Status WINAPI GdipBitmapLockBits(void *bitmap, const GpRect *rect, UINT flags, PixelFormat format, BitmapData *lockedBitmapData);
Status WINAPI GdipBitmapUnlockBits(void *bitmap, BitmapData *lockedBitmapData);
Status WINAPI GdipCreateFromHDC(HDC hdc, void **graphics);
Status WINAPI GdipDeleteGraphics(void *graphics);
Status WINAPI GdipSetInterpolationMode(void *graphics, InterpolationMode mode);
Status WINAPI GdipDrawImageRectRectI(void *graphics, void *image, INT dstx, INT dsty, INT dstwidth, INT dstheight, INT srcx, INT srcy, INT srcwidth, INT srcheight, Unit srcUnit, void *imageAttributes, void *callback, void *callbackData);

// 1. Ghostscript を呼び出して PS を複数ページ対応 PNG (300dpi) へ変換
BOOL ConvertPsToPng(const wchar_t* psPath, const wchar_t* basePngPath) {
    // 実行ファイルの存在チェック
    if (GetFileAttributesW(g_config.gs_exe_path) == INVALID_FILE_ATTRIBUTES) {
        wchar_t errMsg[MAX_PATH + 100];
        swprintf(errMsg, MAX_PATH + 100, L"Ghostscript の実行ファイルが見つかりません。パスを確認してください: %s", g_config.gs_exe_path);
        LogError(errMsg);
        return FALSE;
    }

    wchar_t cmd[2048];
    // -sOutputFile に %d を指定して temp_base_1.png, temp_base_2.png ... と出力させる
    swprintf(cmd, 2048,
        L"\"%s\" -q -dNOPAUSE -dBATCH -sDEVICE=png16m -r300 -sOutputFile=\"%s_%%d.png\" \"%s\"",
        g_config.gs_exe_path, basePngPath, psPath);

    STARTUPINFOW si = { sizeof(si) };
    PROCESS_INFORMATION pi;
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;

    if (CreateProcessW(NULL, cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
        WaitForSingleObject(pi.hProcess, INFINITE);
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
        return TRUE;
    }
    return FALSE;
}

// 2. 白地を除外した描画領域の計算
BOOL GetCropBounds(void* bitmap, GpRect* cropRect) {
    UINT width = 0, height = 0;
    if (GdipGetImageWidth(bitmap, &width) != 0 || GdipGetImageHeight(bitmap, &height) != 0) {
        return FALSE;
    }

    GpRect rect = { 0, 0, (INT)width, (INT)height };
    BitmapData bmpData;

    if (GdipBitmapLockBits(bitmap, &rect, ImageLockModeRead, PixelFormat24bppRGB, &bmpData) != 0) {
        return FALSE;
    }

    UINT minX = width, minY = height, maxX = 0, maxY = 0;
    BYTE* scan0 = (BYTE*)bmpData.Scan0;
    INT stride = bmpData.Stride;

    UINT startX = (UINT)(width * (g_config.ignore_left / 100.0));
    UINT endY = (UINT)(height * (1.0 - (g_config.ignore_bottom / 100.0)));

    for (UINT y = 0; y < endY; y++) {
        BYTE* row = scan0 + (y * stride);
        for (UINT x = startX; x < width; x++) {
            BYTE b = row[x * 3];
            BYTE g = row[x * 3 + 1];
            BYTE r = row[x * 3 + 2];

            if (r < 240 || g < 240 || b < 240) {
                if (x < minX) minX = x;
                if (x > maxX) maxX = x;
                if (y < minY) minY = y;
                if (y > maxY) maxY = y;
            }
        }
    }

    GdipBitmapUnlockBits(bitmap, &bmpData);

    if (maxX <= minX || maxY <= minY) {
        return FALSE;
    }

    int pad = 10;
    int x1 = ((int)minX - pad < 0) ? 0 : (int)minX - pad;
    int y1 = ((int)minY - pad < 0) ? 0 : (int)minY - pad;
    int x2 = ((int)maxX + pad >= (int)width) ? (int)width - 1 : (int)maxX + pad;
    int y2 = ((int)maxY + pad >= (int)height) ? (int)height - 1 : (int)maxY + pad;

    cropRect->X = x1;
    cropRect->Y = y1;
    cropRect->Width = x2 - x1;
    cropRect->Height = y2 - y1;

    return TRUE;
}

// 3. 1ページ分を描画（左寄せ）
void DrawPageImage(HDC hdcPrint, void* bitmap, const GpRect* cropRect) {
    void* graphics = NULL;
    if (GdipCreateFromHDC(hdcPrint, &graphics) == 0) {
        GdipSetInterpolationMode(graphics, InterpolationModeHighQualityBicubic);

        int drawWidth = (int)(g_config.printer_max_width_px * g_config.print_scale);
        int drawHeight = (int)(((double)cropRect->Height / cropRect->Width) * drawWidth);

        // 左寄せ (0, 0) で描画
        GdipDrawImageRectRectI(
            graphics, bitmap,
            0, 0, drawWidth, drawHeight,
            cropRect->X, cropRect->Y, cropRect->Width, cropRect->Height,
            UnitPixel, NULL, NULL, NULL
        );

        GdipDeleteGraphics(graphics);
    }
}

int wmain(int argc, wchar_t* argv[]) {
    if (!LoadConfig()) {
        LogError(L"設定ファイルの読み込みに失敗しました。");
        return 1;
    }
    if (argc < 2) {
        LogError(L"変換するPSファイルが指定されていません。");
        return 1;
    }

    const wchar_t* psPath = argv[1];

    wchar_t exePath[MAX_PATH];
    wchar_t basePngPath[MAX_PATH];
    GetModuleFileNameW(NULL, exePath, MAX_PATH);
    wchar_t* lastSlash = wcsrchr(exePath, L'\\');
    if (lastSlash != NULL) {
        *lastSlash = L'\0';
    }
    swprintf(basePngPath, MAX_PATH, L"%s\\temp_receipt_%lu", exePath, GetCurrentProcessId());

    // 1. Ghostscript で PS をページごとの PNG へ一括変換
    if (ConvertPsToPng(psPath, basePngPath)) {
        
        GdiplusStartupInput input = { 1, NULL, FALSE, FALSE };
        ULONG_PTR token = 0;

        if (GdiplusStartup(&token, &input, NULL) == 0) {
            
            HDC hdcPrint = CreateDCW(L"WINSPOOL", g_config.target_printer_name, NULL, NULL);
            if (!hdcPrint) {
                wchar_t errMsg[MAX_PATH + 100];
                swprintf(errMsg, MAX_PATH + 100, L"指定されたプリンタが見つかりません。プリンタ名を確認してください: %s", g_config.target_printer_name);
                LogError(errMsg);
            } else {
                DOCINFOW di = { sizeof(DOCINFOW), L"Auto Crop Multi-Page Print", NULL };
                
                if (StartDocW(hdcPrint, &di) > 0) {
                    int page = 1;

                    // 2. 存在する全ページを順次印刷
                    while (1) {
                        wchar_t pagePngPath[MAX_PATH];
                        swprintf(pagePngPath, MAX_PATH, L"%s_%d.png", basePngPath, page);

                        // ファイルが存在しない場合はループ終了
                        if (GetFileAttributesW(pagePngPath) == INVALID_FILE_ATTRIBUTES) {
                            break;
                        }

                        void* bitmap = NULL;
                        if (GdipCreateBitmapFromFile(pagePngPath, &bitmap) == 0 && bitmap != NULL) {
                            GpRect cropRect;
                            
                            if (GetCropBounds(bitmap, &cropRect)) {
                                StartPage(hdcPrint);
                                DrawPageImage(hdcPrint, bitmap, &cropRect);
                                EndPage(hdcPrint);
                            }
                            GdipDisposeImage(bitmap);
                        }

                        // デバッグモードでない場合のみ印刷済みのページ画像を削除
                        if (g_config.debug_mode == 0) {
                            DeleteFileW(pagePngPath);
                        }
                        page++;
                    }

                    EndDoc(hdcPrint);
                }
                DeleteDC(hdcPrint);
            }

            GdiplusShutdown(token);
        }
    }

    // デバッグモードでない場合のみ PS ファイルを削除
    if (g_config.debug_mode == 0) {
        DeleteFileW(psPath);
    }
    
    // 印刷終了後に POSTEXEC コマンドを実行
    ExecutePostCmd();
    
    return 0;
}