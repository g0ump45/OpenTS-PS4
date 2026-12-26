#include "video.h"
#include <math.h>
#ifdef OPENTS_PS4
#include "menu_probe.h"
#include "fast_scale.h"
#endif

static SDL_Rect Frame_Source(const PortMasterVideo *video)
{
    return video->source.w || video->source.h ? video->source : (SDL_Rect){0, 0, video->width, video->height};
}

int PortMaster_RefreshVideo(PortMasterVideo *video)
{
    int width = 0, height = 0, window_width = 0, window_height = 0;
#ifdef OPENTS_PS4
    SDL_Surface *window_surface = video->window ? SDL_GetWindowSurface(video->window) : NULL;
    if (!window_surface || window_surface->w <= 0 || window_surface->h <= 0) return -1;
    width = window_surface->w; height = window_surface->h;
#else
    if (!video->renderer || SDL_GetRendererOutputSize(video->renderer, &width, &height) != 0 ||
        width <= 0 || height <= 0) return -1;
#endif
    SDL_GetWindowSize(video->window, &window_width, &window_height);
    SDL_Rect source = Frame_Source(video);
    if (source.x < 0 || source.y < 0 || source.w <= 0 || source.h <= 0 ||
        (Sint64)source.x + source.w > video->width || (Sint64)source.y + source.h > video->height)
        return SDL_SetError("Invalid presentation source");
    SDL_Rect destination = {0, 0, width, height};
    if ((Sint64)width * source.h > (Sint64)height * source.w)
        destination.w = SDL_max(1, (int)((Sint64)height * source.w / source.h));
    else
        destination.h = SDL_max(1, (int)((Sint64)width * source.h / source.w));
    destination.x = (width - destination.w) / 2;
    destination.y = (height - destination.h) / 2;
    /* Keep renderer coordinates in drawable pixels; input is converted explicitly. */
#ifdef OPENTS_PS4
    SDL_SetClipRect(window_surface, NULL);
#else
    if (SDL_RenderSetViewport(video->renderer, NULL) != 0 ||
        SDL_RenderSetClipRect(video->renderer, NULL) != 0 ||
        SDL_RenderSetScale(video->renderer, 1.0f, 1.0f) != 0) return -1;
#endif
    if (width != video->output_width || height != video->output_height ||
        window_width != video->window_width || window_height != video->window_height) {
        SDL_Rect viewport = {0, 0, width, height};
#ifndef OPENTS_PS4
        SDL_RenderGetViewport(video->renderer, &viewport);
#endif
        SDL_Log("OpenTS display update: window=%dx%d drawable=%dx%d viewport=%d,%d %dx%d frame=%dx%d dest=%d,%d %dx%d flags=0x%x",
            window_width, window_height, width, height, viewport.x, viewport.y, viewport.w, viewport.h,
            video->width, video->height, destination.x, destination.y, destination.w, destination.h,
            SDL_GetWindowFlags(video->window));
    }
    video->output_width = width;
    video->output_height = height;
    video->window_width = window_width;
    video->window_height = window_height;
    video->destination = destination;
    return 0;
}

SDL_bool PortMaster_MapWindow(PortMasterVideo *video, float x, float y, int *frame_x, int *frame_y)
{
    if (PortMaster_RefreshVideo(video) != 0 || video->window_width <= 0 || video->window_height <= 0 ||
        !isfinite(x) || !isfinite(y)) return SDL_FALSE;
    double dx = (double)x * video->output_width / video->window_width - video->destination.x;
    double dy = (double)y * video->output_height / video->window_height - video->destination.y;
    if (dx < 0 || dy < 0 || dx >= video->destination.w || dy >= video->destination.h) return SDL_FALSE;
    SDL_Rect source = Frame_Source(video);
    *frame_x = source.x + SDL_min(source.w - 1, (int)(dx * source.w / video->destination.w));
    *frame_y = source.y + SDL_min(source.h - 1, (int)(dy * source.h / video->destination.h));
    return SDL_TRUE;
}

int PortMaster_OpenVideo(PortMasterVideo *video, const char *title, int width, int height)
{
    if (width <= 0 || width > 3840 || height <= 0 || height > 2400 || (Sint64)width * height > 8294400)
        return SDL_SetError("Invalid framebuffer size");
    SDL_version version;
    SDL_GetVersion(&version);
    SDL_Log("OpenTS display-test 20261205-mp2 SDL=%u.%u.%u driver=%s requested=%dx%d",
        version.major, version.minor, version.patch, SDL_GetCurrentVideoDriver(), width, height);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "linear");
