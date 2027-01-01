#pragma once
// The trial never takes a path from the reader, and never creates a database.
#ifdef YB_TRIAL
#if defined(__arm__) && defined(__linux__) && !defined(__ARM_PCS_VFP)
#define TRIAL_DIR "/mnt/us/yohaku-study-01"
#elif defined(__APPLE__) && defined(YB_MAC_SANDBOX)
#define TRIAL_DIR YB_MAC_SANDBOX
#else
#error Unsupported trial target
#endif
#define TRIAL_DB TRIAL_DIR "/study.sqlite"
#include <sys/file.h>
#include <sys/stat.h>
#include <cstring>
#include <cerrno>
#endif
