// Standalone Windows viewer. Both the contents inventory and the renderer are built in.
// Only the explicitly listed game assets are accepted. No shell commands or credentials.
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#define NOMINMAX
#include "arrival.hpp"
#include <windowsx.h>
#include <objidl.h>
#include <gdiplus.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <shobjidl.h>
#include <shellapi.h>
#include <bcrypt.h>
#include <compressapi.h>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <iomanip>
#include <memory>
#include <set>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace arrival {
namespace fs=std::filesystem;
using std::string;
using std::wstring;
using std::vector;
using std::to_wstring;
using U64=std::uint64_t;
using U32=std::uint32_t;
using Byte=unsigned char;
constexpr U32 blockSize=4194304;
constexpr int heroId=201, inventoryId=202;
static const wstring baseURL=L"https://github.com/Chaotic-Pendulum/Gensokyo-3D/releases/";
static const wstring tag=L"skywalk-v1.1.1";
static const string prefix="Skywalk-1.1.1";
static const wstring directory=L"Skywalk-1.1.1";
struct Cancelled {};
struct Problem { wstring text; };
static void check(bool good,const wstring& error) { if(!good) throw Problem{error}; }
static wstring wide(const string& str) {
    int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,str.data(),int(str.size()),nullptr,0);
    check(n>0,L"资源名称无法读取。");
    wstring r(n,0);
    MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,str.data(),int(str.size()),r.data(),n);
    return r;
}
static string hex(const Byte* a,size_t size) {
    static constexpr char digits[]="0123456789abcdef";
    string r; r.reserve(2*size);
    for(size_t i=0;i<size;i++) { r+=digits[a[i]>>4]; r+=digits[a[i]&15]; }
    return r;
}
struct Hash {
    BCRYPT_HASH_HANDLE handle=nullptr;
    Hash(){
        static BCRYPT_ALG_HANDLE algorithm=[] {
            BCRYPT_ALG_HANDLE a=nullptr;
            check(BCryptOpenAlgorithmProvider(&a,BCRYPT_SHA256_ALGORITHM,nullptr,0)==0,L"系统未能初始化 SHA-256 校验。");
            return a;
        }();
        check(BCryptCreateHash(algorithm,&handle,nullptr,0,nullptr,0,0)==0,L"无法开始校验。");
    }
    void add(const void* data,size_t n){
        check(BCryptHashData(handle,(PUCHAR)data,ULONG(n),0)==0,L"数据校验中断。");
    }
    string finish(){
        Byte h[32];check(BCryptFinishHash(handle,h,sizeof(h),0)==0,L"无法完成数据校验。");
        return hex(h,32);
    }
    ~Hash(){if(handle)BCryptDestroyHash(handle);}
    Hash(const Hash&)=delete;
};
static string digest(const string& data){Hash h;h.add(data.data(),data.size());return h.finish();}
static std::pair<const void*,size_t> resource(int id) {
    auto h=GetModuleHandleW(nullptr);
    auto entry=FindResourceW(h,MAKEINTRESOURCEW(id),RT_RCDATA);
    check(entry!=nullptr,L"缺少应用内资源，请重新下载 Play-Gensokyo.exe。");
    auto memory=LoadResource(h,entry);
    check(memory!=nullptr,L"无法读取应用内资源。");
    return {LockResource(memory),size_t(SizeofResource(h,entry))};
}
static fs::path binary_dir() {
    wchar_t path[32768]{};
    auto n=GetModuleFileNameW(nullptr,path,32768);
    check(n && n<32768,L"找不到应用所在目录。");
    return fs::path(path).parent_path();
}
fs::path content_root(){return binary_dir()/directory;}
static fs::path downloads_dir(){
    PWSTR p=nullptr;
    if(FAILED(SHGetKnownFolderPath(FOLDERID_Downloads,KF_FLAG_DONT_VERIFY,nullptr,&p)))return {};
    fs::path r=p;CoTaskMemFree(p);return r;
}
struct Entry { string name; U64 size=0;string sha; };
struct Pack { string name;U64 size=0,raw=0;string sha;vector<Entry> files; };
struct Catalog {
    string id;
    vector<Pack> packs;
    U64 disk=0,network=0;
    explicit Catalog(){
        auto [p,n]=resource(inventoryId);
        string text((const char*)p,n);id=digest(text);
        std::istringstream stream(text);
        string version;stream>>version;
        check(version==prefix,L"安装包版本不一致。");
        std::set<string> names;
        string flag;
        const wstring error=L"内置文件清单损坏，请重新下载程序。";
        while(stream>>flag){
            if(flag=="P"){
                Pack pack;
                stream>>pack.name>>pack.size>>pack.raw>>pack.sha;
                char number[12];std::snprintf(number,sizeof(number),"-%02d.pak",int(packs.size())+1);
                check(bool(stream) && pack.name==prefix+number && pack.sha.size()==64 && pack.size>16 && pack.size<2147483648ULL && pack.raw>0,error);
                disk+=pack.raw;network+=pack.size;packs.push_back(std::move(pack));
            }else{
                Entry entry;
                stream>>entry.name>>entry.size>>entry.sha;
                check(bool(stream)&&flag=="F"&&!packs.empty()&&entry.size>0&&entry.sha.size()==64,error);
                auto& s=entry.name;
                check((s.rfind("data/",0)==0||s.rfind("shaders/",0)==0||s.rfind("取景簿/",0)==0)
                      && s.find("..")==string::npos && s.find(':')==string::npos && s.find('\\')==string::npos
                      && !s.empty() && s.back()!='/' && names.insert(s).second,error);
                packs.back().files.push_back(std::move(entry));
            }
        }
        for(auto& pack:packs){
            U64 total=0;for(auto& f:pack.files)total+=f.size;
            check(!pack.files.empty()&&total==pack.raw,error);
        }
        check(names.size()==2125 && !packs.empty(),error);
    }
};
static bool regular(const fs::path& f,U64 size){
    WIN32_FILE_ATTRIBUTE_DATA a{};
    return GetFileAttributesExW(f.c_str(),GetFileExInfoStandard,&a) &&
      (a.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))==0 &&
      ((U64(a.nFileSizeHigh)<<32)|a.nFileSizeLow)==size;
}
static bool directory_ok(const fs::path& f) {
    DWORD a=GetFileAttributesW(f.c_str());
    return a!=INVALID_FILE_ATTRIBUTES && (a&FILE_ATTRIBUTE_DIRECTORY) && !(a&FILE_ATTRIBUTE_REPARSE_POINT);
}
static bool small_matches(const fs::path& path,const string& wanted){
    if(!regular(path,wanted.size()))return false;
    std::ifstream f(path,std::ios::binary);
    string t(wanted.size(),'\0');
    return bool(f.read(t.data(),std::streamsize(t.size()))) && t==wanted;
}
static void ensure_dir(const fs::path& dir) {
    if(!directory_ok(dir)){
        check(CreateDirectoryW(dir.c_str(),nullptr)!=0 && directory_ok(dir),
              L"无法创建游戏目录。请将程序放到有写入权限的本地文件夹。");
    }
}
static fs::path stamp(const Pack& pack){return content_root()/(wide(pack.name)+L".ok");}
struct Output {
    fs::path target,tmp;
    HANDLE f=INVALID_HANDLE_VALUE;
    bool committed=false;
    Output(const fs::path& path):target(path){
        tmp=path;
        tmp+=L".new-"+to_wstring(GetCurrentProcessId())+L"-"+to_wstring(GetTickCount64());
        f=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
        check(f!=INVALID_HANDLE_VALUE,L"无法写入文件，请检查所在文件夹权限和可用空间。");
    }
    void write(const void* b,DWORD len){
        DWORD done=0;
        check(WriteFile(f,b,len,&done,nullptr)&&done==len,L"写入中断。请释放磁盘空间后重试。");
    }
    void commit(){
        check(CloseHandle(f)!=0,L"无法关闭临时文件。");f=INVALID_HANDLE_VALUE;
        DWORD a=GetFileAttributesW(target.c_str());
        check(a==INVALID_FILE_ATTRIBUTES||!(a&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)),L"目标不是普通文件，请换用空目录。");
        check(MoveFileExW(tmp.c_str(),target.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0,L"目标文件正在使用，请关掉其他查看器。");
        committed=true;
    }
    ~Output(){
        if(f!=INVALID_HANDLE_VALUE)CloseHandle(f);
        if(!committed)DeleteFileW(tmp.c_str());
    }
};
static void save_small(const fs::path& file,const string& value){
    Output out(file);out.write(value.data(),DWORD(value.size()));out.commit();
}
static void ensure_layout(const Catalog& catalog){
    auto dir=content_root();
    std::error_code ec;
    if (fs::exists(dir,ec)){
        check(directory_ok(dir),L"资源目录不能用快捷方式代替。");
        check(small_matches(dir/L"version.txt",catalog.id)||fs::is_empty(dir,ec),L"这里已有其他版本的同名文件夹。请将程序移动到新目录。");
    }else ensure_dir(dir);
    if(!small_matches(dir/L"version.txt",catalog.id))save_small(dir/L"version.txt",catalog.id);
    for(auto name:{L"data",L"data/ground",L"shaders",L"取景簿",L"runs"})ensure_dir(dir/name);
}
using Progress=std::function<void(U64)>;
static string file_hash(const fs::path& file,U64 n,const Progress& progress,vector<Byte>& block){
    std::ifstream in(file,std::ios::binary);
    check(bool(in),L"无法读取 "+file.filename().wstring());
    Hash h;U64 pos=0;
    while(pos<n) {
        auto piece=std::min<U64>(n-pos,block.size());
        check(bool(in.read((char*)block.data(),piece)),L"文件不完整，请检查下载。");
        h.add(block.data(),piece);pos+=piece;progress(pos);
    }
    return h.finish();
}
static bool pack_ready(const Pack& pack,bool thorough,const Progress& progress,vector<Byte>& buffer){
    if(!small_matches(stamp(pack),pack.sha))return false;
    U64 n=0;
    for(auto& f:pack.files){
        auto p=content_root()/wide(f.name);
        if(!regular(p,f.size))return false;
        if(thorough||p.extension()==L".cso"||p.extension()==L".tsv"){
            if(file_hash(p,f.size,[&](U64 a){progress(n+a);},buffer)!=f.sha)return false;
        }
        n+=f.size;
    }
    return true;
}
static bool ready(const Catalog& catalog,bool thorough,vector<Byte>& buffer){
    auto root=content_root();
    if(!directory_ok(root)||!small_matches(root/L"version.txt",catalog.id))return false;
    for(auto dir:{L"data",L"data/ground",L"shaders",L"取景簿",L"runs"})if(!directory_ok(root/dir))return false;
    for(auto& p:catalog.packs)if(!pack_ready(p,thorough,[](U64){},buffer))return false;
    return true;
}
struct Decompressor {
    DECOMPRESSOR_HANDLE handle=nullptr;
    Decompressor(){check(CreateDecompressor(COMPRESS_ALGORITHM_XPRESS_HUFF,nullptr,&handle)!=0,L"系统缺少 Windows 数据解压支持。");}
    ~Decompressor(){if(handle)CloseDecompressor(handle);}
};
static void read(std::istream& f,void* data,size_t n){
    if(!f.read((char*)data,std::streamsize(n)))throw Problem{L"资源包读取中断，请检查文件是否完整。"};
}
template<class T>static T read_n(std::istream& f){T v{};read(f,&v,sizeof(v));return v;}
static void install_pack(const Pack& pack,int id,const fs::path& file,vector<Byte>& block,const Progress& progress){
    auto root=content_root();
    check(regular(file,pack.size),L"资源包尺寸不对，请先完成下载。");
    check(file_hash(file,pack.size,progress,block)==pack.sha,L"资源包校验失败。请从下载页重新下载 "+wide(pack.name));
    std::ifstream f(file,std::ios::binary);
    const wstring error=L"资源包与游戏版本不符。";
    char magic[8];read(f,magic,8);
    check(!std::memcmp(magic,"GSPLAY01",8)&&read_n<U32>(f)==U32(id)&&read_n<U32>(f)==pack.files.size(),error);
    Decompressor decoder;
    U64 total=0;
    vector<Byte> plain(blockSize);
    for(auto& a:pack.files){
        auto n=read_n<std::uint16_t>(f);
        U64 size=read_n<U64>(f);
        Byte signature[32];read(f,signature,32);
        check(n==a.name.size() && size==a.size && hex(signature,32)==a.sha,error);
        string name(n,'\0');read(f,name.data(),n);check(name==a.name,error);
        const auto destination=root/wide(a.name);
        check(directory_ok(root)&&directory_ok(destination.parent_path()),L"资源路径已变化，请重新打开程序。");
        Output output(destination);
        Hash h;
        for(U64 pos=0;pos<a.size;){
            U32 len=read_n<U32>(f),stored=read_n<U32>(f);
            check(len>0&&len<=blockSize&&len<=a.size-pos&&stored>0&&stored<=len,error);
            read(f,block.data(),stored);
            Byte* ptr=block.data();
            if(len!=stored){
                SIZE_T got=0;
                check(Decompress(decoder.handle,ptr,stored,plain.data(),len,&got)&&got==len,error);
                ptr=plain.data();
            }
            h.add(ptr,len);output.write(ptr,len);pos+=len;total+=len;
            progress(pack.size+total);
        }
        check(h.finish()==a.sha,L"解压后校验失败，请检查存储空间。");
        output.commit();
    }
    check(total==pack.raw&&f.peek()==EOF,error);
    save_small(stamp(pack),pack.sha);
}

