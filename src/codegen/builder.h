// Owner: PS/CSC/23/0213  (Phase 4, Part 10)

#ifndef CODEGEN_BUILDER_H
#define CODEGEN_BUILDER_H

#include <string>
#include "target.h"

bool writeTextFile(const std::string& path, const std::string& text);

std::string replaceExtension(const std::string& path, const std::string& extension);

bool buildExecutable(const std::string& assembly, const std::string& output, const Target& target,
                     std::string& error);

#endif
#ifndef CODEGEN_BUILDER_H
#define CODEGEN_BUILDER_H

#include <string>
#include "target.h"

bool writeTextFile(const std::string& path, const std::string& text);

std::string replaceExtension(const std::string& path, const std::string& extension);

bool buildExecutable(const std::string& assembly, const std::string& output, const Target& target,
                     std::string& error);

#endif
