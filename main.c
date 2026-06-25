#include <stdio.h>
#include <stdbool.h>
#include <SDL2/SDL.h>
#include <stdint.h>
#include <SDL2/SDL_ttf.h>
#include "parser.h"
#include <string.h>

char input_buffer[256] = "";

// display constants 
const int SCREEN_WIDTH = 600;
const int SCREEN_HEIGHT = 800;

// button constants 
const int BTN_W = 80;
const int BTN_H = 80;
const int GAP = 10;

const int KEYPAD_W = 4 * BTN_W + 3 * GAP;
const int KEYPAD_H = 4 * BTN_H + 3 * GAP;

const int START_X = (SCREEN_WIDTH - KEYPAD_W) / 2;
const int START_Y = 250; // leaves space for display

// button definition
typedef struct{
    SDL_Rect rect;
    bool is_pressed;
    char value[2];
}button;

// Helper function to detect mouse within rectangle boundaries
bool is_mouse_inside(int x, int y, SDL_Rect rect){
    return (
        (x >= rect.x) && (x <= (rect.x + rect.w)) && 
        (y >= rect.y) && (y <= (rect.y + rect.h))
    );
}

void draw_text(SDL_Renderer* renderer, TTF_Font* font, const char* text, SDL_Rect rect, SDL_Color color){
    if (!font || !text) return;
    SDL_Surface* surface = TTF_RenderText_Blended(font, text, color);
    if (!surface) return;
    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
    if (!texture) { SDL_FreeSurface(surface); return; }

    SDL_Rect dst = {
        rect.x + (rect.w - surface->w) / 2,
        rect.y + (rect.h - surface->h) / 2,
        surface->w,
        surface->h
    };

    SDL_RenderCopy(renderer, texture, NULL, &dst);
    SDL_FreeSurface(surface);
    SDL_DestroyTexture(texture);
}

// Draw text right-aligned in rect; if too wide, clip from the start so the tail (most recent chars) are visible
void draw_text_right_clipped(SDL_Renderer* renderer, TTF_Font* font, const char* text, SDL_Rect rect, SDL_Color color){
    if (!font || !text) return;
    int maxw = rect.w - 8; // small padding
    if (maxw <= 0) return;

    int text_w, text_h;
    size_t len = strlen(text);
    const char* to_draw = text;

    if (TTF_SizeText(font, text, &text_w, &text_h) != 0) return;
    if (text_w > maxw){
        // find the smallest start index so substring fits
        for (size_t start = 1; start < len; ++start){
            const char* sub = text + start;
            if (TTF_SizeText(font, sub, &text_w, &text_h) == 0 && text_w <= maxw){
                to_draw = sub;
                break;
            }
        }
        // if none fits, show last single char
        if (TTF_SizeText(font, to_draw, &text_w, &text_h) != 0) return;
    }

    SDL_Surface* surface = TTF_RenderText_Blended(font, to_draw, color);
    if (!surface) return;
    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
    if (!texture) { SDL_FreeSurface(surface); return; }

    SDL_Rect dst = {
        rect.x + rect.w - surface->w - 8,
        rect.y + (rect.h - surface->h) / 2,
        surface->w,
        surface->h
    };

    SDL_RenderCopy(renderer, texture, NULL, &dst);
    SDL_FreeSurface(surface);
    SDL_DestroyTexture(texture);
}