// The browser owns sign-in and network downloads. The game receives only finished,
// checksum-pinned asset packs. A user may instead choose a completely offline folder.
static wstring gib(U64 n){
    std::wostringstream s;s<<std::fixed<<std::setprecision(1)<<(n/1073741824.0)<<L" GiB";return s.str();
}
static wstring mib(U64 n){return to_wstring((n+524288)/1048576)+L" MiB";}
static fs::path choose_folder(HWND owner){
    IFileOpenDialog* dlg=nullptr;
    if(FAILED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&dlg))))return {};
    FILEOPENDIALOGOPTIONS flags=0;dlg->GetOptions(&flags);
    dlg->SetOptions(flags|FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM|FOS_PATHMUSTEXIST|FOS_DONTADDTORECENT);
    dlg->SetTitle(L"选择保存 Skywalk 资源包的文件夹");
    fs::path result;
    if(SUCCEEDED(dlg->Show(owner))){
        IShellItem* item=nullptr;
        if(SUCCEEDED(dlg->GetResult(&item))){
            PWSTR p=nullptr;
            if(SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH,&p))){
                result=p;CoTaskMemFree(p);
            }
            item->Release();
        }
    }
    dlg->Release();return result;
}
enum class Stage { Intro,Waiting,Working,Failed };
struct Panel {
    const Catalog& catalog;
    static constexpr int width=822,height=544;
    HWND wnd=nullptr;
    float scale=1;
    ULONG64 lastUpdate=0;
    Stage stage=Stage::Intro;
    IStream* stream=nullptr;
    std::unique_ptr<Gdiplus::Image> hero;
    int hover=-1,focus=0,pressed=-1,choice=-1;
    bool quit=false;
    wstring title,note,detail;
    float progress=0.f;
    int current=0;
    fs::path packFolder;
    using R=Gdiplus::RectF;
    R rect(int i)const{
        if(i==0)return {554,463,230,49};
        if(i==1)return {338,463,196,49};
        return {35,463,135,49};
    }
    int hit(int x,int y)const{
        for(int i=0;i<3;++i)if(rect(i).Contains(float(x)/scale,float(y)/scale))return i;
        return -1;
    }
    Panel(const Catalog& c):catalog(c){
        auto [bytes,count]=resource(heroId);
        stream=SHCreateMemStream((const BYTE*)bytes,UINT(count));
        if(stream)hero.reset(Gdiplus::Image::FromStream(stream,FALSE));
        if(hero&&hero->GetLastStatus()!=Gdiplus::Ok)hero.reset();
        title=L"首次进入幻想乡";
        note=L"用已登录 GitHub 的浏览器依次下载 "+to_wstring(c.packs.size())+L" 个资源包。已有资源可直接从文件夹导入。";
        detail=L"下载 "+gib(c.network)+L"     ·     安装 "+gib(c.disk)+L"     ·     完成后可离线游览";
    }
    ~Panel(){if(wnd)DestroyWindow(wnd);hero.reset();if(stream)stream->Release();}
    wstring action(int which)const{
        if(which==2)return L"打开下载页  ↗";
        if(which==1)return stage==Stage::Working?L"暂停并退出":L"选择资源包目录";
        if(stage==Stage::Intro)return L"准备并进入   →";
        if(stage==Stage::Waiting)return L"重新打开下载";
        if(stage==Stage::Failed)return L"重试";
        return L"正在准备";
    }
    void draw(Gdiplus::Graphics& g){
        using namespace Gdiplus;
        g.SetPageUnit(UnitPixel);g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
        g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        g.ScaleTransform(scale,scale);
        const Color ink(13,26,30),chalk(242,239,223),jade(158,218,190),quiet(167,187,185);
        g.Clear(ink);
        if(hero){
            float w=float(hero->GetWidth()),h=float(hero->GetHeight()),area=w*258.f/width;
            g.DrawImage(hero.get(),R(0,0,float(width),258),0,(h-area)*.51f,w,area,UnitPixel);
        }
        LinearGradientBrush shadow(R(0,0,width,258),Color(228,8,17,23),Color(5,9,24,28),LinearGradientModeHorizontal);
        shadow.SetWrapMode(WrapModeTileFlipXY);
        g.FillRectangle(&shadow,0,0,width,258);
        LinearGradientBrush fade(R(0,144,width,115),Color(0,13,26,30),ink,LinearGradientModeVertical);
        fade.SetWrapMode(WrapModeTileFlipXY);
        g.FillRectangle(&fade,0,144,width,115);
        auto label=[&](const wstring& s,const wchar_t* face,float sz,bool bold,Color c,R box,bool center=false){
            FontFamily family(face);SolidBrush brush(c);
            auto* f=family.IsAvailable()?&family:FontFamily::GenericSansSerif();
            Font font(f,sz,bold?FontStyleBold:FontStyleRegular,UnitPixel);
            StringFormat format;
            format.SetAlignment(center?StringAlignmentCenter:StringAlignmentNear);
            format.SetLineAlignment(StringAlignmentCenter);
            format.SetFormatFlags(StringFormatFlagsNoWrap);
            format.SetTrimming(StringTrimmingEllipsisCharacter);
            g.DrawString(s.c_str(),int(s.size()),&font,box,&format,&brush);
        };
        const auto ui=L"Microsoft YaHei UI";
        Pen gold(Color(217,193,138),1.6f);
        g.DrawLine(&gold,41,48,83,48);
        label(L"GENSOKYO    /    SKYWALK",L"Segoe UI",13,true,Color(237,215,172),{95,34,360,27});
        label(L"幻想乡",L"KaiTi",68,false,chalk,{32,64,251,96});
        label(L"天 游",ui,24,false,chalk,{260,94,128,48});
        label(L"33 个区域     /     9 条路线     /     25 对结界",ui,16,false,Color(220,231,216),{39,171,630,35});
        label(title,ui,24,true,chalk,{36,261,648,46});
        wstring count=current?to_wstring(current)+L" / "+to_wstring(catalog.packs.size()):L"1.1.1";
        label(count,L"Segoe UI",16,true,jade,{672,266,112,34},true);
        label(note,ui,15,false,Color(207,220,218),{37,315,753,32});
        SolidBrush bar(Color(40,61,64)),fill(stage==Stage::Failed?Color(241,175,126):jade);
        g.FillRectangle(&bar,40,364,742,4);
        g.FillRectangle(&fill,R(40,364,std::clamp(progress,0.f,1.f)*742,4));
        label(detail,ui,14,false,stage==Stage::Failed?Color(249,192,156):quiet,{37,382,748,32});
        Pen sep(Color(44,62,66));g.DrawLine(&sep,40,435,782,435);
        for(int i=0;i<3;++i){
            R r=rect(i);
            bool active=hover==i||focus==i;
            bool disabled=stage==Stage::Working&&i==0;
            auto fg=i==0?(disabled?quiet:ink):(active?chalk:quiet);
            if(i==0){
                SolidBrush btn(disabled?Color(32,52,57):active?jade:Color(142,197,175));
                g.FillRectangle(&btn,r);
            }else if(i==1){
                Pen p(active?jade:Color(79,110,107),1.f);g.DrawRectangle(&p,r);
            }
            label(action(i),ui,i==2?14.f:16.f,i==0,fg,r,i!=2);
        }
    }
    void invalidate(){if(wnd)InvalidateRect(wnd,nullptr,FALSE);}
    static LRESULT CALLBACK procedure(HWND w,UINT m,WPARAM a,LPARAM b){
        Panel* p=(Panel*)GetWindowLongPtrW(w,GWLP_USERDATA);
        if(m==WM_NCCREATE){p=(Panel*)((CREATESTRUCTW*)b)->lpCreateParams;SetWindowLongPtrW(w,GWLP_USERDATA,(LONG_PTR)p);}
        if(!p)return DefWindowProcW(w,m,a,b);
        auto locate=[&]{return p->hit(GET_X_LPARAM(b),GET_Y_LPARAM(b));};
        switch(m){
        case WM_CLOSE:p->quit=true;return 0;
        case WM_ERASEBKGND:return 1;
        case WM_PAINT:{
            PAINTSTRUCT ps{};HDC dc=BeginPaint(w,&ps);
            RECT bounds{};GetClientRect(w,&bounds);
            HDC memory=CreateCompatibleDC(dc);
            HBITMAP frame=CreateCompatibleBitmap(dc,bounds.right,bounds.bottom);
            HGDIOBJ old=SelectObject(memory,frame);
            {Gdiplus::Graphics render(memory);p->draw(render);}
            BitBlt(dc,0,0,bounds.right,bounds.bottom,memory,0,0,SRCCOPY);
            SelectObject(memory,old);DeleteObject(frame);DeleteDC(memory);
            EndPaint(w,&ps);return 0;
        }
        case WM_MOUSEMOVE:{
            int n=locate();if(n!=p->hover){p->hover=n;p->invalidate();}
            TRACKMOUSEEVENT event{sizeof(TRACKMOUSEEVENT),TME_LEAVE,w,0};TrackMouseEvent(&event);return 0;
        }
        case WM_MOUSELEAVE:p->hover=-1;p->invalidate();return 0;
        case WM_LBUTTONDOWN:p->pressed=locate();SetCapture(w);return 0;
        case WM_LBUTTONUP:{
            ReleaseCapture();int n=locate();
            if(n>=0&&n==p->pressed){p->choice=n;p->focus=n;p->invalidate();}
            p->pressed=-1;return 0;
        }
        case WM_KEYDOWN:
            if(a==VK_ESCAPE)p->quit=true;
            if(a==VK_RETURN||a==VK_SPACE)p->choice=p->focus;
            if(a==VK_TAB||a==VK_RIGHT||a==VK_LEFT){
                p->focus=(p->focus+((a==VK_LEFT||GetKeyState(VK_SHIFT)<0)?1:2))%3;p->invalidate();
            }
            return 0;
        case WM_SETCURSOR:
            if(LOWORD(b)==HTCLIENT&&p->hover>=0){SetCursor(LoadCursorW(nullptr,IDC_HAND));return TRUE;}
        }
        return DefWindowProcW(w,m,a,b);
    }
    void open(HINSTANCE h){
        WNDCLASSW wc{};
        wc.hInstance=h;wc.lpszClassName=L"GensokyoArrival";wc.lpfnWndProc=procedure;
        wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hIcon=LoadIconW(h,MAKEINTRESOURCEW(1));
        RegisterClassW(&wc);
        RECT desk{};SystemParametersInfoW(SPI_GETWORKAREA,0,&desk,0);
        HDC s=GetDC(nullptr);float dpi=float(GetDeviceCaps(s,LOGPIXELSX))/96.f;ReleaseDC(nullptr,s);
        scale=std::max(.6f,std::min({dpi,float(desk.right-desk.left-40)/width,float(desk.bottom-desk.top-80)/height}));
        RECT frame{0,0,LONG(width*scale+.5f),LONG(height*scale+.5f)};
        const DWORD styles=WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;
        AdjustWindowRect(&frame,styles,FALSE);
        int w=frame.right-frame.left,hh=frame.bottom-frame.top;
        wnd=CreateWindowExW(0,wc.lpszClassName,L"幻想乡 · 天游",styles,
            (desk.left+desk.right-w)/2,(desk.top+desk.bottom-hh)/2,w,hh,nullptr,nullptr,h,this);
        check(wnd!=nullptr,L"无法显示启动窗口。");
        ShowWindow(wnd,SW_SHOW);UpdateWindow(wnd);
    }
    void pump(unsigned wait=0){
        if(wait)MsgWaitForMultipleObjects(0,nullptr,FALSE,wait,QS_ALLINPUT);
        MSG m;
        while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){
            if(m.message==WM_QUIT){quit=true;break;}
            TranslateMessage(&m);DispatchMessageW(&m);
        }
        if(quit)throw Cancelled{};
        if(choice==2){
            choice=-1;
            ShellExecuteW(wnd,L"open",(baseURL+L"tag/"+tag).c_str(),nullptr,nullptr,SW_SHOWNORMAL);
        }
        if(stage==Stage::Working){
            if(choice==1)throw Cancelled{};
            choice=-1;
        }
    }
    bool request(){
        choice=-1;focus=0;invalidate();
        for(;;){
            pump(150);
            if(choice==0){choice=-1;return true;}
            if(choice==1){
                choice=-1;auto path=choose_folder(wnd);
                if(!path.empty()){packFolder=path;return false;}
            }
        }
    }
    void working(const Pack& p,int id,U64 completed,U64 offset){
        auto tick=GetTickCount64();
        if(tick-lastUpdate<60 && offset!=0 && offset!=p.raw+p.size)return;
        lastUpdate=tick;stage=Stage::Working;current=id;
        bool unpack=offset>=p.size;
        U64 local=unpack?offset-p.size:offset;
        U64 maximum=unpack?p.raw:p.size;
        title=unpack?L"正在还原场景":L"正在校验资源包";
        note=wide(p.name)+L"     ·     "+mib(local)+L" / "+mib(maximum);
        detail=L"完成后自动进入博丽神社。退出后会保留已经完成的资源包。";
        progress=float(double(completed+offset)/double(catalog.disk+catalog.network));
        invalidate();pump();
    }
};

