#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdatomic.h>

#define BUFFER_SIZE 2048

typedef struct {
    SDL_Window* mWindow;
    SDL_Renderer* mRenderer;
    
    SDL_AudioSpec mSpec;

    bool mRunning;

} SDLApplication; 


// will be used in creating the bars of the audio visualizer
typedef struct {
    int length; // length of the bar
    int position; // where each bar lies
} Bar;
    

// wav file
void Input(SDLApplication* app){

    

    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT){
            app->mRunning=false;
        } else if (event.type == SDL_EVENT_KEY_DOWN) {
            app->mRunning=false;
        } 
        //ring_buffer_write

    }
}

//
void Update(SDLApplication* app){
    //SDL_Log("Update");
}

void Render(SDLApplication* app, SDL_AudioStream* stream, Uint32 wav_len, Uint8* wav, Uint32* remaining, Uint32* bytes_sent, int Chunk_Bytes, int Min_Queued){

    
    

    //SDL_Log("Render");
    if (*bytes_sent < wav_len && SDL_GetAudioStreamQueued(stream) < Min_Queued) {
        SDL_Log("Ok");
        int bytes_to_send = SDL_min((int)*remaining, Chunk_Bytes);

        if (!(SDL_PutAudioStreamData(stream, wav + *bytes_sent, bytes_to_send))) {
            SDL_Log("Something went wrong with the audio stream");
            SDL_Quit();
        } else {

            SDL_Log("Processing Data");
            *bytes_sent += (Uint32)bytes_to_send;
            *remaining = *remaining - (Uint32)bytes_to_send;
        }
    } else {
        SDL_Log("Too much queued or song alr done");
    }
    
    SDL_SetRenderDrawColor(app->mRenderer, 0x00, 0xAA, 0xFF, 0xFF);
    SDL_RenderClear(app->mRenderer);

    SDL_RenderPresent(app->mRenderer);
}

    //main application loop

void Tick(SDLApplication* app, Uint8* wav, SDL_AudioStream* stream, Uint32 wave_len, Uint32* remaining, Uint32* bytes_sent, int Chunk_Bytes, int Min_Queued) {
    
    
    //SDL_Log("Tick");
    Input(app);
    Update(app);
    Render(app, stream, wave_len, wav, remaining, bytes_sent, Chunk_Bytes, Min_Queued);
}

void MainLoop(SDLApplication* app, Uint8* wav, SDL_AudioSpec* spec, Uint32 wav_len) {
    // create a buffer/window of audio data, and send it each tick
    
    SDL_AudioStream *stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, spec, NULL, NULL);

    if (!SDL_ResumeAudioStreamDevice(stream)) {
        SDL_Log("Cannot be unpaused");
    }

    Uint32 bytes_sent = 0;
    Uint32 remaining = wav_len - bytes_sent;
    const int CHUNK_BYTES = 1024 * SDL_AUDIO_FRAMESIZE(*spec);
    const int MIN_QUEUED = 8192;

    while(app->mRunning) {
        Tick(app, wav, stream, wav_len, &remaining, &bytes_sent, CHUNK_BYTES, MIN_QUEUED);
    }
}


void app_init(SDLApplication * app, const char* title) {
        SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO);
        app->mRunning = true;
        app->mWindow = SDL_CreateWindow("audioviz", 320, 240, SDL_WINDOW_RESIZABLE);    
        app->mRenderer = SDL_CreateRenderer(app->mWindow, NULL);

        if (app->mRenderer == NULL) {
            SDL_Log("Wrong");
        }
}

void app_destroyer(SDLApplication* app) {
    SDL_DestroyRenderer(app->mRenderer);
    SDL_DestroyWindow(app->mWindow);
    SDL_Quit();
}

int main(int argc, char* argv[]){


    SDLApplication app;
    app_init(&app, "title");
    
    Uint8 *wav = NULL;
    Uint32 wav_len = 0;
    if (!SDL_LoadWAV(argv[1], &app.mSpec, &wav, &wav_len)) {
        SDL_Log("Something went wrong loading the file");
        SDL_Quit();
        return 1;
    }

    
    
    MainLoop(&app, wav, &app.mSpec, wav_len);
    app_destroyer(&app);
    SDL_free(wav);
    return 0;

}
