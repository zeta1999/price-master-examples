// SPDX-License-Identifier: Apache-2.0
// Copyright (c) Sibelius authors. Licensed under the Apache License, Version 2.0.
#pragma once
#define _CRT_SECURE_NO_WARNINGS
#include <string>
#include <thread>
#include <cstdint>
#include <algorithm>
#include <iostream>
#include <functional>
#include <unordered_map>
#include <memory>
#include <map>
#include <set>
#include <any>
#include <sstream>
#include <fstream>
#include <mutex>
#include <ctime>

// added
#include <cmath>
#include <cstring>

#ifdef __linux__ 
#include <unistd.h>
#include <execinfo.h> // Linux only!
#else
#ifdef _WIN32
#include <Windows.h>

#define timegm _mkgmtime
inline void gmtime_r(const time_t* _t, struct tm* _tm) {
	*_tm = *gmtime(_t);
}
/*
gmtime_r(&now, &tm_time);
std::tm* gmtime( const std::time_t* time );

https://stackoverflow.com/questions/12044519/what-is-the-windows-equivalent-of-the-unix-function-gmtime-r
gmtime_r() is the thread-safe version of gmtime(). The MSVC implementation of gmtime() is already thread safe, the returned struct tm* is allocated in thread-local storage.
That doesn't make it immune from trouble if the function is called multiple times on the same thread and the returned pointer is stored. You can use gmtime_s() instead. Closest to gmtime_r() but with the arguments reversed ;)
*/

// alternative: https://stackoverflow.com/questions/16647819/timegm-cross-platform
/*
time_t timegm(struct tm * a_tm)
{
	time_t ltime = mktime(a_tm);
	struct tm tm_val;
	gmtime_s(&tm_val, &ltime);
	int offset = (tm_val.tm_hour - a_tm->tm_hour);
	if (offset > 12)
	{
		offset = 24 - offset;
	}
	time_t utc = mktime(a_tm) - offset * 3600;
	return utc;
}
*/

#else
#include <mach-o/dyld.h>
#endif
#endif

#ifdef _WIN32
#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif
#endif

//#include "sajson.h"
//#include "picojson.h"

namespace Sibelius {
        /** 16 byte string -> 128 bit number! */
    struct key {
        uint8_t key_bytes[16];

        inline bool operator == (const key &k2) const {
            uint64_t h1 = *((const uint64_t *)(&key_bytes[0]));
            uint64_t h2 = *((const uint64_t *)(&key_bytes[8]));
            uint64_t j1 = *((const uint64_t *)(&k2.key_bytes[0]));
            uint64_t j2 = *((const uint64_t *)(&k2.key_bytes[8]));
            return (h1 == j1) && (h2 == j2);
        }

        inline bool operator != (const key &k2) const {
            return !(*this == k2);
        }

        template<size_t N>
        using char_n = char[N];

        template<size_t N>
        constexpr key(const char_n<N> &x) {
            static_assert(N <= 16);
            for (unsigned i=0; i< N; ++i) {
                key_bytes[i] = x[i];
            }
            for (unsigned i=N; i < 16; ++i) {
                key_bytes[i] = 0;
            }
        }

        inline key(const std::string &s) {
            // we truncate instead ~~ assert(s.size() < 16);
            for (unsigned i=0; i< std::min(s.size(), size_t(16UL)); ++i) {
                key_bytes[i] = s[i];
            }
            for (unsigned i=s.size(); i < 16; ++i) {
                key_bytes[i] = 0;
            }            
        }

        inline operator std::string() const {
            std::string rv;
            std::stringstream ss;
            for (unsigned i=0; i < 16; ++i) {
                if (key_bytes[i] != 0) {
                    ss << (char) key_bytes[i];
                }
            }
            return ss.str();
        }
    };
}

namespace std {
    template<>
    class hash<Sibelius::key> {
    public:
    /* adapted from https://lemire.me/blog/2018/08/15/fast-strongly-universal-64-bit-hashing-everywhere/
    long murmur64(long h) {
  h ^= h >>> 33;
  h *= 0xff51afd7ed558ccdL;
  h ^= h >>> 33;
  h *= 0xc4ceb9fe1a85ec53L;
  h ^= h >>> 33;
  return h;
    }
    */
        size_t operator()(const Sibelius::key &k) const {
            uint64_t h1 = *((const uint64_t *)(&k.key_bytes[0]));
            uint64_t h2 = *((const uint64_t *)(&k.key_bytes[8]));
            h1 ^= h1 >> 33;
            h1 *= 0xff51afd7ed558ccdL;
            h1 ^= h1 >> 33;
            h1 *= 0xc4ceb9fe1a85ec53L;
            h1 ^= h1 >> 33; 
            h2 ^= h1; // not sure it is THAT good but
            h2 ^= h2 >> 33;
            h2 *= 0xff51afd7ed558ccdL;
            h2 ^= h2 >> 33;
            h2 *= 0xc4ceb9fe1a85ec53L;
            h2 ^= h2 >> 33; 
            return h2; // obviously assuming size_t to be uint64_t
        }        
    };
}