int main(){
    if (SDL_Init(SDL_INIT_VIDEO) < 0){
        printf("SDL not initialized! SDL_ERROR: %s\n", SDL_GetError());
        return 1;
    }
    
    if (TTF_Init() < 0) {
        printf("TTF not initialized! TTF_ERROR: %s\n", TTF_GetError());
        SDL_Quit();
        return 1;
    }

    TTF_Font *font = TTF_OpenFont(
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", 28
    );
    if (!font) {
        printf("Font could not be opened! TTF_ERROR: %s\n", TTF_GetError());
        TTF_Quit();
        SDL_Quit();
        return 1;
    }

    // 2. Create the Window
    SDL_Window* window = SDL_CreateWindow(
        "Calculator",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        SCREEN_WIDTH,
        SCREEN_HEIGHT,
        SDL_WINDOW_SHOWN
    );

    if (window == NULL){
        printf("window coul not be created SDL_ERROR: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    
    // 3. initializing the renderer object
    SDL_Renderer* renderer = SDL_CreateRenderer(
        window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    );

    if (renderer == NULL) {
        printf("renderer could not be created SDL_ERROR: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        TTF_CloseFont(font);
        TTF_Quit();
        SDL_Quit();
        return 1;
    }

    // Define button location and size
    button buttons[] = {
    { .rect = {START_X + 0*(BTN_W+GAP), START_Y + 0*(BTN_H+GAP), BTN_W, BTN_H}, .is_pressed = false, .value = "7" },
    { .rect = {START_X + 1*(BTN_W+GAP), START_Y + 0*(BTN_H+GAP), BTN_W, BTN_H}, .is_pressed = false, .value = "8" },
    { .rect = {START_X + 2*(BTN_W+GAP), START_Y + 0*(BTN_H+GAP), BTN_W, BTN_H}, .is_pressed = false, .value = "9" },
    { .rect = {START_X + 3*(BTN_W+GAP), START_Y + 0*(BTN_H+GAP), BTN_W, BTN_H}, .is_pressed = false, .value = "/" },

    { .rect = {START_X + 0*(BTN_W+GAP), START_Y + 1*(BTN_H+GAP), BTN_W, BTN_H}, .is_pressed = false, .value = "4" },
    { .rect = {START_X + 1*(BTN_W+GAP), START_Y + 1*(BTN_H+GAP), BTN_W, BTN_H}, .is_pressed = false, .value = "5" },
    { .rect = {START_X + 2*(BTN_W+GAP), START_Y + 1*(BTN_H+GAP), BTN_W, BTN_H}, .is_pressed = false, .value = "6" },
    { .rect = {START_X + 3*(BTN_W+GAP), START_Y + 1*(BTN_H+GAP), BTN_W, BTN_H}, .is_pressed = false, .value = "*" },

    { .rect = {START_X + 0*(BTN_W+GAP), START_Y + 2*(BTN_H+GAP), BTN_W, BTN_H}, .is_pressed = false, .value = "1" },
    { .rect = {START_X + 1*(BTN_W+GAP), START_Y + 2*(BTN_H+GAP), BTN_W, BTN_H}, .is_pressed = false, .value = "2" },
    { .rect = {START_X + 2*(BTN_W+GAP), START_Y + 2*(BTN_H+GAP), BTN_W, BTN_H}, .is_pressed = false, .value = "3" },
    { .rect = {START_X + 3*(BTN_W+GAP), START_Y + 2*(BTN_H+GAP), BTN_W, BTN_H}, .is_pressed = false, .value = "-" },

    { .rect = {START_X + 0*(BTN_W+GAP), START_Y + 3*(BTN_H+GAP), BTN_W, BTN_H}, .is_pressed = false, .value = "C" },
    { .rect = {START_X + 1*(BTN_W+GAP), START_Y + 3*(BTN_H+GAP), BTN_W, BTN_H}, .is_pressed = false, .value = "0" },
    { .rect = {START_X + 2*(BTN_W+GAP), START_Y + 3*(BTN_H+GAP), BTN_W, BTN_H}, .is_pressed = false, .value = "=" },
    { .rect = {START_X + 3*(BTN_W+GAP), START_Y + 3*(BTN_H+GAP), BTN_W, BTN_H}, .is_pressed = false, .value = "+" },
};

    int button_count = sizeof(buttons) / sizeof(buttons[0]);
    
    bool is_running = true;
    SDL_Event event;

    while (is_running){
        int mouse_x, mouse_y;

        // get current mouse coordinated continously
        SDL_GetMouseState(&mouse_x, &mouse_y);
        SDL_SetRenderDrawColor(renderer, 150, 150, 150, 255);
        SDL_RenderClear(renderer);
        
        
        for (int i=0; i<button_count; i++){
            bool hovered = is_mouse_inside(mouse_x, mouse_y, buttons[i].rect);
            
            // Draw Button Body
            if (hovered){
                SDL_SetRenderDrawColor(renderer, 100, 100, 100, 255);
            } else{
                SDL_SetRenderDrawColor(renderer, 240, 150, 0, 255);
            }
            
            SDL_RenderFillRect(renderer, &buttons[i].rect);
            
            // draw white border
            SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
            SDL_RenderDrawRect(renderer, &buttons[i].rect);
            
            char label[2] = {(char)buttons[i].value[0], '\0'};
            draw_text(renderer, font, label, buttons[i].rect, (SDL_Color){255,255,255,255});
        }
        
        // calculator display for showing calculations 
        button c_display = { .rect = {START_X, START_Y - (BTN_H + GAP), KEYPAD_W, BTN_H}, .is_pressed = false, .value = " "};
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderFillRect(renderer, &c_display.rect);

        // draw display border 
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderDrawRect(renderer, &c_display.rect);    
        // render the current input_buffer text in black so it's visible on white display
        draw_text_right_clipped(renderer, font, input_buffer, c_display.rect, (SDL_Color){0,0,0,255});
        
        
        // event detection loop 
        while (SDL_PollEvent(&event)){
            if (event.type == SDL_QUIT){
                is_running = false;
            }
            
            if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT){
                for (int i=0; i<button_count; i++){
                    if (is_mouse_inside(event.button.x, event.button.y, buttons[i].rect)){
                        buttons[i].is_pressed = true;
                        const char *val = buttons[i].value;
                        if (val[0] == 'C'){
                            input_buffer[0] = '\0';
                        } else if (val[0] == '='){
                            if (input_buffer[0] != '\0'){
                                double res = expressionParser(input_buffer);
                                // format result into input_buffer
                                snprintf(input_buffer, sizeof(input_buffer), "%g", res);
                            }
                        } else {
                            size_t cur = strlen(input_buffer);
                            size_t add = strlen(val);
                            if (cur + add < sizeof(input_buffer) ){
                                strcat(input_buffer, val);
                            }
                        }
                    }
                }
            }
        }
        SDL_RenderPresent(renderer);
        
    }
    
    // Cleanup
    TTF_CloseFont(font);
    TTF_Quit();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    
    return 0;
}
