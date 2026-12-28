#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdbool.h>
#include <math.h>
#include <stdatomic.h>
#include "kissfft/kiss_fftr.h"

#define TWO_PI 6.283185307179586
#define BUFFER_SIZE 2048
#define N 1638

typedef struct {
    SDL_Window* mWindow;
    SDL_Renderer* mRenderer;
    
    SDL_AudioSpec mSpec;
    float *mSamples;
    int mNumSamples;
    kiss_fftr_cfg mCfg;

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
    
    // add bytes from wav file to the stream, to be played
    if (*bytes_sent < wav_len && SDL_GetAudioStreamQueued(stream) < Min_Queued) {

        int bytes_to_send = SDL_min((int)*remaining, Chunk_Bytes);

        if (!(SDL_PutAudioStreamData(stream, wav + *bytes_sent, bytes_to_send))) {
            SDL_Log("Something went wrong with the audio stream");
            SDL_Quit();
        } else {

            *bytes_sent += (Uint32)bytes_to_send;
            *remaining = *remaining - (Uint32)bytes_to_send;
        }
    } 
    
    SDL_SetRenderDrawColor(app->mRenderer, 0x00, 0xAA, 0xFF, 0xFF);
    SDL_RenderClear(app->mRenderer);

    
    SDL_AudioSpec mono_spec = { SDL_AUDIO_F32, 1 , app->mSpec.freq};
    Uint8 *mono_bytes = NULL;
    int mono_len = 0;

    if (!SDL_ConvertAudioSamples(&app->mSpec, wav, wav_len, &mono_spec, &mono_bytes, &mono_len)) {
        SDL_Log("Issue with Conversion");
        return;
    }

    app->mSamples = (float *)mono_bytes;
    app->mNumSamples = mono_len / (int)sizeof(float);
    app->mCfg = kiss_fftr_alloc(N, 0, NULL, NULL);
    

    kiss_fft_scalar in[N];
    kiss_fft_cpx out[N / 2 + 1];

    int queued = SDL_GetAudioStreamQueued(stream);
    int pos = ((int)(*bytes_sent - queued) / SDL_AUDIO_FRAMESIZE(app->mSpec));

    for (int i = 0; i < N; i++) {
        float s = (pos + i < app->mNumSamples) ? app->mSamples[pos + i] : 0.0;
        double w = 0.5 * (1.0 - cos(TWO_PI * i / N));
        in[i] = (kiss_fft_scalar)(s * w);
        
    }
    
    

    

    kiss_fftr(app->mCfg, in, out);

    int lo = (int)ceil(40.0 * N / app->mSpec.freq);
    int hi = (int)floor(250.0 * N / app->mSpec.freq);

    double bass = 0.0;

    for (int k = lo; k <= hi; k++) {
        bass += (out[k].r * out[k].r) + (out[k].i * out[k].i);
    }

    float bass_rate = (float)(sqrt(bass) * 4.0 / N);
    static float smooth = 0.0;

    if (bass_rate > smooth) {
        smooth = bass_rate;
    } else  {
        smooth = smooth * 0.9 + bass_rate * 0.1;
    }

    float h = smooth * 200.0;
    if (h > 200.0) {
        h = 200.0;
    }
    
    SDL_SetRenderDrawColor(app->mRenderer, 255, 255, 255, 255);
    SDL_FRect rect = { 60.0, 220.0 - h, 200.0, h }; // last number is height
    SDL_RenderFillRect(app->mRenderer, &rect);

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
    SDL_DestroyAudioStream(stream);
}


void app_init(SDLApplication * app, const char* title) {
        SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO);
        app->mRunning = true;
        app->mWindow = SDL_CreateWindow("audioviz", 320, 240, SDL_WINDOW_RESIZABLE | SDL_WINDOW_BORDERLESS);    
        app->mRenderer = SDL_CreateRenderer(app->mWindow, NULL);
        
        if (app->mRenderer == NULL) {
            SDL_Log("Wrong");
        }
        SDL_SetRenderVSync(app->mRenderer, 1);
}

void app_destroyer(SDLApplication* app) {
    SDL_DestroyRenderer(app->mRenderer);
    SDL_DestroyWindow(app->mWindow);
    SDL_Quit();
}

int main(int argc, char* argv[]){

    if (argc < 2) {
        printf("no song provided");
        return 1;
    }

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
    kiss_fftr_free(app.mCfg);
    SDL_free(app.mSamples);
    app_destroyer(&app);
    SDL_free(wav);
    return 0;

}
