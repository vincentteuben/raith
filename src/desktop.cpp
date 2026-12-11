#include <SDL3/SDL.h>
#ifdef RAITH_GAME_STARTER
#include "raith_game.h"
#else
#include "application.h"
#endif
static constexpr int W=800,H=480;
static uint8_t buffer[W*H*2];
static uint16_t native[W*H];
int main(){
    if(!SDL_Init(SDL_INIT_VIDEO)) return 1;
    auto window=SDL_CreateWindow("RAITH",W,H,0);
    auto renderer=window?SDL_CreateRenderer(window,nullptr):nullptr;
    auto texture=renderer?SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGB565,SDL_TEXTUREACCESS_STREAMING,W,H):nullptr;
    if(!texture){SDL_Quit();return 1;}
    Framebuffer display(W,H,buffer); Contacts touch;
#ifdef RAITH_GAME_STARTER
    raith::Game game(display,touch);
#endif
    SDL_SetRenderVSync(renderer,1);
    bool running=true;
    while(running){
        SDL_Event e;
        while(SDL_PollEvent(&e)){
            if(e.type==SDL_EVENT_QUIT) running=false;
            if(e.type==SDL_EVENT_WINDOW_FOCUS_LOST) touch.reset();
            if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN || e.type==SDL_EVENT_MOUSE_BUTTON_UP)
                if(e.button.which!=SDL_TOUCH_MOUSEID && e.button.button==SDL_BUTTON_LEFT)
                    touch.update(0,int(e.button.x),int(e.button.y),e.type==SDL_EVENT_MOUSE_BUTTON_DOWN);
            if(e.type==SDL_EVENT_MOUSE_MOTION && e.motion.which!=SDL_TOUCH_MOUSEID && (e.motion.state&SDL_BUTTON_LMASK))
                touch.update(0,int(e.motion.x),int(e.motion.y),true);
            if(e.type==SDL_EVENT_FINGER_DOWN || e.type==SDL_EVENT_FINGER_MOTION || e.type==SDL_EVENT_FINGER_UP)
                touch.update(uint32_t(e.tfinger.fingerID)+1,int(e.tfinger.x*W),int(e.tfinger.y*H),e.type!=SDL_EVENT_FINGER_UP);
        }
        if(!running) break;
#ifdef RAITH_GAME_STARTER
        frame(game);
#else
        application(display,touch);
#endif
        for(int i=0;i<W*H;++i) native[i]=(uint16_t(buffer[2*i])<<8)|buffer[2*i+1];
        SDL_UpdateTexture(texture,nullptr,native,W*2);
        SDL_RenderClear(renderer);SDL_RenderTexture(renderer,texture,nullptr,nullptr);SDL_RenderPresent(renderer);
        SDL_Delay(1);
    }
    SDL_DestroyTexture(texture);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();
}
