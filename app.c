#define UNICODE
#define _UNICODE
#undef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <commdlg.h>
#include <bcrypt.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include "core.h"
static BCRYPT_ALG_HANDLE provider;
#define NAME L"CivilizationVI_DX12.exe"
#define TITLE L"Civ6 Font Cache Fix   /   0.1 beta"
#define N 1024
static HWND win,file,status,detail,apply,restore,report;
static WCHAR path[N],digest[65],backup[N];
static int state,scale;
static HFONT fonts[3];
static int px(int v){return MulDiv(v,scale,96);}
static int readall(const WCHAR*p,unsigned char**data,DWORD*n,WCHAR*hex){
 HANDLE h=CreateFileW(p,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
 if(h==INVALID_HANDLE_VALUE)return 0;
 LARGE_INTEGER sz; DWORD got=0; BYTE hash[32]; unsigned char*b=NULL;
 if(GetFileSizeEx(h,&sz)&&sz.QuadPart>POS&&sz.QuadPart<=512*1024*1024){
 b=malloc(sz.LowPart);
 if(b&&ReadFile(h,b,sz.LowPart,&got,NULL)&&got==sz.LowPart&&
 BCryptHash(provider,NULL,0,b,got,hash,32)==0){
 for(int i=0;i<32;i++)swprintf(hex+2*i,3,L"%02X",(unsigned)hash[i]);
 CloseHandle(h);if(data)*data=b;else free(b);if(n)*n=got;return 1;
 }}
 CloseHandle(h);free(b);return 0;
}
static int same(WCHAR*p,WCHAR*d){WCHAR tmp[65];return readall(p,NULL,NULL,tmp)&&!wcscmp(d,tmp);}
static int running(void){
 HANDLE h=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);if(h==INVALID_HANDLE_VALUE)return 1;
 PROCESSENTRY32 e={0};e.dwSize=sizeof e;int busy=1;
 if(Process32First(h,&e)){busy=0;do{
 if(!_wcsicmp(e.szExeFile,NAME)||!_wcsicmp(e.szExeFile,L"CivilizationVI.exe")){busy=1;break;}
 }while(Process32Next(h,&e));}
 CloseHandle(h);return busy;
}
static int hashbuf(BYTE*b,DWORD n,WCHAR*hex){
 BYTE d[32];if(BCryptHash(provider,NULL,0,b,n,d,32))return 0;
 for(int i=0;i<32;i++)swprintf(hex+2*i,3,L"%02X",(unsigned)d[i]);return 1;
}
static void refresh(void){
 BYTE*b=NULL;DWORD n=0;WCHAR out[1500],org[65];state=0;digest[0]=0;backup[0]=0;
 SetWindowText(file,path);
 LPCWSTR msg=L"请选择游戏文件",info=L"仅支持已测试布局的 Steam DX12 版。可浏览 Win64Steam 文件夹。";
 int can=0;
 if(*path){
 WCHAR*name=wcsrchr(path,L'\\');
 if(!name||_wcsicmp(name+1,NAME)||wcslen(path)>MAX_PATH-81 ||
 (GetFileAttributes(path)&FILE_ATTRIBUTE_REPARSE_POINT)||!readall(path,&b,&n,digest)){
 msg=L"无法检查文件";info=L"检查文件名、路径长度和读取权限。请选择原始 DX12 主程序。";
 }else{
 state=inspect(b,n);
 if(!state){msg=L"版本不匹配，已停止";info=L"文件布局或指令不符。请复制报告反馈，工具不会修改此文件。";}
 else{
 change(b,2048);
 if(hashbuf(b,n,org)){
 swprintf(backup,N,L"%ls.font-%ls.bak",path,org);
 DWORD attr=GetFileAttributes(backup);
 can=(state==2048&&attr==INVALID_FILE_ATTRIBUTES&&GetLastError()==ERROR_FILE_NOT_FOUND)||
 (attr!=INVALID_FILE_ATTRIBUTES&&!(attr&FILE_ATTRIBUTE_REPARSE_POINT)&&same(backup,org));
 }
 msg=state==2048?L"2048 × 2048    原始尺寸":L"4096 × 4096    已扩容";
 info=!can?L"备份缺失或校验失败。已禁用写入，可用 Steam 验证游戏文件。":
 state==2048?L"已匹配两处参数。安装时自动在游戏目录保留经过校验的备份。":
 L"已核对备份。请在 Steam 启动 DX12，测试百科、政策卡和总督界面。";
 }}}
 free(b);SetWindowText(status,msg);SetWindowText(detail,info);
 EnableWindow(apply,state==2048&&can);EnableWindow(restore,state==4096&&can);
 swprintf(out,1500,L"Civ6 Font Cache Fix 0.1   |   Steam DX12   |   %ls\r\nSHA256  %ls",msg,*digest?digest:L"--");
 SetWindowText(report,out);
}
static LPCWSTR patch(int target){
 WCHAR temp[N],after[65],now[65],org[65];DWORD n=0,written=0;BYTE*b=NULL;
 if(running())return L"请完全退出文明 VI 后再试。";
 if(!readall(path,&b,&n,now)||wcscmp(now,digest)||inspect(b,n)!=state||target==state){
 free(b);return L"文件状态发生变化，请重新检查。";}
 change(b,target);
 if(inspect(b,n)!=target||!hashbuf(b,n,after)){free(b);return L"生成校验失败。";}
 wcscpy(org,target==4096?now:after);
 if(target==4096&&!CopyFile(path,backup,TRUE)&&GetLastError()!=ERROR_FILE_EXISTS){
 free(b);return L"备份失败，请检查磁盘空间和目录写入权限。";}
 if((GetFileAttributes(backup)&FILE_ATTRIBUTE_REPARSE_POINT)||!same(backup,org)){
 free(b);return L"备份校验失败，已取消。";}
 swprintf(temp,N,L"%ls.%lu.tmp",path,GetCurrentProcessId());
 HANDLE h=CreateFile(temp,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
 if(h==INVALID_HANDLE_VALUE){free(b);return L"无法创建临时文件，请检查目录权限。";}
 int ok=WriteFile(h,b,n,&written,NULL)&&written==n&&FlushFileBuffers(h);
 CloseHandle(h);free(b);
 if(!ok||!same(temp,after)||running()||!same(path,now)||!same(backup,org)||
 !ReplaceFile(path,temp,NULL,0,NULL,NULL)){
 DeleteFile(temp);return L"替换未完成。请检查游戏是否退出、文件权限和备份。";}
 return same(path,after)?NULL:L"替换后校验失败。请勿启动游戏，请用 Steam 验证文件。";
}
static int probe(WCHAR*root){
 WCHAR p[N];if(!*root||wcslen(root)>500)return 0;
 swprintf(p,N,L"%ls\\steamapps\\common\\Sid Meier's Civilization VI\\Base\\Binaries\\Win64Steam\\" NAME,root);
 if(GetFileAttributes(p)==INVALID_FILE_ATTRIBUTES)return 0; wcscpy(path,p);return 1;
}
static void findgame(void){
 WCHAR root[N]={0},p[N];DWORD n=sizeof root;
 if(RegGetValue(HKEY_CURRENT_USER,L"Software\\Valve\\Steam",L"SteamPath",RRF_RT_REG_SZ,NULL,root,&n))return;
 for(WCHAR*s=root;*s;s++)if(*s=='/')*s='\\';
 if(probe(root)||wcslen(root)>500)return;
 swprintf(p,N,L"%ls\\steamapps\\libraryfolders.vdf",root);
 FILE*f=_wfopen(p,L"rb");if(!f)return;
 char line[4096];
 while(fgets(line,sizeof line,f)){
 char*q=strstr(line,"\"path\"");if(!q||!(q=strchr(q+6,'"')))continue;
 char*r=strchr(++q,'"');if(!r)continue;*r=0;
 char*t=q;for(char*s=q;*s;s++){if(*s=='\\'&&s[1]=='\\')s++;*t++=*s;}*t=0;
 if(MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,q,-1,p,N)&&probe(p))break;
 }fclose(f);
}
static HWND ctl(LPCWSTR type,LPCWSTR text,int x,int y,int w,int h,int id,DWORD flags,int f){
 HWND a=CreateWindowEx(0,type,text,WS_CHILD|WS_VISIBLE|flags,px(x),px(y),px(w),px(h),win,(HMENU)(INT_PTR)id,GetModuleHandle(NULL),NULL);
 SendMessage(a,WM_SETFONT,(WPARAM)fonts[f],1);return a;
}
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_DESTROY){PostQuitMessage(0);return 0;}
 if(m==WM_CTLCOLORSTATIC){
 SetTextColor((HDC)w,(HWND)l==status?RGB(0,110,104):RGB(32,50,76));
 SetBkColor((HDC)w,RGB(255,255,255));return (LRESULT)GetStockObject(WHITE_BRUSH);}
 if(m==WM_COMMAND&&HIWORD(w)==BN_CLICKED){
 int id=LOWORD(w);
 if(id==1){
 WCHAR tmp[N]={0};OPENFILENAME o={0};o.lStructSize=sizeof o;o.hwndOwner=h;o.lpstrFile=tmp;o.nMaxFile=N;
 o.lpstrFilter=NAME L"\0" NAME L"\0";o.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
 if(GetOpenFileName(&o)){wcscpy(path,tmp);refresh();}
 }else if(id==2){if(!*path)findgame();refresh();}
 else if(id==5){SendMessage(report,EM_SETSEL,0,-1);SendMessage(report,WM_COPY,0,0);SetFocus(report);}
 else if((id==3||id==4)&&IsWindowEnabled(id==3?apply:restore)){
 WCHAR ask[1600];swprintf(ask,1600,L"%ls\n\n%ls\n\n%ls\n%ls",id==3?L"将字体图集扩容到 4096？":L"还原为打补丁前的文件？",path,L"请先关闭游戏并暂停 Steam 更新。修改 EXE 可能导致启动失败。备份位置",backup);
 if(MessageBox(h,ask,TITLE,MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)==IDYES){
 LPCWSTR err=patch(id==3?4096:2048);refresh();
 MessageBox(h,err?err:(id==3?L"已扩容至 4096，文件校验通过。":L"已还原，与备份的 SHA256 一致。"),TITLE,MB_OK|(err?MB_ICONERROR:MB_ICONINFORMATION));}
 }return 0;}
 return DefWindowProc(h,m,w,l);
}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE prev,LPWSTR cmd,int show){
 if(BCryptOpenAlgorithmProvider(&provider,BCRYPT_SHA256_ALGORITHM,NULL,0)){MessageBox(NULL,L"无法初始化 SHA256",TITLE,MB_ICONERROR);return 1;}
 SetProcessDPIAware();HDC dc=GetDC(NULL);scale=GetDeviceCaps(dc,LOGPIXELSX);ReleaseDC(NULL,dc);
 WNDCLASS wc={0};wc.hInstance=inst;wc.lpszClassName=L"CivFontApp";wc.hCursor=LoadCursor(NULL,IDC_ARROW);wc.lpfnWndProc=proc;wc.hbrBackground=GetStockObject(WHITE_BRUSH);RegisterClass(&wc);
 DWORD style=WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;RECT r={0,0,px(680),px(446)};AdjustWindowRect(&r,style,0);
 win=CreateWindow(wc.lpszClassName,TITLE,style,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,NULL,NULL,inst,NULL);if(!win)return 1;
 for(int i=0;i<3;i++)fonts[i]=CreateFont(-px(i==0?15:i==1?23:13),0,0,0,i==1?700:400,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,i==2?L"Consolas":L"Microsoft YaHei UI");
 ctl(L"STATIC",L"文明 VI   /   中文字体缓存",26,20,430,36,0,0,1);
 ctl(L"STATIC",L"STEAM   ·   DX12    /    BETA  0.1",425,29,227,24,0,SS_RIGHT,2);
 ctl(L"STATIC",L"游戏主程序    CivilizationVI_DX12.exe",28,73,620,24,0,0,0);
 file=ctl(L"EDIT",L"",28,102,502,30,0,ES_READONLY|ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP,0);
 ctl(L"BUTTON",L"浏览…",540,99,112,35,1,WS_TABSTOP,0);
 status=ctl(L"STATIC",L"",27,159,630,37,0,0,1);
 detail=ctl(L"STATIC",L"",28,202,628,44,0,0,0);
 apply=ctl(L"BUTTON",L"安装 4096 补丁",28,255,208,43,3,WS_TABSTOP,0);
 restore=ctl(L"BUTTON",L"还原原版",246,255,174,43,4,WS_TABSTOP,0);
 ctl(L"BUTTON",L"重新检查",430,255,106,43,2,WS_TABSTOP,0);
 ctl(L"BUTTON",L"复制报告",546,255,106,43,5,WS_TABSTOP,0);
 report=ctl(L"EDIT",L"",28,322,625,51,0,ES_READONLY|ES_MULTILINE|WS_TABSTOP,2);
 ctl(L"STATIC",L"非官方测试版    ·    仅修改游戏 EXE 的两个字节    ·    纹理数据增加约 47 MiB",28,391,630,45,0,0,0);
 findgame();refresh();ShowWindow(win,SW_SHOW);MSG msg;
 while(GetMessage(&msg,NULL,0,0)>0){if(!IsDialogMessage(win,&msg)){TranslateMessage(&msg);DispatchMessage(&msg);}}
 return 0;
}