namespace std {
    template<size_t N>
    using toutastring = char[N];
    template<size_t N>
    inline std::string to_string(const toutastring<N> t) { return std::string(t); }
    inline std::string to_string(const char* c) { return std::string(c); }
    inline std::string to_string(const std::string &s) { return s; }
}

namespace Sibelius {
    constexpr double pi = 3.14159265358979323846;
    constexpr double two_pi = 2.0*pi;
    constexpr double sqrt_two_pi = 2.5066282746310002; // osx/clang complains ... std::sqrt(two_pi);
    
    const char kPathSeparator =
#if defined _WIN32 || defined __CYGWIN__
    '\\';
#else
    '/';
#endif

    inline std::string directory_part(const std::string &filename) {
        std::string directory;
        const size_t last_slash_idx = filename.rfind(kPathSeparator);
        if (std::string::npos != last_slash_idx)
        {
            directory = filename.substr(0, last_slash_idx);
        }
        std::cerr << filename << " => " << directory << std::endl << std::flush;
        return directory;
    }

    inline std::string executable_path() {
       
#ifdef __unix__
 char buffer[1024] = {0};
        auto n = readlink("/proc/self/exe", buffer, sizeof(buffer));
        buffer[n] = 0;
        return directory_part(buffer);
#else
#ifdef _WIN32
		HMODULE hModule = GetModuleHandleA(NULL);
		char path[MAX_PATH];
		GetModuleFileNameA(hModule, path, MAX_PATH);
		return directory_part(path);
#else
char path[1024];
uint32_t size = sizeof(path);
if (_NSGetExecutablePath(path, &size) == 0)
    printf("executable path is %s\n", path);
else
    printf("buffer too small; need size %u\n", size);
//exit(1);
return directory_part(path);
#endif
#endif        
        
    }

    inline std::string readAllText(const std::string &s) {
        std::ifstream t(s);
        std::stringstream buffer;
        buffer << t.rdbuf();
        return buffer.str();

        //std::ifstream ifs (s);
        //std::string ss;
        //std::getline (ifs, ss, (char) ifs.eof());
        //return ss;
    }

    inline void writeAllText(const std::string &s, const std::string & txt) {
        std::ofstream t(s);
        t << txt;
        t.close();
    }

    /** Singleton */
    template<typename T, typename X>
    class _Singleton {
        static constexpr uint64_t magic = 0xcafecafefecafeca;
        static uint64_t nifty;
        static T* ptr;
        struct ResourceManager {
            inline T& get() {
                if (nifty != magic) {
                    nifty = magic;
                    ptr = new T();
                }
                return *ptr;
            }
            inline ~ ResourceManager() {
                if (nifty == magic) {
                    delete ptr;
                    ptr = nullptr;
                    nifty = 0;
                }
            }
        };
        static ResourceManager rm;
    public:
        static inline T& get() {
            return rm.get();
        }
    };
    template<typename T, typename X>
    uint64_t _Singleton<T,X>::nifty;
    template<typename T, typename X>
    T* _Singleton<T,X>::ptr;
    template<typename T, typename X>
    typename _Singleton<T,X>::ResourceManager _Singleton<T,X>::rm;
    template<typename T>
    using Singleton = _Singleton<T, int>;

#ifndef SWIG
    template<typename U>
    inline decltype(auto) StringConstructor(const U &u) {
        return [u]() { return std::to_string(u); };
    }
    template<typename U, typename U2>
    inline decltype(auto) StringConstructor(const U &u, const U2 &u2) {
        return [u, u2]() { return std::to_string(u) + " " + std::to_string(u2); };
    }
    template<typename U, typename U2, typename U3>
    inline decltype(auto) StringConstructor(const U &u, const U2 &u2, const U3 & u3) {
        return [u, u2, u3]() { return std::to_string(u) + " " + std::to_string(u2) + " " + std::to_string(u3); };
    }

        template<typename U, typename U2, typename U3, typename U4>
    inline decltype(auto) StringConstructor(const U &u, const U2 &u2, const U3 &u3, const U4 &u4) {
        return [u, u2, u3, u4]() { return std::to_string(u) + " " + std::to_string(u2)+ " " + std::to_string(u3) + " " + std::to_string(u4); };
    }
        template<typename U, typename U2, typename U3, typename U4, typename U5>
    inline decltype(auto) StringConstructor(const U &u, const U2 &u2, const U3 &u3, const U4 &u4, const U5 &u5) {
        return [u, u2, u3, u4, u5]() { return std::to_string(u) + " " + std::to_string(u2)+ " " + std::to_string(u3) + " " + std::to_string(u4)
            + " " + std::to_string(u5); };
    }

