#pragma once
#include "cordl_internals/unity-utils.hpp"
#ifdef BS_1_40_8
#include "beatsaber-hook/shared/utils/typedefs-wrappers.hpp"
template<class T> using ClockRef = SafePtrUnity<T>;
#else
#include "beatsaber-hook/safeptr.hpp"
template<class T> using ClockRef = safe_ptr<T*, true>;
#endif