#ifdef OPENTS_PS4
    SDL_DisplayMode mode;
    int output_w=1920, output_h=1080;
    if (SDL_GetCurrentDisplayMode(0,&mode)==0 && mode.w>0 && mode.h>0) {output_w=mode.w;output_h=mode.h;}
    video->window=SDL_CreateWindow(title,SDL_WINDOWPOS_UNDEFINED,SDL_WINDOWPOS_UNDEFINED,output_w,output_h,0);
    if (!video->window) return -1;
    SDL_Surface *window_surface=SDL_GetWindowSurface(video->window);
    if (!window_surface) goto failure;
    /* The SDK SDL fork's software-renderer queue asserts while establishing
       the viewport. Use surface blits and the window framebuffer directly. */
    SDL_Log("PS4_VIDEO_BACKEND cached-nearest-scaler: no SDL renderer command queue");
#else
    video->window = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        width, height, SDL_WINDOW_FULLSCREEN_DESKTOP | SDL_WINDOW_ALLOW_HIGHDPI | SDL_WINDOW_RESIZABLE);
    if (!video->window) {
        SDL_Log("OpenTS fullscreen creation failed: %s; trying display-size borderless window", SDL_GetError());
        SDL_Rect bounds = {0, 0, width, height};
        SDL_GetDisplayBounds(0, &bounds);
        video->window = SDL_CreateWindow(title, bounds.x, bounds.y, bounds.w, bounds.h,
            SDL_WINDOW_BORDERLESS | SDL_WINDOW_ALLOW_HIGHDPI | SDL_WINDOW_RESIZABLE);
    }
    if (!video->window) return -1;
    /* Compositors may configure fullscreen after creation; never cancel a pending request. */
    for (int attempt = 0; attempt < 25; ++attempt) {
        SDL_PumpEvents();
        SDL_Delay(10);
    }
    video->renderer = SDL_CreateRenderer(video->window, -1, 0);
    if (!video->renderer) {
        SDL_Log("OpenTS renderer failed: %s; trying software", SDL_GetError());
        video->renderer = SDL_CreateRenderer(video->window, -1, SDL_RENDERER_SOFTWARE);
    }
#endif
    int output_width = 0, output_height = 0;
#ifdef OPENTS_PS4
    output_width = window_surface->w; output_height = window_surface->h;
#else
    if (!video->renderer) goto failure;
    if (SDL_GetRendererOutputSize(video->renderer, &output_width, &output_height) != 0 ||
        output_width <= 0 || output_height <= 0) goto failure;
#endif
    SDL_Rect bounds = {0};
    int display = SDL_GetWindowDisplayIndex(video->window);
    if (display >= 0) SDL_GetDisplayBounds(display, &bounds);
    SDL_RendererInfo info;
#ifdef OPENTS_PS4
    SDL_zero(info); info.name = "surface-blit"; info.flags = SDL_RENDERER_SOFTWARE;
#else
    if (SDL_GetRendererInfo(video->renderer, &info) != 0) goto failure;
#endif
    SDL_Log("OpenTS renderer=%s flags=0x%x display=%d bounds=%d,%d %dx%d initial drawable=%dx%d",
        info.name, info.flags, display, bounds.x, bounds.y, bounds.w, bounds.h, output_width, output_height);
    const char *layout = SDL_getenv("OPENTS_LAYOUT");
    if (!layout || !*layout) layout = video->requested_layout;
    if (layout && SDL_strcmp(layout, "custom") != 0) {
        width = 640;
        height = 480;
    }
    SDL_Log("OpenTS requested layout=%s frame=%dx%d", layout ? layout : "auto", width, height);
    /* Display bounds are screen coordinates, used only for the startup aspect ratio. */
    int aspect_width = bounds.w > 0 ? bounds.w : output_width;
    int aspect_height = bounds.h > 0 ? bounds.h : output_height;
    if (layout && SDL_strcmp(layout, "native") == 0 && output_width >= 640 && output_height >= 480 &&
        output_width >= output_height && output_width <= 3840 && output_height <= 2400 &&
        (Sint64)output_width * output_height <= 8294400) {
        width = output_width;
        height = output_height;
    } else if (!layout || (SDL_strcmp(layout, "safe") != 0 && SDL_strcmp(layout, "custom") != 0)) {
        width = SDL_max(width, SDL_min(1920, (int)(((Sint64)height * aspect_width + aspect_height / 2) / aspect_height)));
    }
