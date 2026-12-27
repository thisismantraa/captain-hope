/* Fenetre Windows "Ouvrir un fichier" pour choisir la ROM. */
#include <SDL.h>
#include <SDL_syswm.h>
#include <string>
#ifdef _WIN32
#include <commdlg.h>
std::string open_rom_dialog(SDL_Window*w,const char*title){
  wchar_t f[4096]=L"",t[128]; MultiByteToWideChar(CP_UTF8,0,title,-1,t,128); SDL_SysWMinfo i; SDL_VERSION(&i.version); HWND h=SDL_GetWindowWMInfo(w,&i)?i.info.win.window:0;
  OPENFILENAMEW o{}; o.lStructSize=sizeof o; o.hwndOwner=h; o.lpstrFile=f; o.nMaxFile=4096; o.lpstrTitle=t; o.lpstrFilter=L"ROM Mega Drive (*.md;*.bin;*.gen;*.smd)\0*.md;*.bin;*.gen;*.smd\0*.*\0*.*\0"; o.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|OFN_HIDEREADONLY;
  if(!GetOpenFileNameW(&o)) return ""; char u[12288]; WideCharToMultiByte(CP_UTF8,0,f,-1,u,sizeof u,0,0); return u; }
#else
std::string open_rom_dialog(SDL_Window*,const char*){ return ""; }
#endif
