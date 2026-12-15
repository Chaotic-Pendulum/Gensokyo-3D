    unique_ptr<Gdiplus::Bitmap> launchFrame;
    float launchProgress=0;
    wstring task=L"正在打开幻想乡";
    bool borderless=true;
    // The splash is composed off screen and copied to the window in one blit, so a
    // repaint never shows the cleared background before the picture is drawn.
    // The scaled launch picture is cached per client size.
    unique_ptr<Gdiplus::Bitmap> launchScaled,launchBuffer;
    void splash(HWND w){
        PAINTSTRUCT ps{};
        HDC dc=BeginPaint(w,&ps);
        RECT r{};GetClientRect(w,&r);
        float width=float(r.right),height=float(r.bottom);
        if(dc&&width>32&&height>32){
            const int iw=r.right,ih=r.bottom;
            if(!launchScaled||int(launchScaled->GetWidth())!=iw||int(launchScaled->GetHeight())!=ih){
                launchScaled=make_unique<Gdiplus::Bitmap>(iw,ih,PixelFormat32bppPARGB);
                Gdiplus::Graphics base(launchScaled.get());
                base.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBilinear);
                base.Clear(Gdiplus::Color(255,14,29,34));
                if(launchFrame&&launchFrame->GetLastStatus()==Gdiplus::Ok&&launchFrame->GetWidth()>0){
                    float scale=max(width/launchFrame->GetWidth(),height/launchFrame->GetHeight());
                    float cx=scale*launchFrame->GetWidth(),cy=scale*launchFrame->GetHeight();
                    base.DrawImage(launchFrame.get(),(width-cx)*.5f,(height-cy)*.5f,cx,cy);
                }
                Gdiplus::LinearGradientBrush veil(Gdiplus::PointF(0,0),Gdiplus::PointF(0,height),
                    Gdiplus::Color(18,6,15,19),Gdiplus::Color(202,4,16,23));
                base.FillRectangle(&veil,0.f,0.f,width,height);
                launchBuffer=make_unique<Gdiplus::Bitmap>(iw,ih,PixelFormat32bppPARGB);
            }
            {
            Gdiplus::Graphics canvas(launchBuffer.get());
            canvas.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
            canvas.SetCompositingMode(Gdiplus::CompositingModeSourceCopy);
            canvas.DrawImage(launchScaled.get(),0,0,iw,ih);
            canvas.SetCompositingMode(Gdiplus::CompositingModeSourceOver);
            const float unit=min(width/1280.f,height/720.f);
            float x=width*.08f,z=height*.78f;
            Gdiplus::SolidBrush cream(Gdiplus::Color(255,251,244,224)),red(Gdiplus::Color(255,222,81,51)),
                                faint(Gdiplus::Color(132,220,229,217)),gold(Gdiplus::Color(255,239,202,137));
            Gdiplus::Font title(L"SimSun",49.f*unit,Gdiplus::FontStyleRegular,Gdiplus::UnitPixel);
            Gdiplus::Font copy(L"Microsoft YaHei UI",15.f*unit,Gdiplus::FontStyleRegular,Gdiplus::UnitPixel);
            canvas.FillRectangle(&red,x+3*unit,z-78*unit,44*unit,3*unit);
            canvas.DrawString(L"幻 想 乡   ·   天 游",-1,&title,Gdiplus::PointF(x,z-61*unit),&cream);
            canvas.DrawString(task.c_str(),-1,&copy,Gdiplus::PointF(x+2*unit,z+23*unit),&gold);
            canvas.FillRectangle(&faint,x+3*unit,z+62*unit,width-2*x,1.5f*unit);
            canvas.FillRectangle(&cream,x+3*unit,z+61*unit,(width-2*x)*launchProgress,2.5f*unit);
            canvas.DrawString(L"博丽神社   /   实时取景",-1,&copy,Gdiplus::PointF(width-x-173*unit,z+23*unit),&cream);
            }
            Gdiplus::Graphics screen(dc);
            Gdiplus::CachedBitmap frame(launchBuffer.get(),&screen);
            screen.DrawCachedBitmap(&frame,0,0);
        }
        EndPaint(w,&ps);
    }
    void chapter(float f,const wchar_t* status){
        if(!window||testing||ready)return;
        launchProgress=f;task=status;
        events();
        RedrawWindow(window,nullptr,nullptr,RDW_INVALIDATE|RDW_UPDATENOW|RDW_NOERASE);
    }
    void toggleScreen(){
        if(!window||testing)return;
        borderless=!borderless;
        DWORD style=borderless?WS_POPUP:WS_OVERLAPPEDWINDOW;
        SetWindowLongPtrW(window,GWL_STYLE,style|WS_VISIBLE);
        int w=GetSystemMetrics(SM_CXSCREEN),h=GetSystemMetrics(SM_CYSCREEN);
        int a=borderless?w:int(w*.79f),b=borderless?h:int(h*.79f);
        SetWindowPos(window,nullptr,(w-a)/2,(h-b)/2,a,b,SWP_NOZORDER|SWP_FRAMECHANGED|SWP_SHOWWINDOW);
    }