#ifdef OPENTS_PS4
    video->frame_surface = SDL_CreateRGBSurfaceWithFormat(0, width, height, window_surface->format->BitsPerPixel, window_surface->format->format);
    if (!video->frame_surface) goto failure;
#else
    video->texture = SDL_CreateTexture(video->renderer, SDL_PIXELFORMAT_RGB565,
        SDL_TEXTUREACCESS_STREAMING, width, height);
    if (!video->texture && (width != 640 || height != 480)) {
        SDL_Log("OpenTS adaptive texture failed: %s; trying 640x480", SDL_GetError());
        width = 640;
        height = 480;
        video->texture = SDL_CreateTexture(video->renderer, SDL_PIXELFORMAT_RGB565,
            SDL_TEXTUREACCESS_STREAMING, width, height);
    }
    if (!video->texture) goto failure;
#endif
    video->width = width;
    video->height = height;
    if (PortMaster_RefreshVideo(video) != 0) goto failure;
    return 0;
failure:
    SDL_Log("OpenTS video failed: %s", SDL_GetError());
    PortMaster_CloseVideo(video);
    return -1;
}

int PortMaster_PresentFrame(PortMasterVideo *video, const void *pixels, int pitch)
{
    return PortMaster_PresentFrameWithCursor(video, pixels, pitch, NULL, 0, NULL);
}


/* Tactical controls are composed after battlefield zoom, before the cursor. */
static int Present_Tactical_UI(PortMasterVideo *video, SDL_Rect source) {
    if (!video->ui_pixels || video->ui_count<=0) return 0;
    if (video->ui_pitch<video->width*2 || source.w<=0 || source.h<=0) return -1;
#ifdef OPENTS_PS4
    SDL_Surface *output=SDL_GetWindowSurface(video->window);
    SDL_Surface *ui=SDL_CreateRGBSurfaceWithFormatFrom((void*)video->ui_pixels,video->width,video->height,16,video->ui_pitch,SDL_PIXELFORMAT_RGB565);
    if(!output||!ui){if(ui)SDL_FreeSurface(ui);return -1;}
#else
    if(!video->ui_texture)video->ui_texture=SDL_CreateTexture(video->renderer,SDL_PIXELFORMAT_RGB565,SDL_TEXTUREACCESS_STREAMING,video->width,video->height);
    if(!video->ui_texture)return -1;
#endif
    int result=0;
    for(int i=0;i<video->ui_count&&i<2;i++){
        SDL_Rect rect=video->ui_rects[i];
        if(rect.x<0||rect.y<0||rect.w<=0||rect.h<=0||rect.x+rect.w>video->width||rect.y+rect.h>video->height)continue;
        SDL_Rect dest={video->destination.x+(rect.x-source.x)*video->destination.w/source.w,
            video->destination.y+(rect.y-source.y)*video->destination.h/source.h,
            SDL_max(1,rect.w*video->destination.w/source.w),SDL_max(1,rect.h*video->destination.h/source.h)};
#ifdef OPENTS_PS4
        if(SDL_BlitScaled(ui,&rect,output,&dest)){result=-1;break;}
#else
        const void* pixels=(const unsigned char*)video->ui_pixels+rect.y*video->ui_pitch+rect.x*2;
        if(SDL_UpdateTexture(video->ui_texture,&rect,pixels,video->ui_pitch)||SDL_RenderCopy(video->renderer,video->ui_texture,&rect,&dest)){result=-1;break;}
#endif
    }
#ifdef OPENTS_PS4
    SDL_FreeSurface(ui);
#endif
    return result;
}

