#pragma once

// Nachrichten abarbeiten, während ein Test wartet (JUCE erlaubt keine eigenen Nachrichtenschleifen mehr).

#include <juce_events/juce_events.h>
#ifdef _WIN32
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
 #undef near
 #undef far
 #undef small
#elif defined (__APPLE__)
 // nur diese zwei Namen: der ganze Header brächte einen zweiten Typ "Point" mit
 extern "C" const struct __CFString* const kCFRunLoopDefaultMode;
 extern "C" int CFRunLoopRunInMode (const struct __CFString*, double, unsigned char);
#else
 namespace juce::detail { bool dispatchNextMessageOnSystemQueue (bool returnIfNoPendingMessages); }
#endif

inline void pumpMessages (int milliseconds)
{
    const auto end = juce::Time::getMillisecondCounterHiRes() + milliseconds;
    do
    {
       #ifdef _WIN32
        MSG m;
        while (PeekMessageW (&m, nullptr, 0, 0, PM_REMOVE))
        {
            TranslateMessage (&m);
            DispatchMessageW (&m);
        }
       #elif defined (__APPLE__)
        CFRunLoopRunInMode (kCFRunLoopDefaultMode, 0.002, false);
       #else
        while (juce::Time::getMillisecondCounterHiRes() < end && juce::detail::dispatchNextMessageOnSystemQueue (true)) {}
       #endif
        juce::Thread::sleep (2);
    }
    while (juce::Time::getMillisecondCounterHiRes() < end);
}
