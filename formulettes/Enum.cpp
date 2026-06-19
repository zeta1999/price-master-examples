// SPDX-License-Identifier: Apache-2.0
// Copyright (c) Sibelius authors. Licensed under the Apache License, Version 2.0.
#include "Enum.h"
#include <memory>
#include <functional>
#include <vector>

namespace Sibelius {
	void ParseEnumSpec(const char *spec, std::function<void(const char*)> f)
	{
		char * buf = strdup(spec);
		size_t len = strlen(buf);
		bool sp = true;
		std::vector<size_t> idxs;
		for (size_t i = 0; i < len; ++i) {
			bool nsp = (buf[i] == ' ') || (buf[i] == ',');
			if (sp && !nsp) idxs.push_back(i);
			if (nsp) buf[i] = 0;
			sp = nsp;
		}
		for (auto x : idxs) f(&buf[x]);
		free(buf);
	}
}