int PortMaster_PresentFrameWithCursor(PortMasterVideo *video, const void *pixels, int pitch,
    const void *cursor_rgba, int cursor_pitch, const SDL_Rect *cursor_rect)
{
#ifdef OPENTS_PS4
    if (!video->frame_surface || !pixels || pitch < video->width * 2 ||
#else
    if (!video->texture || !pixels || pitch < video->width * 2 ||
#endif
        (cursor_rgba && (!cursor_rect || cursor_rect->w <= 0 || cursor_rect->h <= 0 ||
            cursor_pitch < cursor_rect->w * 4))) {
        return SDL_SetError("Invalid RGB565 frame or RGBA cursor");
    }
#ifdef OPENTS_PS4
    if (PortMaster_RefreshVideo(video) != 0) return -1;
    SDL_Surface *output = SDL_GetWindowSurface(video->window);
    SDL_Surface *frame = video->frame_surface;
    if (!output) return -1;
    Uint64 const begin = SDL_GetPerformanceCounter();
    SDL_Rect source = Frame_Source(video), destination = video->destination;
    SDL_bool cropped = source.x != 0 || source.y != 0 || source.w != video->width || source.h != video->height;
    /* Only clear borders: the main image overwrites every pixel of destination. */
    SDL_Rect borders[] = {{0,0,output->w,destination.y},
        {0,destination.y+destination.h,output->w,output->h-destination.y-destination.h},
        {0,destination.y,destination.x,destination.h},
        {destination.x+destination.w,destination.y,output->w-destination.x-destination.w,destination.h}};
    Uint32 black = SDL_MapRGB(output->format,0,0,0);
    for (unsigned i=0;i<4;i++) if (borders[i].w>0 && borders[i].h>0 && SDL_FillRect(output,&borders[i],black)) return -1;
    if (output->format->BytesPerPixel == 4) {
        if (PS4_FastScale(&video->fast_scaler,0,pixels,pitch,video->width,video->height,source,output,destination)) return -1;
        if (!cropped && video->zoom_source.w>0 &&
            PS4_FastScale(&video->fast_scaler,1,pixels,pitch,video->width,video->height,video->zoom_source,output,video->zoom_destination)) return -1;
    } else {
        /* Retain the surface path for an unexpected output format. */
        if (frame->format->format != output->format->format) {
            SDL_Surface *replacement = SDL_CreateRGBSurfaceWithFormat(0,video->width,video->height,
                output->format->BitsPerPixel,output->format->format);
            if (!replacement) return -1;
            SDL_FreeSurface(frame);video->frame_surface=frame=replacement;
        }
        if (SDL_ConvertPixels(video->width,video->height,SDL_PIXELFORMAT_RGB565,pixels,pitch,
            frame->format->format,frame->pixels,frame->pitch)) return -1;
        if (SDL_BlitScaled(frame,&source,output,&destination)) return -1;
        if (!cropped && video->zoom_source.w>0 &&
            SDL_BlitScaled(frame,&video->zoom_source,output,&video->zoom_destination)) return -1;
    }
    if (Present_Tactical_UI(video, source)) return -1;
    if (cursor_rgba) {
        SDL_Surface *cursor = SDL_CreateRGBSurfaceWithFormatFrom((void *)cursor_rgba,
            cursor_rect->w, cursor_rect->h, 32, cursor_pitch, SDL_PIXELFORMAT_RGBA32);
        if (!cursor) return -1;
        SDL_Rect cursor_destination = {
            video->destination.x + (cursor_rect->x - source.x) * video->destination.w / source.w,
            video->destination.y + (cursor_rect->y - source.y) * video->destination.h / source.h,
            SDL_max(1, cursor_rect->w * video->destination.w / source.w),
            SDL_max(1, cursor_rect->h * video->destination.h / source.h)};
        SDL_SetClipRect(output, &video->destination);
        int result = SDL_SetSurfaceBlendMode(cursor, SDL_BLENDMODE_BLEND);
        if (result == 0) result = SDL_BlitScaled(cursor, NULL, output, &cursor_destination);
        SDL_SetClipRect(output, NULL); SDL_FreeSurface(cursor);
        if (result != 0) return -1;
    }
    Uint64 const composed = SDL_GetPerformanceCounter();
    if (SDL_UpdateWindowSurface(video->window) != 0) return -1;
    Uint64 const finished = SDL_GetPerformanceCounter();
    if (!video->timing_start) video->timing_start = begin;
    video->compose_ticks += composed - begin;
    video->update_ticks += finished - composed;
    ++video->timing_frames;
    double const frequency = (double)SDL_GetPerformanceFrequency();
    if ((finished - video->timing_start) / frequency >= 5.0) {
        SDL_Log("PS4_VIDEO_TIMING fps=%.1f compose_ms=%.2f update_ms=%.2f frames=%u output=%dx%d",
            video->timing_frames * frequency / (finished - video->timing_start),
            1000.0 * video->compose_ticks / frequency / video->timing_frames,
            1000.0 * video->update_ticks / frequency / video->timing_frames,
            video->timing_frames, output->w, output->h);
        video->timing_start = finished; video->compose_ticks = video->update_ticks = 0; video->timing_frames = 0;
    }
    OTPS4_Frame_Presented(video->window);
    return 0;
#else
    if (cursor_rgba && (!video->cursor_texture || video->cursor_texture_width != cursor_rect->w ||
        video->cursor_texture_height != cursor_rect->h)) {
        // Cursor dimensions do not affect the full-size UI texture. Keep it alive.
        if (video->cursor_texture) SDL_DestroyTexture(video->cursor_texture);
        video->cursor_texture = SDL_CreateTexture(video->renderer, SDL_PIXELFORMAT_RGBA32,
            SDL_TEXTUREACCESS_STREAMING, cursor_rect->w, cursor_rect->h);
        video->cursor_texture_width = cursor_rect->w;
        video->cursor_texture_height = cursor_rect->h;
        if (!video->cursor_texture || SDL_SetTextureBlendMode(video->cursor_texture, SDL_BLENDMODE_BLEND) != 0) {
            return -1;
        }
    }
    if (PortMaster_RefreshVideo(video) != 0) return -1;
    SDL_SetRenderDrawColor(video->renderer, 0, 0, 0, 255);
    SDL_Rect source = Frame_Source(video);
    SDL_bool const cropped = source.x != 0 || source.y != 0 || source.w != video->width || source.h != video->height;
    SDL_Texture *frame_texture = video->texture;
    const void *frame_pixels = pixels;
    if (cropped) {
        if (!video->presentation_texture || video->presentation_width != source.w || video->presentation_height != source.h) {
            if (video->presentation_texture) SDL_DestroyTexture(video->presentation_texture);
            video->presentation_texture = SDL_CreateTexture(video->renderer, SDL_PIXELFORMAT_RGB565,
                SDL_TEXTUREACCESS_STREAMING, source.w, source.h);
            video->presentation_width = source.w;
            video->presentation_height = source.h;
            if (!video->presentation_texture) return -1;
        }
        frame_texture = video->presentation_texture;
        frame_pixels = (const Uint8 *)pixels + (size_t)source.y * pitch + source.x * 2;
    }
    if (SDL_UpdateTexture(frame_texture, NULL, frame_pixels, pitch) != 0 ||
        (cursor_rgba && SDL_UpdateTexture(video->cursor_texture, NULL, cursor_rgba, cursor_pitch) != 0) ||
        SDL_RenderClear(video->renderer) != 0 ||
        SDL_RenderCopy(video->renderer, frame_texture, NULL,
            video->destination.w > 0 && video->destination.h > 0 ? &video->destination : NULL) != 0) return -1;
    if (!cropped && video->zoom_source.w > 0 &&
        SDL_RenderCopy(video->renderer, video->texture, &video->zoom_source, &video->zoom_destination) != 0) {
        return -1;
    }
    if (Present_Tactical_UI(video, source)) return -1;
    if (cursor_rgba) {
        SDL_Rect cursor_destination = {
            video->destination.x + (cursor_rect->x - source.x) * video->destination.w / source.w,
            video->destination.y + (cursor_rect->y - source.y) * video->destination.h / source.h,
            SDL_max(1, cursor_rect->w * video->destination.w / source.w),
            SDL_max(1, cursor_rect->h * video->destination.h / source.h)};
        if (SDL_RenderSetClipRect(video->renderer, &video->destination) != 0 ||
            SDL_RenderCopy(video->renderer, video->cursor_texture, NULL, &cursor_destination) != 0 ||
            SDL_RenderSetClipRect(video->renderer, NULL) != 0) return -1;
    }
    SDL_RenderPresent(video->renderer);
#ifdef OPENTS_PS4
    if (SDL_UpdateWindowSurface(video->window)!=0) return -1;
    OTPS4_Frame_Presented(video->window);
#endif
    return 0;
#endif
}

void PortMaster_CloseVideo(PortMasterVideo *video)
{
#ifdef OPENTS_PS4
    PS4_FreeScaler(video->fast_scaler);
    if (video->frame_surface) SDL_FreeSurface(video->frame_surface);
#endif
    if (video->ui_texture) SDL_DestroyTexture(video->ui_texture);
    if (video->cursor_texture) SDL_DestroyTexture(video->cursor_texture);
    if (video->presentation_texture) SDL_DestroyTexture(video->presentation_texture);
    if (video->texture) SDL_DestroyTexture(video->texture);
    if (video->renderer) SDL_DestroyRenderer(video->renderer);
    if (video->window) SDL_DestroyWindow(video->window);
    SDL_zero(*video);
}
