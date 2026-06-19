// SPDX-License-Identifier: Apache-2.0
// Copyright (c) Sibelius authors. Licensed under the Apache License, Version 2.0.
#pragma once
#include <string>
#include <map>
#include <functional>
#include <regex>
#include <chrono>
#include "Sibelius.h"

namespace Sibelius {
    template<typename T>
    class _TestRepo {
      struct Tests {
          std::map<std::string, std::function<bool()>> tests;
      };
    public:
        inline static void RegisterTest(const std::string &s, const std::function<bool()> &f) {
            Log("register test", s);
            auto &t = Singleton<Tests>::get();
            t.tests[s] = f;
        }
        inline static bool RunTests(const std::string & rx) {
          auto rgx = std::regex(rx);
          std::vector<std::pair<std::string, std::function<bool()>>> t;
          for (auto &kp: Singleton<Tests>::get().tests) {
              Log("?test", kp.first);
              if (std::regex_match(kp.first, rgx) || rx == "") {
                  t.push_back(kp);
                  Log("test!");
                  std::cerr << "test!" << std::endl << std::flush;
              }
          }
          int n = int(t.size());
          std::vector<std::string> failures;
          auto *_t = &t[0];
#pragma omp parallel for          
          for (int i=0; i<n; ++i) {
              try {
                  auto b = _t[i].second();
                  if (!b) throw std::logic_error("test failed");
                  Log("Test success:", _t[i].first);
              } catch(std::exception &e) {
                  #pragma omp critical
                  {
                      failures.push_back(_t[i].first + ":" + e.what());
                  }
              }
          }
          for (auto &i: failures) {
              Log("failure:", i);
          }
          return failures.size() == 0;
      }
    };

    using TestRepo = _TestRepo<int>;

#define SIBELIUSTEST(X) \
    void _ ## X(); \
    struct _ ## X ## __REG__ { inline _ ## X ## __REG__() { Sibelius::TestRepo::RegisterTest(#X, []()->bool { _## X(); return true; }); } }; \
    _ ## X ## __REG__ _ ## X ## __ELREG__; \
    void _## X()
}