        template<typename U, typename U2, typename U3, typename U4, typename U5, typename U6>
    inline decltype(auto) StringConstructor(const U &u, const U2 &u2, const U3 &u3, const U4 &u4, const U5 &u5, const U6 &u6) {
        return [u, u2, u3, u4, u5, u6]() { return std::to_string(u) + " " + std::to_string(u2)+ " " + std::to_string(u3) + " " + std::to_string(u4)
            + " " + std::to_string(u5) + " " + std::to_string(u6); };
    }

        template<typename U, typename U2, typename U3, typename U4, typename U5, typename U6, typename U7>
    inline decltype(auto) StringConstructor(const U &u, const U2 &u2, const U3 &u3, const U4 &u4, const U5 &u5, const U6 &u6, const U7 &u7) {
        return [u, u2, u3, u4, u5, u6, u7]() { return std::to_string(u) + " " + std::to_string(u2)+ " " + std::to_string(u3) + " " + std::to_string(u4)
            + " " + std::to_string(u5) + " " + std::to_string(u6) + " " + std::to_string(u7); };
    }

        template<typename U, typename U2, typename U3, typename U4, typename U5, typename U6, typename U7, typename U8>
    inline decltype(auto) StringConstructor(const U &u, const U2 &u2, const U3 &u3, const U4 &u4, const U5 &u5, const U6 &u6, const U7 &u7, const U8 &u8) {
        return [u, u2, u3, u4, u5, u6, u7, u8]() { return std::to_string(u) + " " + std::to_string(u2)+ " " + std::to_string(u3) + " " + std::to_string(u4)
            + " " + std::to_string(u5) + " " + std::to_string(u6) + " " + std::to_string(u7) + " " + std::to_string(u8); };
    }

        template<typename U, typename U2, typename U3, typename U4, typename U5, typename U6, typename U7, typename U8, typename U9>
    inline decltype(auto) StringConstructor(const U &u, const U2 &u2, const U3 &u3, const U4 &u4, const U5 &u5, 
    const U6 &u6, const U7 &u7, const U8 &u8, const U9 &u9) {
        return [u, u2, u3, u4, u5, u6, u7, u8, u9]() { return std::to_string(u) + " " + std::to_string(u2)+ " " + std::to_string(u3) + " " + std::to_string(u4)
            + " " + std::to_string(u5) + " " + std::to_string(u6)
             + " " + std::to_string(u7) + " " + std::to_string(u8) + " " + std::to_string(u9); };
    }
#endif 
    template<typename F>
    inline void LogStringConstructor(F &&f) {
        auto msg = f();
        std::cout << msg << std::endl << std::flush;
    }

    template<typename... T>
    inline void Log(T&&... log) {
        LogStringConstructor(StringConstructor(std::forward<T>(log)...));
    }

    inline void Error(const std::string &msg) {
        Log("Error", msg);

#ifdef __linux__
        // backtrace info...
        void *array[10] = {0};
        size_t size = backtrace(array, 10);
        backtrace_symbols_fd(array, size, STDERR_FILENO);
#endif  

        throw std::logic_error(msg);
    }

    class TimerCounters {
        struct timing {
            uint64_t cumulative = {0};
            uint64_t iter = {0};
        };
        std::unordered_map<key, timing> timings;
        std::mutex mx;
    public:
        inline void add_counter(const key &s, uint64_t c) {
            std::lock_guard<std::mutex> lck(mx);
            auto it = timings.find(s);
            if (it == timings.end()) {
                timings.emplace(s, timing {c, 1});
            } else {
                it->second.cumulative += c;
                it->second.iter ++;
            }
        }

        inline ~TimerCounters() {
            std::lock_guard<std::mutex> lck(mx);
            for (auto &kp: timings) {
                Log("Timing:", std::string(kp.first), "=", kp.second.cumulative, " (", kp.second.iter, " time[s] )", 
                    double(kp.second.cumulative)/1.0e9, "seconds");
            }
        }
    };

