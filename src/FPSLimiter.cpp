#include "FPSLimiter.h"

#include <SDL2/SDL.h>

void FPSLimiter::TargetFPS(int fps)
{
    if (fps > 0)
    {
        _targetFrameTime = 1.0 / static_cast<double>(fps);
    }
    else
    {
        _targetFrameTime = 0.0;
    }
}

float FPSLimiter::FPS() const
{
    double frameTimeSum{ 0.0 };
    uint32_t frameTimeCount{ 0 };

    for (auto lastFrameTime : _lastFrameTimes)
    {
        if (lastFrameTime > 0.0)
        {
            frameTimeCount++;
            frameTimeSum += lastFrameTime;
        }
    }

    if (frameTimeCount == 0 || frameTimeSum <= 0.0)
    {
        return 0.0f;
    }

    return static_cast<float>(static_cast<double>(frameTimeCount) / frameTimeSum);
}

void FPSLimiter::StartFrame()
{
    _lastCounter = SDL_GetPerformanceCounter();
}

void FPSLimiter::EndFrame()
{
    const double freq = static_cast<double>(SDL_GetPerformanceFrequency());
    double frameTime = static_cast<double>(SDL_GetPerformanceCounter() - _lastCounter) / freq;

    if (_targetFrameTime > 0.0 && frameTime < _targetFrameTime)
    {
        const double remaining = _targetFrameTime - frameTime;
        const bool vsyncEnabled = SDL_GL_GetSwapInterval() != 0;

        // Leave ~1.5ms headroom when using SDL_Delay so macOS timer jitter doesn't
        // push us past the next vblank. When VSync is off, finish the tail accurately.
        if (remaining > 0.002)
        {
            const auto sleepMs = static_cast<uint32_t>((remaining - 0.0015) * 1000.0);
            if (sleepMs > 0)
            {
                SDL_Delay(sleepMs);
            }
        }

        if (!vsyncEnabled)
        {
            while (static_cast<double>(SDL_GetPerformanceCounter() - _lastCounter) / freq < _targetFrameTime)
            {
                // Short spin for sub-millisecond frame pacing when VSync is disabled.
            }
        }

        frameTime = static_cast<double>(SDL_GetPerformanceCounter() - _lastCounter) / freq;
    }

    _lastFrameTimes[_nextFrameTimesOffset] = frameTime;
    _nextFrameTimesOffset = (_nextFrameTimesOffset + 1) % 10;
}
