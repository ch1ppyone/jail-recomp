/* A single downscaled readback when the launcher requests a save preview.
 * Output width follows the actual aspect, not the integer target scale. */
static void jail_preview(SDL_GPUTexture *tex,Uint32 w,Uint32 h){
    static const char *dir;
    static int init;
    static Uint64 next;
    if(!init){dir=jail_display()?getenv("JAIL_SNAPSHOT_DIR"):NULL;init=1;}
    if(!dir || !tex || SDL_GetTicks()<next)return;
    next=SDL_GetTicks()+180;
    char request[2048],tmp[2048],out[2048];
    if(snprintf(request,sizeof request,"%s/capture",dir)>=(int)sizeof request ||
       !SDL_GetPathInfo(request,NULL))return;
    if(snprintf(tmp,sizeof tmp,"%s/preview.part",dir)>=(int)sizeof tmp ||
       snprintf(out,sizeof out,"%s/preview.bmp",dir)>=(int)sizeof out)return;
    Uint32 sw=480,sh=(Uint32)lroundf(sw*544.f/(960.f*window_aspect_widen()));
    SDL_GPUTextureCreateInfo ti={.type=SDL_GPU_TEXTURETYPE_2D,.format=SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
        .usage=SDL_GPU_TEXTUREUSAGE_COLOR_TARGET|SDL_GPU_TEXTUREUSAGE_SAMPLER,.width=sw,.height=sh,
        .layer_count_or_depth=1,.num_levels=1};
    SDL_GPUTransferBufferCreateInfo bi={.usage=SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD,.size=4*sw*sh};
    SDL_GPUTexture *small=SDL_CreateGPUTexture(gpu(),&ti);
    SDL_GPUTransferBuffer *buf=SDL_CreateGPUTransferBuffer(gpu(),&bi);
    SDL_GPUCommandBuffer *cmd=small && buf?SDL_AcquireGPUCommandBuffer(gpu()):NULL;
    if(cmd){
        SDL_GPUBlitInfo blit={.source={.texture=tex,.w=w,.h=h},.destination={.texture=small,.w=sw,.h=sh},
            .load_op=SDL_GPU_LOADOP_DONT_CARE,.filter=SDL_GPU_FILTER_LINEAR};
        SDL_BlitGPUTexture(cmd,&blit);
        SDL_GPUCopyPass *pass=SDL_BeginGPUCopyPass(cmd);
        if(pass){
            SDL_GPUTextureRegion src={.texture=small,.w=sw,.h=sh,.d=1};
            SDL_GPUTextureTransferInfo dst={.transfer_buffer=buf,.pixels_per_row=sw,.rows_per_layer=sh};
            SDL_DownloadFromGPUTexture(pass,&src,&dst);
            SDL_EndGPUCopyPass(pass);
            SDL_GPUFence *fence=SDL_SubmitGPUCommandBufferAndAcquireFence(cmd);
            if(fence){
                if(SDL_WaitForGPUFences(gpu(),true,&fence,1)){
                    Uint8 *px=SDL_MapGPUTransferBuffer(gpu(),buf,false);
                    if(px){
                        for(Uint32 i=0;i<sw*sh;i++)px[4*i+3]=255;
                        SDL_Surface *sf=SDL_CreateSurfaceFrom(sw,sh,SDL_PIXELFORMAT_ABGR8888,px,sw*4);
                        if(sf && SDL_SaveBMP(sf,tmp))SDL_RenamePath(tmp,out);
                        if(sf)SDL_DestroySurface(sf);
                        SDL_UnmapGPUTransferBuffer(gpu(),buf);
                    }
                }
                SDL_ReleaseGPUFence(gpu(),fence);
            }
        }else SDL_CancelGPUCommandBuffer(cmd);
    }
    if(small)SDL_ReleaseGPUTexture(gpu(),small);
    if(buf)SDL_ReleaseGPUTransferBuffer(gpu(),buf);
    SDL_RemovePath(request);
}
