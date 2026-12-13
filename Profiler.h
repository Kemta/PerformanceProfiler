#pragma once

// Single-threaded profiler. Pair each entry with one exit before returning.
void enterFunction(const char* name);
void exitFunction();
void saveProfile();