// Only pinned filenames in user-selected directories, the executable directory, and
// the standard Downloads folder are considered. We never read browser profile data.
static fs::path locate(const Pack& pack,const fs::path& selected,const fs::path& downloads) {
    for(const auto& dir:{selected,binary_dir(),downloads}){
        if(dir.empty())continue;
        fs::path p=dir/wide(pack.name);
        fs::path best;
        FILETIME newest{};
        // Browsers may create a numbered copy on retry. Read only this pack's known names.
        for(int k=0;k<=4;k++){
            fs::path candidate=k?dir/(p.stem().wstring()+L" ("+to_wstring(k)+L")"+p.extension().wstring()):p;
            WIN32_FILE_ATTRIBUTE_DATA info{};
            if(regular(candidate,pack.size) && GetFileAttributesExW(candidate.c_str(),GetFileExInfoStandard,&info)
               && (best.empty()||CompareFileTime(&info.ftLastWriteTime,&newest)>0)){
                newest=info.ftLastWriteTime;best=candidate;
            }
        }
        if(!best.empty())return best;
    }
    return {};
}
static void download(const Pack& pack,Panel& panel){
    auto url=baseURL+L"download/"+tag+L"/"+wide(pack.name);
    auto response=ShellExecuteW(panel.wnd,L"open",url.c_str(),nullptr,nullptr,SW_SHOWNORMAL);
    check(INT_PTR(response)>32,L"无法打开浏览器。请从下载页保存资源包，再选取所在文件夹。");
}
static fs::path wait_for(const Pack& pack,int number,U64 completed,bool& autoFetch,Panel& panel,const fs::path& downloads){
    panel.stage=Stage::Waiting;panel.current=number;panel.focus=0;
    panel.title=L"等待浏览器完成下载";
    panel.note=wide(pack.name)+L"     ·     "+mib(pack.size)+L"     ·     下载后自动校验并继续";
    panel.detail=L"请在浏览器登录有权限的 GitHub 账号。另存到其他位置时，选择对应目录。";
    panel.progress=float(double(completed)/double(panel.catalog.disk+panel.catalog.network));
    panel.invalidate();panel.pump();
    if(autoFetch)download(pack,panel);
    else panel.title=L"未找到下一份本地资源";
    panel.invalidate();
    auto last=GetTickCount64();
    for(;;){
        auto p=locate(pack,panel.packFolder,downloads);
        if(!p.empty())return p;
        panel.pump(650);
        if(panel.choice==0){
            panel.choice=-1;autoFetch=true;
            if(GetTickCount64()-last>2000){
                download(pack,panel);last=GetTickCount64();
                panel.title=L"等待浏览器完成下载";panel.invalidate();
            }
        }else if(panel.choice==1){
            panel.choice=-1;auto d=choose_folder(panel.wnd);
            if(!d.empty())panel.packFolder=d;
        }
    }
}
static void install(const Catalog& catalog,Panel* panel,const fs::path& source,bool automatic,bool full,vector<Byte>& buffer) {
    ensure_layout(catalog);
    auto downloads=panel?downloads_dir():fs::path();
    U64 done=0;
    for(int id=1;id<=int(catalog.packs.size());++id){
        const Pack& pack=catalog.packs[id-1];
        const auto update=[&](U64 value){if(panel)panel->working(pack,id,done,value);};
        auto localSource=panel?panel->packFolder:source;
        if(!pack_ready(pack,full,[&](U64 pos){if(panel)panel->working(pack,id,done,0);},buffer)){
            auto p=locate(pack,localSource,downloads);
            std::error_code ec;
            const auto disk=fs::space(content_root(),ec);
            if(!ec){
                U64 extra=p.empty() && downloads.root_name()==content_root().root_name()?pack.size:0;
                check(disk.available>pack.raw+extra+(256ULL<<20),
                      L"磁盘空间不足。请腾出至少 "+gib(pack.raw+extra+(1ULL<<30))+L" 后重试。");
            }
            if(p.empty() && panel)p=wait_for(pack,id,done,automatic,*panel,downloads);
            check(!p.empty(),L"找不到 "+wide(pack.name));
            update(0);install_pack(pack,id,p,buffer,update);
        }
        done+=pack.size+pack.raw;
    }
    check(ready(catalog,false,buffer),L"仍有文件不完整，请再试一次。");
}