    class Timer {
#ifndef SWIG         
        uint64_t t0 = std::chrono::high_resolution_clock::now().time_since_epoch().count();
        uint64_t t1 = {0};
        key str;
#endif
    public:
        inline Timer(const key &k) : str(k) {}
        inline ~Timer() {
            t1 = std::chrono::high_resolution_clock::now().time_since_epoch().count();
            Singleton<TimerCounters>::get().add_counter(str, t1 - t0);
        }
    };

#define SibeliusAssert(X) \
    if (!(X)) Sibelius::Error(__FILE__ + std::string(":")+ std::to_string(__LINE__) + ":" + std::string(#X))

#ifndef SWIG
    template <typename T>
    struct function_traits : public function_traits<decltype(&T::operator())>
    {};

    template <typename ClassType, typename ReturnType, typename... Args>
    struct function_traits<ReturnType(ClassType::*)(Args...) const>
    {
        using result_type = ReturnType;
        using arg_tuple = std::tuple<Args...>;
        static constexpr auto arity = sizeof...(Args);
    };

    template <typename R, typename ... Args>
    struct function_traits<R(&)(Args...)>
    {
        using result_type = R;
        using arg_tuple = std::tuple<Args...>;
        static constexpr auto arity = sizeof...(Args);
    };

    template <typename R, typename ... Args>
    struct function_traits<std::function<R(Args...)>>: public function_traits<R(&)(Args...)> {};
#endif 

    struct TypeSystem {
        struct A {};
        struct B {};
        struct C {};

        template<typename T>
        struct TypeInfo {
            inline static std::string describe() {
                return typeid(T).name();
            }
        };

        template<typename T>
        struct Erasure {
            using erased = std::any;
        };
    };

    template<>
    struct TypeSystem::TypeInfo<TypeSystem::A> {
        inline static std::string describe() {
            return "(template A)";
        }    
    };

    template<>
    struct TypeSystem::TypeInfo<TypeSystem::B> {
        inline static std::string describe() {
            return "(template B)";
        }    
    };

    template<>
    struct TypeSystem::TypeInfo<TypeSystem::C> {
        inline static std::string describe() {
            return "(template C)";
        }    
    };

    template<>
    struct TypeSystem::TypeInfo<uint8_t> {
        inline static std::string describe() {
            return "uint8_t";
        }
    };

    template<>
    struct TypeSystem::TypeInfo<uint16_t> {
        inline static std::string describe() {
            return "uint16_t";
        }
    };

    template<>
    struct TypeSystem::TypeInfo<uint32_t> {
        inline static std::string describe() {
            return "uint32_t";
        }
    };

    template<>
    struct TypeSystem::TypeInfo<uint64_t> {
        inline static std::string describe() {
            return "uint64_t";
        }
    };

    template<>
    struct TypeSystem::TypeInfo<std::any> {
        inline static std::string describe() {
            return "any";
        }
    };

#if 0
    template<>
    struct TypeSystem::TypeInfo<picojson::value> {
        inline static std::string describe() {
            return "json";
        }
    };
#endif

    template <typename T>
    struct TypeSystem::TypeInfo<std::function<T()>> {
        inline static std::string describe() {
            return "(function " + TypeInfo<T>::describe() + ")";
        }
    };

    template <typename T, typename U>
    struct TypeSystem::TypeInfo<std::function<T(const U&)>> {
        inline static std::string describe() {
            return "(function " + TypeInfo<T>::describe() + " " + TypeInfo<U>::describe() + ")";
        }
    };

    template <typename T, typename U>
    struct TypeSystem::TypeInfo<std::function<T(U)>> {
        inline static std::string describe() {
            return "(function " + TypeInfo<T>::describe() + " " + TypeInfo<U>::describe() + ")";
        }
    };

    template <typename T, typename U, typename U2>
    struct TypeSystem::TypeInfo<std::function<T(const U&, const U2 &)>> {
        inline static std::string describe() {
            return "(function " + TypeInfo<T>::describe() + " " + TypeInfo<U>::describe() + " " + TypeInfo<U2>::describe() + ")";
        }
    };

    template <typename T, typename U, typename U2, typename U3>
    struct TypeSystem::TypeInfo<std::function<T(const U&, const U2 &, const U3&)>> {
        inline static std::string describe() {
            return "(function " + TypeInfo<T>::describe() + " " + TypeInfo<U>::describe() + " " + TypeInfo<U2>::describe() + " " + TypeInfo<U3>::describe() + ")";
        }
    };

    template <typename T, typename U, typename U2, typename U3, typename U4>
    struct TypeSystem::TypeInfo<std::function<T(const U&, const U2 &, const U3&, const U4&)>> {
        inline static std::string describe() {
            return "(function " + TypeInfo<T>::describe() + " " + TypeInfo<U>::describe() +
             " " + TypeInfo<U2>::describe() + " " + TypeInfo<U3>::describe() + " " + TypeInfo<U4>::describe() + ")";
        }
    };

    template <typename T, typename U, typename U2, typename U3, typename U4, typename U5>
    struct TypeSystem::TypeInfo<std::function<T(const U&, const U2 &, const U3&, const U4&, const U5&)>> {
        inline static std::string describe() {
            return "(function " + TypeInfo<T>::describe() + " " + TypeInfo<U>::describe() +
             " " + TypeInfo<U2>::describe() + " " + TypeInfo<U3>::describe() + " " + TypeInfo<U4>::describe() + " " + TypeInfo<U5>::describe() + ")";
        }
    };

    template <typename T, typename U, typename U2>
    struct TypeSystem::TypeInfo<std::function<T(U, U2)>> {
        inline static std::string describe() {
            return "(function " + TypeInfo<T>::describe() + " " + TypeInfo<U>::describe() + " " + TypeInfo<U2>::describe() + ")";
        }
    };

    template <typename T, typename U, typename U2, typename U3>
    struct TypeSystem::TypeInfo<std::function<T(U, U2, U3)>> {
        inline static std::string describe() {
            return "(function " + TypeInfo<T>::describe() + " " + TypeInfo<U>::describe() + " " + TypeInfo<U2>::describe() + " " + TypeInfo<U3>::describe() + ")";
        }
    };

    template <typename T, typename U, typename U2, typename U3, typename U4>
    struct TypeSystem::TypeInfo<std::function<T(U, U2, U3, U4)>> {
        inline static std::string describe() {
            return "(function " + TypeInfo<T>::describe() + " " + TypeInfo<U>::describe() + " " + TypeInfo<U2>::describe() 
                + " " + TypeInfo<U3>::describe() + " " + TypeInfo<U4>::describe() + ")";
        }
    };

    template <typename T, typename U, typename U2, typename U3, typename U4, typename U5>
    struct TypeSystem::TypeInfo<std::function<T(U, U2, U3, U4, U5)>> {
        inline static std::string describe() {
            return "(function " + TypeInfo<T>::describe() + " " + TypeInfo<U>::describe() + " " + TypeInfo<U2>::describe() 
                + " " + TypeInfo<U3>::describe() + " " + TypeInfo<U4>::describe() + " " + TypeInfo<U5>::describe() + ")";
        }
    };

    template<typename T>
    struct TypeSystem::Erasure<std::function<T()>> {
        using erased = std::function<std::any()>;
    };

    template<typename T, typename U>
    struct TypeSystem::Erasure<std::function<T(const U&)>> {
        using erased = std::function<std::any(const std::any &)>;
    };


    template<typename T, typename U>
    struct TypeSystem::Erasure<std::function<T(U)>> {
        using erased = std::function<std::any(const std::any &)>;
    };

    template<typename T, typename U, typename U2>
    struct TypeSystem::Erasure<std::function<T(const U&, const U2&)>> {
        using erased = std::function<std::any(const std::any &, const std::any &)>;
    };


    template<typename T, typename U, typename U2>
    struct TypeSystem::Erasure<std::function<T(U, U2)>> {
        using erased = std::function<std::any(const std::any &, const std::any &)>;
    };

    template<typename T, typename U, typename U2, typename U3>
    struct TypeSystem::Erasure<std::function<T(const U&, const U2&, const U3 &)>> {
        using erased = std::function<std::any(const std::any &, const std::any &, const std::any &)>;
    };


    template<typename T, typename U, typename U2, typename U3>
    struct TypeSystem::Erasure<std::function<T(U, U2, U3)>> {
        using erased = std::function<std::any(const std::any &, const std::any &, const std::any &)>;
    };

    template<typename T, typename U, typename U2, typename U3, typename U4>
    struct TypeSystem::Erasure<std::function<T(const U&, const U2&, const U3 &, const U4 &)>> {
        using erased = std::function<std::any(const std::any &, const std::any &, const std::any &, const std::any &)>;
    };


    template<typename T, typename U, typename U2, typename U3, typename U4>
    struct TypeSystem::Erasure<std::function<T(U, U2, U3, U4)>> {
        using erased = std::function<std::any(const std::any &, const std::any &, const std::any &, const std::any &)>;
    };

    template<typename T, typename U, typename U2, typename U3, typename U4, typename U5>
    struct TypeSystem::Erasure<std::function<T(const U&, const U2&, const U3 &, const U4 &, const U5 &)>> {
        using erased = std::function<std::any(const std::any &, const std::any &, const std::any &, const std::any &, const std::any &)>;
    };


    template<typename T, typename U, typename U2, typename U3, typename U4, typename U5>
    struct TypeSystem::Erasure<std::function<T(U, U2, U3, U4, U5)>> {
        using erased = std::function<std::any(const std::any &, const std::any &, const std::any &, const std::any &, const std::any &)>;
    };

    struct API {
        struct entry {
            std::any function;
            std::string annotation;
            std::string erased;
            std::string declared;
            // C-compatible name alias (not used — template-based dispatch preferred)
        };
        std::map<std::string, entry> registry;

        template<typename Declared>
        using erased = typename TypeSystem::Erasure<Declared>::erased;

        template<typename Declared>
        void Register(const std::string &name, const std::string &annotation, const erased<Declared> &value) {
            entry e { std::any(value), annotation, 
                TypeSystem::TypeInfo<erased<Declared>>::describe(),
                TypeSystem::TypeInfo<Declared>::describe() };
            Log(name, e.annotation, e.erased, e.declared);
            registry[name] = e;
        }

        template<typename Declared>
        erased<Declared> Function(const std::string &name) {
            SibeliusAssert(registry.count(name) > 0);
            try {
                return std::any_cast<erased<Declared>>(registry.at(name).function);
            } catch(const std::bad_any_cast &e) {
                Error("cast:" + std::string(e.what()) + " ... " + registry.at(name).function.type().name());
            }
        }
    };

#if 0

#define SIBELIUS_API0(TYPE, ANNOTATION, NAME) \
    typename Sibelius::function_traits<Sibelius::API::erased<TYPE>>::result_type _ ## NAME(); \
    struct Register_ ## NAME { \
        inline Register_ ## NAME() { \
            Sibelius::Singleton<Sibelius::API>::get().Register<TYPE>(#NAME, ANNOTATION, Sibelius::API::erased<TYPE>(_ ## NAME)); \
        } \
    } register_ ## NAME; \
    Sibelius::function_traits<Sibelius::API::erased<TYPE>>::result_type _ ## NAME()

#define SIBELIUS_JSON_API0(NAME) SIBELIUS_API0(std::function<picojson::value()>, "json()", NAME)

#define SIBELIUS_API1(TYPE, ANNOTATION, NAME, ARG1) \
    using t1__ ## NAME = typename std::tuple_element<0, Sibelius::function_traits<Sibelius::API::erased<TYPE>>::arg_tuple>::type; \
    using t1_ ## NAME = std::remove_reference_t<std::remove_const_t< t1__ ## NAME >>; \
    typename Sibelius::function_traits<Sibelius::API::erased<TYPE>>::result_type _ ## NAME \
    ( const t1_ ## NAME &ARG1 ); \
    struct Register_ ## NAME { \
        inline Register_ ## NAME() { \
            Sibelius::Singleton<Sibelius::API>::get().Register<TYPE>(#NAME, ANNOTATION, Sibelius::API::erased<TYPE>(_ ## NAME)); \
        } \
    } register_ ## NAME; \
    typename Sibelius::function_traits<Sibelius::API::erased<TYPE>>::result_type _ ## NAME \
    ( const t1_ ## NAME &ARG1 )

#define SIBELIUS_API2(TYPE, ANNOTATION, NAME, ARG1, ARG2) \
    using t1__ ## NAME = typename std::tuple_element<0, Sibelius::function_traits<Sibelius::API::erased<TYPE>>::arg_tuple>::type; \
    using t1_ ## NAME = std::remove_reference_t<std::remove_const_t< t1__ ## NAME >>; \
    using t2__ ## NAME = typename std::tuple_element<1, Sibelius::function_traits<Sibelius::API::erased<TYPE>>::arg_tuple>::type; \
    using t2_ ## NAME = std::remove_reference_t<std::remove_const_t< t2__ ## NAME >>; \
    typename Sibelius::function_traits<Sibelius::API::erased<TYPE>>::result_type _ ## NAME \
    ( const t1_ ## NAME &ARG1, const t2_ ## NAME &ARG2); \
    struct Register_ ## NAME { \
        inline Register_ ## NAME() { \
            Sibelius::Singleton<Sibelius::API>::get().Register<TYPE>(#NAME, ANNOTATION, Sibelius::API::erased<TYPE>(_ ## NAME)); \
        } \
    } register_ ## NAME; \
    typename Sibelius::function_traits<Sibelius::API::erased<TYPE>>::result_type _ ## NAME \
    ( const t1_ ## NAME &ARG1, const t2_ ## NAME &ARG2 )

#define SIBELIUS_API3(TYPE, ANNOTATION, NAME, ARG1, ARG2, ARG3) \
    using t1__ ## NAME = typename std::tuple_element<0, Sibelius::function_traits<Sibelius::API::erased<TYPE>>::arg_tuple>::type; \
    using t1_ ## NAME = std::remove_reference_t<std::remove_const_t< t1__ ## NAME >>; \
    using t2__ ## NAME = typename std::tuple_element<1, Sibelius::function_traits<Sibelius::API::erased<TYPE>>::arg_tuple>::type; \
    using t2_ ## NAME = std::remove_reference_t<std::remove_const_t< t2__ ## NAME >>; \
    using t3__ ## NAME = typename std::tuple_element<2, Sibelius::function_traits<Sibelius::API::erased<TYPE>>::arg_tuple>::type; \
    using t3_ ## NAME = std::remove_reference_t<std::remove_const_t< t3__ ## NAME >>; \
    typename Sibelius::function_traits<Sibelius::API::erased<TYPE>>::result_type _ ## NAME \
    ( const t1_ ## NAME &ARG1, const t2_ ## NAME &ARG2, const t3_ ## NAME &ARG3); \
    struct Register_ ## NAME { \
        inline Register_ ## NAME() { \
            Sibelius::Singleton<Sibelius::API>::get().Register<TYPE>(#NAME, ANNOTATION, Sibelius::API::erased<TYPE>(_ ## NAME)); \
        } \
    } register_ ## NAME; \
    typename Sibelius::function_traits<Sibelius::API::erased<TYPE>>::result_type _ ## NAME \
    ( const t1_ ## NAME &ARG1, const t2_ ## NAME &ARG2, const t3_ ## NAME &ARG3 )

#define SIBELIUS_API4(TYPE, ANNOTATION, NAME, ARG1, ARG2, ARG3, ARG4) \
    using t1__ ## NAME = typename std::tuple_element<0, Sibelius::function_traits<Sibelius::API::erased<TYPE>>::arg_tuple>::type; \
    using t1_ ## NAME = std::remove_reference_t<std::remove_const_t< t1__ ## NAME >>; \
    using t2__ ## NAME = typename std::tuple_element<1, Sibelius::function_traits<Sibelius::API::erased<TYPE>>::arg_tuple>::type; \
    using t2_ ## NAME = std::remove_reference_t<std::remove_const_t< t2__ ## NAME >>; \
    using t3__ ## NAME = typename std::tuple_element<2, Sibelius::function_traits<Sibelius::API::erased<TYPE>>::arg_tuple>::type; \
    using t3_ ## NAME = std::remove_reference_t<std::remove_const_t< t3__ ## NAME >>; \
    using t4__ ## NAME = typename std::tuple_element<3, Sibelius::function_traits<Sibelius::API::erased<TYPE>>::arg_tuple>::type; \
    using t4_ ## NAME = std::remove_reference_t<std::remove_const_t< t4__ ## NAME >>; \
    typename Sibelius::function_traits<Sibelius::API::erased<TYPE>>::result_type _ ## NAME \
    ( const t1_ ## NAME &ARG1, const t2_ ## NAME &ARG2, const t3_ ## NAME &ARG3, const t4_ ## NAME &ARG4); \
    struct Register_ ## NAME { \
        inline Register_ ## NAME() { \
            Sibelius::Singleton<Sibelius::API>::get().Register<TYPE>(#NAME, ANNOTATION, Sibelius::API::erased<TYPE>(_ ## NAME)); \
        } \
    } register_ ## NAME; \
    typename Sibelius::function_traits<Sibelius::API::erased<TYPE>>::result_type _ ## NAME \
    ( const t1_ ## NAME &ARG1, const t2_ ## NAME &ARG2, const t3_ ## NAME &ARG3, const t4_ ## NAME &ARG4 )

#define SIBELIUS_API5(TYPE, ANNOTATION, NAME, ARG1, ARG2, ARG3, ARG4, ARG5) \
    using t1__ ## NAME = typename std::tuple_element<0, Sibelius::function_traits<Sibelius::API::erased<TYPE>>::arg_tuple>::type; \
    using t1_ ## NAME = std::remove_reference_t<std::remove_const_t< t1__ ## NAME >>; \
    using t2__ ## NAME = typename std::tuple_element<1, Sibelius::function_traits<Sibelius::API::erased<TYPE>>::arg_tuple>::type; \
    using t2_ ## NAME = std::remove_reference_t<std::remove_const_t< t2__ ## NAME >>; \
    using t3__ ## NAME = typename std::tuple_element<2, Sibelius::function_traits<Sibelius::API::erased<TYPE>>::arg_tuple>::type; \
    using t3_ ## NAME = std::remove_reference_t<std::remove_const_t< t3__ ## NAME >>; \
    using t4__ ## NAME = typename std::tuple_element<3, Sibelius::function_traits<Sibelius::API::erased<TYPE>>::arg_tuple>::type; \
    using t4_ ## NAME = std::remove_reference_t<std::remove_const_t< t4__ ## NAME >>; \
    using t5__ ## NAME = typename std::tuple_element<4, Sibelius::function_traits<Sibelius::API::erased<TYPE>>::arg_tuple>::type; \
    using t5_ ## NAME = std::remove_reference_t<std::remove_const_t< t5__ ## NAME >>; \
    typename Sibelius::function_traits<Sibelius::API::erased<TYPE>>::result_type _ ## NAME \
    ( const t1_ ## NAME &ARG1, const t2_ ## NAME &ARG2, const t3_ ## NAME &ARG3, const t4_ ## NAME &ARG4, const t5_ ## NAME &ARG5); \
    struct Register_ ## NAME { \
        inline Register_ ## NAME() { \
            Sibelius::Singleton<Sibelius::API>::get().Register<TYPE>(#NAME, ANNOTATION, Sibelius::API::erased<TYPE>(_ ## NAME)); \
        } \
    } register_ ## NAME; \
    typename Sibelius::function_traits<Sibelius::API::erased<TYPE>>::result_type _ ## NAME \
    ( const t1_ ## NAME &ARG1, const t2_ ## NAME &ARG2, const t3_ ## NAME &ARG3, const t4_ ## NAME &ARG4, const t5_ ## NAME &ARG5 )

#define SIBELIUS_JSON_API1(NAME, ARG1) SIBELIUS_API1(std::function<picojson::value(picojson::value)>, "json(json)", NAME, ARG1)

    using json_fn0 = std::function<picojson::value()>;
    using json_fn1 = std::function<picojson::value(picojson::value)>;
    using json_fn2 = std::function<picojson::value(picojson::value, picojson::value)>;
    using json_fn3 = std::function<picojson::value(picojson::value, picojson::value, picojson::value)>;
    using json_fn4 = std::function<picojson::value(picojson::value, picojson::value, picojson::value, picojson::value)>;
    using json_fn5 = std::function<picojson::value(picojson::value, picojson::value, picojson::value, picojson::value, picojson::value)>; 

#define SIBELIUS_JSON_API2(NAME, ARG1, ARG2) SIBELIUS_API2(Sibelius::json_fn2, "json(json,json)", NAME, ARG1, ARG2)
#define SIBELIUS_JSON_API3(NAME, ARG1, ARG2, ARG3) SIBELIUS_API3(Sibelius::json_fn3, "json(json,json,json)", NAME, ARG1, ARG2, ARG3)
#define SIBELIUS_JSON_API4(NAME, ARG1, ARG2, ARG3, ARG4) SIBELIUS_API4(Sibelius::json_fn4, "json(json,json,json,json)", NAME, ARG1, ARG2, ARG3, ARG4)
#define SIBELIUS_JSON_API5(NAME, ARG1, ARG2, ARG3, ARG4, ARG5) SIBELIUS_API5(Sibelius::json_fn5, "json(json,json,json,json,json)", NAME, ARG1, ARG2, ARG3, ARG4, ARG5)

    inline std::string to_string(const picojson::value &v) {
        std::stringstream ss;
        ss << v;
        return ss.str();
    }

    inline picojson::value parse_json(const std::string &s) {
        std::stringstream ss(s);
        picojson::value v;
        ss >> v;
        return v;
    }
#endif 

	inline double approx(double x, int n) {
		double huho = std::pow(10.0, double(n));
		return std::round((x) * huho) / huho;
        // return std::round((x / std::round(std::abs(x) + 1)) * huho) / huho;
	}


#if 0
	inline picojson::value normalize(const picojson::value& v) {
		if (v.is<double>()) {
			return picojson::value(approx(v.get<double>(), 4));
		}
		if (v.is<picojson::array>()) {
			auto& a = v.get<picojson::array>();
			picojson::array rv;
			for (auto &k: a) {
				rv.push_back(normalize(k));
			}
			return picojson::value(rv);
		}
		if (v.is<picojson::object>()) {
			auto& o = v.get<picojson::object>();
			picojson::object rv;
			for (auto& kp : o) {
				rv[kp.first] = normalize(kp.second);
			}
			return picojson::value(rv);
		}
		return v;
	}
#endif
    // <typename...> => register function w/ type info & alternatives TOUTATES_API( ,,,) {} / TOUTATES_API_DECLARE(,,,,)
    // 'magic' enums
    // json like structures ?
    // python like fns + controlled allocators...

    // n.b. python like iterator/range => https://github.com/whoshuu/cpp_range/blob/master/include/range.h
    // https://github.com/pfultz2/Linq
    // https://kevinchen.co/projects/cinq/
    // ubik
    // https://unqlite.org/ | sqlite.org ... | redis

#define SibeliusUse(x) (void)(x)

extern "C" void sibelius_nifty_it();
#define SIBELIUS_DECLARE_NIFTY(x) static int64_t x;
#define SIBELIUS_DECLARE_NIFTY_IN_CLASS(C, x) int64_t C::x;
#ifdef SIBELIUS_NIFTY
#define SIBELIUS_NIFTY(x) Sibelius::sibelius_nifty_it(); bool __sibelius_nifty__ = false;\
 if(x++ == 0)  { std::cout << "nifty:" << __FILE__ << ":" << __LINE__ << std::endl << std::flush; __eureka_nifty__ = true; } if (__eureka_nifty__)
#else
#define SIBELIUS_NIFTY(x) Sibelius::sibelius_nifty_it(); if(x++ == 0)
#endif
   
 }

