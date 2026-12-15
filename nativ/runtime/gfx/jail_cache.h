/* Render thread only. Paths belong to the immutable texpack index. Keep
 * decoded surfaces, never GPU handles still referenced by a draw. */
enum { JAIL_CACHE_SLOTS=64, JAIL_CACHE_BYTES=96*1024*1024 };
typedef struct {
    const char *path;
    SDL_Surface *surface;
    uint64_t stamp;
    int alpha_checked;
} JailImage;
static JailImage decoded[JAIL_CACHE_SLOTS];
static uint64_t image_clock, image_hits;
static size_t image_bytes;
static void image_clear(void){
    if(image_hits)fprintf(stderr,"JAIL HD: %llu PNG decodes reused, %zu bytes retained at exit\n",
                          (unsigned long long)image_hits,image_bytes);
    for(int i=0;i<JAIL_CACHE_SLOTS;i++)if(decoded[i].surface)SDL_DestroySurface(decoded[i].surface);
}
static JailImage *image_find(const char *path,int need_alpha){
    for(int i=0;i<JAIL_CACHE_SLOTS;i++){
        JailImage *im=&decoded[i];
        if(im->path==path && (!need_alpha || im->alpha_checked)){
            im->stamp=++image_clock;
            image_hits++;
            if(image_hits==1 && getenv("RECOMP_TEXTURE_TRACE"))
                fprintf(stderr,"JAIL HD cache hit: %s\n",path);
            return im;
        }
    }
    return NULL;
}
static int image_keep(const char *path,SDL_Surface *surface,int checked){
    if(!surface)return 0;
    size_t bytes=(size_t)surface->pitch*surface->h;
    if(bytes>JAIL_CACHE_BYTES/2)return 0;
    if(!image_clock)atexit(image_clear);
    for(;;){
        JailImage *old=NULL,*empty=NULL;
        for(int i=0;i<JAIL_CACHE_SLOTS;i++){
            JailImage *im=&decoded[i];
            if(!im->surface)empty=im;
            else if(!old || im->stamp<old->stamp)old=im;
        }
        if(empty && image_bytes+bytes<=JAIL_CACHE_BYTES){
            *empty=(JailImage){path,surface,++image_clock,checked};
            image_bytes+=bytes;
            return 1;
        }
        if(!old)return 0;
        image_bytes-=(size_t)old->surface->pitch*old->surface->h;
        SDL_DestroySurface(old->surface);
        *old=(JailImage){0};
    }
}