#ifdef SKYWALK_QA
static void capture(Panel& ui) {
    using namespace Gdiplus;
    CLSID encoder{0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
    for(int i=0;i<3;++i){
        if(i==1){
            ui.stage=Stage::Waiting;ui.title=L"等待浏览器完成下载";ui.current=2;
            ui.note=wide(ui.catalog.packs[1].name)+L"     ·     "+mib(ui.catalog.packs[1].size)+L"     ·     下载后自动校验并继续";
            ui.detail=L"请在浏览器登录有权限的 GitHub 账号。另存到其他位置时，选择对应目录。";ui.progress=.13f;
        }
        if(i==2) ui.working(ui.catalog.packs[2],3,ui.catalog.disk/3,ui.catalog.packs[2].size+100000000ULL);
        Bitmap b(Panel::width,Panel::height,PixelFormat32bppARGB);
        {Graphics g(&b);ui.draw(g);}
        auto output=binary_dir()/(L"setup-"+to_wstring(i)+L".png");
        check(b.Save(output.c_str(),&encoder,nullptr)==Ok,L"Preview failed.");
    }
}
#endif

int prepare(HINSTANCE instance,bool localOnly,const wstring& source,bool verifyOnly,bool repair){
    try{
        Catalog catalog;
        vector<Byte> buffer(blockSize);
#ifdef SKYWALK_QA
        Panel demo(catalog);
        demo.detail=L"安装在程序旁     ·     建议预留 "+gib(catalog.disk+catalog.network+(1ULL<<30))+L"     ·     完成后可离线游览";
        capture(demo);return 0;
#endif
        if(verifyOnly)return ready(catalog,true,buffer)?1:-1;
        if(!repair&&ready(catalog,false,buffer))return 1;
        if(localOnly){
            install(catalog,nullptr,source,false,repair,buffer);
            return 1;
        }
        Panel panel(catalog);
        auto downloads=downloads_dir();
        bool haveAll=true;
        U64 required=0;
        int finished=0;
        for(auto& pack:catalog.packs){
            if(!repair&&pack_ready(pack,false,[](U64){},buffer)){++finished;continue;}
            required+=pack.raw;
            if(locate(pack,{},downloads).empty()){
                haveAll=false;
                if(downloads.root_name()==binary_dir().root_name())required+=pack.size;
            }
        }
        if(haveAll){
            panel.title=L"已找到本地资源";
            panel.note=L"确认后在程序旁解包并校验，无需联网或安装其他软件。";
        }else if(finished){
            panel.title=L"继续准备幻想乡";
            panel.note=L"已完成 "+to_wstring(finished)+L" / "+to_wstring(catalog.packs.size())+L" 个资源包。确认后会跳过已完成的部分。";
        }
        panel.detail=L"安装在程序旁     ·     建议预留 "+gib(required+(1ULL<<30))+L"     ·     完成后可离线游览";
        if(repair){
            panel.title=L"检查并修复资源";
            panel.note=L"将逐一校验已安装的文件。只有缺失或损坏的资源包需要重新获取。";
        }
        panel.open(instance);
        for(;;){
            bool automatic=panel.request();
            try{
                install(catalog,&panel,{},automatic,repair,buffer);
                return 1;
            }catch(const Problem& e){
                panel.stage=Stage::Failed;panel.title=L"准备工作已暂停";
                panel.note=e.text;panel.detail=L"保留已完成的资源包。可重试或另选资源包所在的文件夹。";
            }catch(const std::exception&){
                panel.stage=Stage::Failed;panel.title=L"无法读写资源";
                panel.note=L"检查可用空间与文件夹权限后重试。";panel.detail=L"建议把程序放到一个有足够空间的本地目录下。";
            }
        }
    }catch(const Cancelled&){return 0;}
    catch(const Problem& e){
        if(!(localOnly||verifyOnly))MessageBoxW(nullptr,e.text.c_str(),L"幻想乡 · 天游",MB_OK|MB_ICONWARNING);
        return -1;
    }
}
} // namespace arrival
