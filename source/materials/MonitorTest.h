bool liveTest=false;
// Behind the excluded window, alternate two solid synthetic backgrounds.
// No map, readback texture, screenshot, or pixel values leave the rendering device.
int testMonitor(HWND hwnd){
    RECT r{};GetWindowRect(hwnd,&r);
    HWND back=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,L"STATIC",L"",WS_POPUP,
        r.left,r.top,r.right-r.left,r.bottom-r.top,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    if(!back)throw E_FAIL;
    SetWindowPos(back,hwnd,0,0,0,0,SWP_NOSIZE|SWP_NOMOVE|SWP_SHOWWINDOW|SWP_NOACTIVATE);
    monitor.start(hwnd);
    auto ctx=renderer.ctx.Get();
    D3D11_QUERY_DESC desc{D3D11_QUERY_OCCLUSION,0};
    Ptr<ID3D11Query> query;check(gpu->CreateQuery(&desc,&query));
    for(int i=0;i<2;i++){
        HDC dc=GetDC(back);GetClientRect(back,&r);
        auto brush=CreateSolidBrush(i?RGB(20,10,248):RGB(248,10,20));
        FillRect(dc,&r,brush);DeleteObject(brush);ReleaseDC(back,dc);DwmFlush();
        auto deadline=GetTickCount64()+2600;
        bool found=false;int frames=0;
        while(GetTickCount64()<deadline&&!found){
            MSG m{};
            while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){
                if(m.message==WM_QUIT)return 1;
                TranslateMessage(&m);DispatchMessageW(&m);
            }
            if(!monitor.session)return 2;
            if(!monitor.frame(renderer)){Sleep(8);continue;}
            frames++;render(0);check(chain->Present(1,0));
            renderer.params.mode[3]=float(i==0);
            D3D11_RECT rect{int(230*scale),int(210*scale),int(250*scale),int(230*scale)};
            ctx->RSSetScissorRects(1,&rect);
            ctx->OMSetRenderTargets(0,nullptr,nullptr);
            ctx->Begin(query.Get());
            renderer.pass(renderer.probe.Get(),renderer.temp.rtv.Get(),renderer.input.srv.Get());
            ctx->End(query.Get());
            UINT64 matched=0;
            HRESULT hr;
            while((hr=ctx->GetData(query.Get(),&matched,sizeof(matched),0))==S_FALSE&&GetTickCount64()<deadline)Sleep(1);
            check(hr);
            found=matched>=UINT64((rect.right-rect.left)*(rect.bottom-rect.top)*.95);
        }
        fprintf(stdout,"Backdrop %d: %s (%d frames)\n",i,found?"pass":"failed",frames);
        if(!found){monitor.stop();DestroyWindow(back);DestroyWindow(hwnd);return 3;}
    }
    monitor.stop();DestroyWindow(back);DestroyWindow(hwnd);return 0;
}
