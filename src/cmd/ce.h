/* The small part of the Windows CE 4.2 API that cmd.exe uses. No Microsoft SDK is needed.
   With -DDESKTOP the same source builds for normal Windows (used for testing under Wine). */
#ifdef DESKTOP
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <mmsystem.h>
#define SHFLAG WS_VISIBLE
static BOOL SipShowIM(DWORD f){ (void)f; return 1; }
static BOOL GetVis(RECT*r){ (void)r; return 0; }
#define GetSystemPowerStatusEx(p,x) GetSystemPowerStatus(p)
#else
typedef unsigned short WCHAR,WORD,ATOM; typedef unsigned int UINT,DWORD; typedef int BOOL,INT; typedef int LONG; typedef unsigned char BYTE; typedef char CHAR; typedef short SHORT;
typedef void *HANDLE,*HWND,*HDC,*HINSTANCE,*HMENU,*HBRUSH,*HFONT,*HGDIOBJ,*HBITMAP,*HMODULE,*HICON; typedef void*LPVOID; typedef unsigned int WPARAM; typedef int LPARAM; typedef int LRESULT; typedef DWORD COLORREF; typedef HANDLE HKEY; typedef const WCHAR*LPCWSTR; typedef WCHAR*LPWSTR;
typedef struct{LONG left,top,right,bottom;}RECT; typedef struct{LONG x,y;}POINT; typedef struct{HWND hwnd;UINT message;WPARAM wParam;LPARAM lParam;DWORD time;POINT pt;}MSG;
typedef struct{HDC hdc;BOOL fErase;RECT rcPaint;BOOL a,b;BYTE r[32];}PAINTSTRUCT; typedef LRESULT(*WNDPROC)(HWND,UINT,WPARAM,LPARAM);
typedef struct{UINT style;WNDPROC lpfnWndProc;int cbClsExtra,cbWndExtra;HINSTANCE hInstance;HICON hIcon;HANDLE hCursor;HBRUSH hbrBackground;LPCWSTR lpszMenuName,lpszClassName;}WNDCLASSW;
typedef struct{DWORD dwLowDateTime,dwHighDateTime;}FILETIME; typedef struct{WORD wYear,wMonth,wDayOfWeek,wDay,wHour,wMinute,wSecond,wMilliseconds;}SYSTEMTIME;
typedef struct{DWORD dwFileAttributes;FILETIME ftCreationTime,ftLastAccessTime,ftLastWriteTime;DWORD nFileSizeHigh,nFileSizeLow,dwOID;WCHAR cFileName[260];}WIN32_FIND_DATAW;
typedef struct{HANDLE hProcess,hThread;DWORD dwProcessId,dwThreadId;}PROCESS_INFORMATION;
typedef struct{DWORD cbSize;DWORD fMask;HWND hwnd;LPCWSTR lpVerb,lpFile,lpParameters,lpDirectory;int nShow;HINSTANCE hInstApp;void*lpIDList;LPCWSTR lpClass;HKEY hkeyClass;DWORD dwHotKey;HANDLE hIcon;HANDLE hProcess;}SHELLEXECUTEINFOW;
typedef struct{LONG lfHeight,lfWidth,lfEscapement,lfOrientation,lfWeight;BYTE lfItalic,lfUnderline,lfStrikeOut,lfCharSet,lfOutPrecision,lfClipPrecision,lfQuality,lfPitchAndFamily;WCHAR lfFaceName[32];}LOGFONTW;
typedef struct{LONG tmHeight,tmAscent,tmDescent,tmInternalLeading,tmExternalLeading,tmAveCharWidth,tmMaxCharWidth;BYTE r[40];}TEXTMETRICW;
typedef struct{DWORD dwLength,dwMemoryLoad;DWORD dwTotalPhys,dwAvailPhys,a,b,dwTotalVirtual,dwAvailVirtual;}MEMORYSTATUS;
typedef struct{DWORD dwOSVersionInfoSize,dwMajorVersion,dwMinorVersion,dwBuildNumber,dwPlatformId;WCHAR szCSDVersion[128];}OSVERSIONINFOW;
typedef struct{DWORD biSize;LONG biWidth,biHeight;WORD biPlanes,biBitCount;DWORD biCompression,biSizeImage;LONG a,b;DWORD c,d;}BITMAPINFOHEADER; typedef struct{BITMAPINFOHEADER bmiHeader;DWORD bmiColors[3];}BITMAPINFO;
typedef struct{UINT cbSize,fMask;int nMin,nMax;UINT nPage;int nPos,nTrackPos;}SCROLLINFO; typedef struct{BYTE r[40];}CRITICAL_SECTION; typedef struct{DWORD LowPart,HighPart;}ULARGE_INTEGER;
typedef struct{BYTE ACLineStatus,BatteryFlag,BatteryLifePercent,Reserved1;DWORD BatteryLifeTime,BatteryFullLifeTime;BYTE r[40];}SYSTEM_POWER_STATUS;
typedef struct{DWORD cbSize,fdwFlags;RECT rcVisibleDesktop,rcSipRect;DWORD dwImDataSize;void*p;}SIPINFO;
#define L2(x) L##x
#define LOWORD(x) ((WORD)(x))
#define HIWORD(x) ((WORD)((DWORD)(x)>>16))
#define RGB(r,g,b) ((DWORD)((r)|(g)<<8|(b)<<16))
#define INVALID_HANDLE_VALUE ((HANDLE)-1)
#define GENERIC_READ 0x80000000u
#define GENERIC_WRITE 0x40000000u
#define CREATE_ALWAYS 2
#define OPEN_EXISTING 3
#define OPEN_ALWAYS 4
#define FILE_ATTRIBUTE_READONLY 1
#define FILE_ATTRIBUTE_HIDDEN 2
#define FILE_ATTRIBUTE_SYSTEM 4
#define FILE_ATTRIBUTE_DIRECTORY 16
#define FILE_ATTRIBUTE_ARCHIVE 32
#define FILE_ATTRIBUTE_NORMAL 128
#define FILE_END 2
#define FILE_BEGIN 0
#define HKEY_CLASSES_ROOT ((HKEY)0x80000000u)
#define HKEY_CURRENT_USER ((HKEY)0x80000001u)
#define HKEY_LOCAL_MACHINE ((HKEY)0x80000002u)
#define HKEY_USERS ((HKEY)0x80000003u)
#define CP_ACP 0
#define CP_UTF8 65001
#define WINAPI
#define CALLBACK
#define LPTHREAD_START_ROUTINE void*
#define WM_CREATE 1
#define WM_DESTROY 2
#define WM_SIZE 5
#define WM_SETFOCUS 7
#define WM_PAINT 15
#define WM_CLOSE 16
#define WM_ERASEBKGND 20
#define WM_SETTINGCHANGE 0x1a
#define WM_KEYDOWN 0x100
#define WM_CHAR 0x102
#define WM_COMMAND 0x111
#define WM_TIMER 0x113
#define WM_VSCROLL 0x115
#define WM_MOUSEMOVE 0x200
#define WM_LBUTTONDOWN 0x201
#define WM_LBUTTONUP 0x202
#define WM_RBUTTONUP 0x205
#define WM_APP 0x8000
#define WM_SETFONT 0x30
#define MB_YESNOCANCEL 3
#define SB_VERT 1
#define SRCCOPY 0xCC0020
#define SPI_GETWORKAREA 48
#define SW_SHOW 5
#define SW_HIDE 0
#define CF_UNICODETEXT 13
#define TRANSPARENT 1
#define OPAQUE 2
#define ETO_OPAQUE 2
#define MF_STRING 0
#define MF_SEPARATOR 0x800
#define TPM_RETURNCMD 0x100
#define TPM_BOTTOMALIGN 0x20
#define TPM_RIGHTALIGN 8
#define WS_VISIBLE 0x10000000
#define SHFLAG WS_VISIBLE
ATOM RegisterClassW(const WNDCLASSW*); HWND CreateWindowExW(DWORD,LPCWSTR,LPCWSTR,DWORD,int,int,int,int,HWND,HMENU,HINSTANCE,void*); BOOL GetMessageW(MSG*,HWND,UINT,UINT); LRESULT DispatchMessageW(const MSG*); BOOL TranslateMessage(const MSG*);
LRESULT DefWindowProcW(HWND,UINT,WPARAM,LPARAM); HDC BeginPaint(HWND,PAINTSTRUCT*); BOOL EndPaint(HWND,const PAINTSTRUCT*); int FillRect(HDC,const RECT*,HBRUSH); int DrawTextW(HDC,LPCWSTR,int,RECT*,UINT); BOOL DrawEdge(HDC,RECT*,UINT,UINT);
BOOL InvalidateRect(HWND,const RECT*,BOOL); void PostQuitMessage(int); BOOL SetForegroundWindow(HWND); void ExitThread(DWORD); HBRUSH CreateSolidBrush(COLORREF); int SetBkMode(HDC,int); COLORREF SetBkColor(HDC,COLORREF); COLORREF SetTextColor(HDC,COLORREF);
BOOL DestroyWindow(HWND); int MessageBoxW(HWND,LPCWSTR,LPCWSTR,UINT); BOOL PostMessageW(HWND,UINT,WPARAM,LPARAM); LRESULT SendMessageW(HWND,UINT,WPARAM,LPARAM); UINT SetTimer(HWND,UINT,UINT,void*); HANDLE CreateThread(void*,DWORD,void*,void*,DWORD,DWORD*); BOOL CloseHandle(HANDLE);
HANDLE CreateFileW(LPCWSTR,DWORD,DWORD,void*,DWORD,DWORD,HANDLE); BOOL ReadFile(HANDLE,void*,DWORD,DWORD*,void*); BOOL WriteFile(HANDLE,const void*,DWORD,DWORD*,void*); DWORD SetFilePointer(HANDLE,LONG,LONG*,DWORD); DWORD GetFileSize(HANDLE,DWORD*);
HANDLE FindFirstFileW(LPCWSTR,WIN32_FIND_DATAW*); BOOL FindNextFileW(HANDLE,WIN32_FIND_DATAW*); BOOL FindClose(HANDLE); BOOL DeleteFileW(LPCWSTR); BOOL MoveFileW(LPCWSTR,LPCWSTR); BOOL CopyFileW(LPCWSTR,LPCWSTR,BOOL); BOOL CreateDirectoryW(LPCWSTR,void*); BOOL RemoveDirectoryW(LPCWSTR);
DWORD GetFileAttributesW(LPCWSTR); BOOL SetFileAttributesW(LPCWSTR,DWORD); DWORD GetLastError(void); void Sleep(DWORD); BOOL CreateProcessW(LPCWSTR,LPCWSTR,void*,void*,BOOL,DWORD,void*,void*,void*,PROCESS_INFORMATION*); BOOL ShellExecuteEx(SHELLEXECUTEINFOW*);
DWORD WaitForSingleObject(HANDLE,DWORD); BOOL GetExitCodeProcess(HANDLE,DWORD*); HANDLE OpenProcess(DWORD,BOOL,DWORD); BOOL TerminateProcess(HANDLE,DWORD); HMODULE LoadLibraryW(LPCWSTR); void*GetProcAddressW(HMODULE,LPCWSTR);
void GetLocalTime(SYSTEMTIME*); BOOL SetLocalTime(const SYSTEMTIME*); int GetDateFormatW(DWORD,DWORD,const SYSTEMTIME*,LPCWSTR,WCHAR*,int); int GetTimeFormatW(DWORD,DWORD,const SYSTEMTIME*,LPCWSTR,WCHAR*,int); BOOL FileTimeToSystemTime(const FILETIME*,SYSTEMTIME*); BOOL FileTimeToLocalFileTime(const FILETIME*,FILETIME*); BOOL SystemTimeToFileTime(const SYSTEMTIME*,FILETIME*); BOOL SetFileTime(HANDLE,const FILETIME*,const FILETIME*,const FILETIME*); void GetSystemTime(SYSTEMTIME*);
void*LocalAlloc(UINT,UINT); void*LocalFree(void*); void InitializeCriticalSection(CRITICAL_SECTION*); void EnterCriticalSection(CRITICAL_SECTION*); void LeaveCriticalSection(CRITICAL_SECTION*); HANDLE CreateEventW(void*,BOOL,BOOL,LPCWSTR); BOOL EventModify(HANDLE,DWORD); DWORD GetTickCount(void);
void GlobalMemoryStatus(MEMORYSTATUS*); BOOL GetVersionExW(OSVERSIONINFOW*); BOOL SystemParametersInfoW(UINT,UINT,void*,UINT); BOOL GetDiskFreeSpaceExW(LPCWSTR,ULARGE_INTEGER*,ULARGE_INTEGER*,ULARGE_INTEGER*); BOOL GetStoreInformation(DWORD*); BOOL GetSystemPowerStatusEx(SYSTEM_POWER_STATUS*,BOOL);
LONG RegOpenKeyExW(HKEY,LPCWSTR,DWORD,DWORD,HKEY*); LONG RegCloseKey(HKEY); LONG RegQueryValueExW(HKEY,LPCWSTR,DWORD*,DWORD*,BYTE*,DWORD*); LONG RegSetValueExW(HKEY,LPCWSTR,DWORD,DWORD,const BYTE*,DWORD); LONG RegCreateKeyExW(HKEY,LPCWSTR,DWORD,LPWSTR,DWORD,DWORD,void*,HKEY*,DWORD*); LONG RegDeleteKeyW(HKEY,LPCWSTR); LONG RegDeleteValueW(HKEY,LPCWSTR);
LONG RegEnumKeyExW(HKEY,DWORD,WCHAR*,DWORD*,DWORD*,WCHAR*,DWORD*,FILETIME*); LONG RegEnumValueW(HKEY,DWORD,WCHAR*,DWORD*,DWORD*,DWORD*,BYTE*,DWORD*); BOOL SipShowIM(DWORD); BOOL SipGetInfo(SIPINFO*); BOOL KernelIoControl(DWORD,void*,DWORD,void*,DWORD,DWORD*); void GwesPowerOffSystem(void);
DWORD waveOutSetVolume(HANDLE,DWORD); DWORD waveOutGetVolume(HANDLE,DWORD*); BOOL PlaySoundW(LPCWSTR,HMODULE,DWORD); HFONT CreateFontIndirectW(const LOGFONTW*); HGDIOBJ SelectObject(HDC,HGDIOBJ); BOOL DeleteObject(HGDIOBJ); BOOL ExtTextOutW(HDC,int,int,UINT,const RECT*,LPCWSTR,UINT,const int*); BOOL GetTextMetricsW(HDC,TEXTMETRICW*);
HDC GetDC(HWND); int ReleaseDC(HWND,HDC); HDC CreateCompatibleDC(HDC); BOOL DeleteDC(HDC); HBITMAP CreateDIBSection(HDC,const BITMAPINFO*,UINT,void**,HANDLE,DWORD); BOOL BitBlt(HDC,int,int,int,int,HDC,int,int,DWORD); int GetSystemMetrics(int); BOOL GetClientRect(HWND,RECT*); BOOL MoveWindow(HWND,int,int,int,int,BOOL); BOOL ShowWindow(HWND,int); HWND SetFocus(HWND); SHORT GetKeyState(int);
BOOL OpenClipboard(HWND); BOOL CloseClipboard(void); BOOL EmptyClipboard(void); HANDLE SetClipboardData(UINT,HANDLE); HANDLE GetClipboardData(UINT); HMENU CreatePopupMenu(void); BOOL AppendMenuW(HMENU,UINT,UINT,LPCWSTR); BOOL TrackPopupMenuEx(HMENU,UINT,int,int,HWND,void*); BOOL DestroyMenu(HMENU); HWND SetCapture(HWND); BOOL ReleaseCapture(void); int SetScrollInfo(HWND,int,const SCROLLINFO*,BOOL); BOOL GetScrollInfo(HWND,int,SCROLLINFO*); BOOL GetWindowRect(HWND,RECT*);
int MultiByteToWideChar(UINT,DWORD,const char*,int,WCHAR*,int); int WideCharToMultiByte(UINT,DWORD,const WCHAR*,int,char*,int,const char*,BOOL*); int GetWindowTextW(HWND,WCHAR*,int); BOOL SetWindowTextW(HWND,LPCWSTR); int GetWindowTextLengthW(HWND); BOOL MessageBeep(UINT); DWORD GetModuleFileNameW(HMODULE,WCHAR*,DWORD);
static BOOL SetEvent(HANDLE h){ return EventModify(h,3); }
static BOOL ResetEvent(HANDLE h){ return EventModify(h,2); }
static BOOL GetVis(RECT*r){ SIPINFO s; int i; for(i=0;i<(int)sizeof s;i++) ((volatile BYTE*)&s)[i]=0; s.cbSize=sizeof s; if(!SipGetInfo(&s)||s.rcVisibleDesktop.right<=0) return 0; *r=s.rcVisibleDesktop; return 1; }
#define RegisterClass RegisterClassW
#endif
