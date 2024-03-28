#ifndef __COMM_VERSION_H__
#define __COMM_VERSION_H__

#include <inttypes.h>
#include <stddef.h>
#include "mowpack_version.h"
#include <string>

extern std::string gSocSHA;
extern void GetGITSHA(char *des, size_t cnt);
extern void GetGitStatus(char *des, size_t cnt);
extern void GetGitBranch(char *des, size_t cnt);
extern uint32_t GetGitCnt();
extern void GetBuildTime(char *des, size_t cnt);
extern bool CheckVersion(const char *usingVersion);

#endif // __COMM_VERSION_H__