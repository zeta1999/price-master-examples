// SPDX-License-Identifier: Apache-2.0
// Copyright (c) Sibelius authors. Licensed under the Apache License, Version 2.0.
#pragma once
#include "Sibelius.h"
#include <map>
#include <string>
#include <functional>
#include <typeinfo>
// usage
// SIBELIUS_ENUM(xzy, x, y, z)
// ... in xzy.cc : SIBELIUS_INSTANTIATE(xzy)
// xzyToString() / StringToxzy()
#define SIBELIUS_ENUM(x, ...) \
enum class x { \
__VA_ARGS__ \
}; \
constexpr const char* x ## SPECS = #__VA_ARGS__; \
x StringTo ## x(const std::string &s); \
const char * x ## ToString(x v); \
x AddDynamicElement (x & dummy, const std::string &s);

#define SIBELIUS_ENUM_(x) \
enum class x; \
x StringTo ## x(const std::string &s); \
const char * x ## ToString(x v); \
x AddDynamicElement (x & dummy, const std::string &s);

namespace Sibelius {
	void ParseEnumSpec(const char *spec, std::function<void(const char*)>);
	template<typename T> inline T AddDynamicElement(const std::string &name) {
		T dummy = T(0);
		T rv = AddDynamicElement(dummy, name);
#ifdef _DEBUG
		Sibelius::Log("dynamic element for ?enum :: " + name + " @ " + std::to_string(int64_t(rv)));
#endif
		return rv;
	}
}

#define SIBELIUS_ENUM_INSTANTIATE(x) \
inline void FillReverseDictionary ## x (std::map<std::string, x> & map) { \
    int count = 0; Sibelius::ParseEnumSpec(x##SPECS, [&map, &count](const char *s) { map[s] = x(count++); }); } \
inline void FillVector ## x (std::vector<std::string> &vec) { \
	Sibelius::ParseEnumSpec(x##SPECS, [&vec](const char *s) { vec.push_back(s); }); \
} \
SIBELIUS_DECLARE_NIFTY(x ## _nifty_counter) \
struct x ## Mapper { \
        inline x ## Mapper() { \
			CheckInit(); \
        } \
		inline void CheckInit() { \
			SIBELIUS_NIFTY(x ## _nifty_counter) { \
                map_ = new std::map<std::string, x>(); \
                vec_ = new std::vector<std::string>(); \
				FillReverseDictionary ## x(*map_); \
                FillVector ## x (*vec_); \
            } \
		}\
        std::map<std::string, x> *map_; \
        std::vector<std::string> *vec_; \
        inline ~ x ## Mapper() { \
            if (map_ != nullptr) { \
				delete map_; \
				map_ = nullptr; \
			} \
            if (vec_ != nullptr) { \
                delete vec_; \
                vec_ = nullptr; \
			} \
		} \
}; \
x ## Mapper x ## _mapper_; \
x StringTo ## x (const std::string &s) { \
    auto it = x ## _mapper_ . map_ -> find(s); \
    if (it == x ## _mapper_ . map_ -> cend()) Sibelius::Error("can't find enum for" + s); \
    return it->second; \
} \
const char* x ## ToString(x v) { \
	int n = int(v); \
	if (n >= x ## _mapper_ . vec_ -> size()) Sibelius::Error("can't find string for " + std::to_string(int(v))); \
	return (* x ## _mapper_. vec_)[n]. c_str(); \
} \
x AddDynamicElement(x & dummy, const std::string &name) { \
	SibeliusUse(dummy); \
	x ## _mapper_ . CheckInit(); \
    auto it = x ## _mapper_ . map_ -> find(name); \
    if (it != x ## _mapper_ . map_ -> cend()) { return it->second; } \
    x ## _mapper_. vec_->push_back(name); \
    x rv =  x(x ##_mapper_ . vec_ -> size() - 1); \
    (* x ## _mapper_. map_)[name] = rv; \
	return rv; \
}
