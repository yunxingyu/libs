#include <string.h>
#include "comm_version.h"
#include "ld_log.h"

// std::string gSocSHA(GIT_SHA);

// void GetGITSHA(char *des, size_t cnt)
// {
//     strncpy(des, GIT_SHA, cnt);
// }

// void GetGitStatus(char *des, size_t cnt)
// {
//     strncpy(des, GIT_STATUS, cnt);
// }

void GetGitBranch(char *des, size_t cnt)
{
    strncpy(des, GIT_BRANCH, cnt);
}

uint32_t GetGitCnt()
{
    return GIT_CNT;
}

void GetBuildTime(char *des, size_t cnt)
{
    strncpy(des, MOWER_PACK_BUILD_TIME, cnt);
}

bool CheckVersion(const char * usingVersion)
{
    FLOGD("NodeVersion:%s LibsocVersion:%s", usingVersion, MOWER_PACK_VERSION_NUMBER);
    return (0 == strcmp(MOWER_PACK_VERSION_NUMBER, usingVersion));
}
