/*
 * HarmoWalk configuration selector.
 * A local profile is used when present; a safe, offline example keeps fresh
 * clones buildable without exposing deployment settings.
 */
#ifndef __CANE_PROFILE_H__
#define __CANE_PROFILE_H__

#if defined(__has_include)
#if __has_include("cane_profile.local.h")
#include "cane_profile.local.h"
#else
#include "cane_profile.example.h"
#endif
#else
#include "cane_profile.example.h"
#endif

#endif /* __CANE_PROFILE_H__ */
