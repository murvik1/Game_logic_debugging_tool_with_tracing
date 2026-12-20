#pragma once

#if defined(_WIN32) || defined(__CYGWIN__)
    #pragma warning(disable: 4251)
    #ifdef SUIK_EXPORTS
        #define SUIK_API __declspec(dllexport)
    #else
        #define SUIK_API __declspec(dllimport)
    #endif
#else
    #if __GNUC__ >= 4
        #define SUIK_API __attribute__((visibility("default")))
    #else
        #define SUIK_API
    #endif
#endif
