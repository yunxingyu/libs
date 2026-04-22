#include "file_utils.h"

#include <iostream>
#include <fstream>

#include <dirent.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "ld_log.h"
#define DIV_CHAR '/'

bool FileUtils::FileExist(const std::string &path) {
    return 0 == access(path.c_str(), 0x00);
}

bool FileUtils::CreateDir(const std::string &dir) {
    if (FileExist(dir)) {
        return true;
    }

    char command[512] = {0};
    snprintf(command, sizeof(command), "mkdir -p %s", dir.c_str());
    LOGD("command:%s", command);
    if (system(command) == 0) {
        LOGD("%s mkdir success", dir.c_str());
    } else {
        LOGE("%s mkdir fail", dir.c_str());
        return false;
    }
    return true;
}

static int remove_directory(const char *path) {
    DIR *d          = opendir(path);
    size_t path_len = strlen(path);
    int r           = -1;
    if (d) {
        struct dirent *p;

        r = 0;
        while (!r && (p = readdir(d))) {
            int r2 = -1;
            char *buf;
            size_t len;

            /* Skip the names "." and ".." as we don't want to recurse on them. */
            if (!strcmp(p->d_name, ".") || !strcmp(p->d_name, ".."))
                continue;

            len = path_len + strlen(p->d_name) + 2;
            buf = static_cast<char *>(malloc(len));
            if (buf) {
                struct stat statbuf;
                snprintf(buf, len, "%s/%s", path, p->d_name);
                if (!stat(buf, &statbuf)) {
                    if (S_ISDIR(statbuf.st_mode))
                        r2 = remove_directory(buf);
                    else
                        r2 = unlink(buf);
                }
                free(buf);
            }
            r = r2;
        }
        closedir(d);
    }
    if (!r)
        r = rmdir(path);

    return r;
}

bool FileUtils::RemoveDir(const std::string &dir) {
    LOGD("ready create file dir: %s", dir.c_str());
    if (!FileExist(dir)) {
        LOGD("file dir: %s not exist", dir.c_str());
        return false;
    }

    if (FileExist(dir)) {
        LOGD("remove dir: %s", dir.c_str());
        remove_directory(dir.c_str()); ///< 
    }
    return true;
}

bool FileUtils::CreateEmptyFile(const std::string &file) {
    std::ofstream ofs;
    ofs.open(file.c_str(), std::ios_base::out | std::ios::binary);
    if (ofs.is_open()) {
        ofs.close();
        return true;
    }
    return false;
}

bool FileUtils::RemoveFile(const std::string &file) {
    if (remove(file.c_str()) == 0)   // On success, zero is returned.
    {
        return true;
    }
    return false;
}

bool FileUtils::RemoveAllFile(const std::string &folder) {
    DIR *dir;
    struct dirent *ptr;
    char filepath[256 + 2];

    if ((dir = opendir(folder.c_str())) == nullptr) {
        return false;
    }

    while ((ptr = readdir(dir)) != nullptr) {
        if (strcmp(ptr->d_name, ".") == 0 || strcmp(ptr->d_name, "..") == 0) {
            continue;
        } else {
            // build the path for each file in the folder
            snprintf(filepath, sizeof(filepath), "%s/%s", folder.c_str(), ptr->d_name);
            remove(filepath);
        }
    }

    closedir(dir);
    return true;
}

std::string FileUtils::GetCurAppPath() {
    static char dir[128] = {0};
    
    // use cache
    if(dir[0] != 0) 
        return std::string(dir);

    int n = 0;
    n     = readlink("/proc/self/exe", dir, sizeof(dir));
    while (dir[n] != '/') n--;

    dir[n + 1] = 0;
    return dir;
}

const char * FileUtils::GetCurAppName() {
    static char dir[128] = {0};
    static char *ptr = NULL;

    // use cache
    if(ptr != NULL) 
        return ptr;

    int n = 0;
    n     = readlink("/proc/self/exe", dir, sizeof(dir));
    while (dir[n] != '/') n--;
    ptr = &dir[n + 1];
    return ptr;
}

bool FileUtils::FileDirExists(const char *path) {
    return 0 == access(path, 0x00);
}

int32_t FileUtils::WriteBinaryFile(const char *filename, const void *data, int32_t size) {
    std::ofstream ofs;
    ofs.open(filename, std::ios_base::out | std::ios::binary);
    if (ofs.is_open()) {
        ofs.write((const char *)data, size);
        ofs.flush();
        ofs.close();
        return size;
    } else {
        return -1;
    }
}

int32_t FileUtils::ReadBinaryFile(const char *filename, void *data, int32_t len) {
    // Open the file and read to string
    std::ifstream file(filename);
    if (!file.is_open()) {
        LOGE("Failed to open file: %s.", filename);
        return -1;
    }
    
    int32_t size = GetFileSize(file);
    if (size > len) {
        LOGW("File size: %d is larger than buffer size: %d, only read %d bytes", size, len, len);
        size = len;
    }
    file.read((char *)data, size);
    file.close();
    return size;
}

int FileUtils::AppendBinaryToFile(const char *fileName, const char *buf, int len) {
    std::ofstream ofs;
    ofs.open(fileName, std::ios_base::out | std::ios::binary | std::ios::app);
    if (ofs.is_open()) {
        ofs.write(buf, len);
        ofs.flush();
        ofs.close();
        return len;
    } else {
        return -1;
    }
}

int FileUtils::AppendTextToFile(const char *fileName, const char *buf, int len) {
    std::ofstream ofs;
    ofs.open(fileName, std::ios_base::out | std::ios::app);
    if (ofs.is_open()) {
        ofs.write(buf, len);
        ofs.flush();
        ofs.close();
        return len;
    } else {
        return -1;
    }
}

int FileUtils::ReadStrFromFile(const char * fileName, char *buf, int len) {
    std::ifstream fin;
    fin.open(fileName, std::ios_base::in | std::ios_base::binary);
    if (fin.fail()) {
        LOGD("open %s fail !", fileName);
        return -1;
    }

    fin.read(buf, len - 1);
    int size = fin.gcount();
    if (size > 0) {
        buf[size] = 0;
    }
    fin.close();
    // LOGD("read size=%d\n",size);
    return size;
}

int FileUtils::ReadLineStrFromFile(const char *fileName, char *buf, int len) {
    std::ifstream fin;
    fin.open(fileName, std::ios_base::in | std::ios_base::binary);
    if (fin.fail()) {
        LOGD("open %s fail !", fileName);
        return -1;
    }

    fin.getline(buf, len - 1);
    int size = fin.gcount();
    if (size > 0) {
        buf[size] = 0;
    }
    fin.close();
    // LOGD("read size=%d",size);
    return size;
}

int FileUtils::GetFileSize(std::ifstream &fin) {
    std::streampos pos = fin.tellg();
    fin.seekg(0, std::ios::end);
    int fileLen = fin.tellg();
    fin.seekg(pos);
    return fileLen;
}

bool FileUtils::CreateFileDirectory(const char * dir_name) {
    mkdir(dir_name, S_IRWXU | S_IRWXG | S_IROTH | S_IXOTH);
    return true;
}

int64_t FileUtils::GetDirectorySize(const char *dir)
{
    DIR *dp;
    struct dirent *entry;
    struct stat statbuf;
    long long int totalSize = 0;

    if ((dp = opendir(dir)) == NULL) {
        fprintf(stderr, "Cannot open dir: %s\n", dir);
        return -1;
    }

    lstat(dir, &statbuf);
    totalSize += statbuf.st_size;

    while ((entry = readdir(dp)) != NULL) {
        char subdir[1024];
        snprintf(subdir, sizeof(subdir), "%s/%s", dir, entry->d_name);
        lstat(subdir, &statbuf);

        if (S_ISDIR(statbuf.st_mode)) {
            if (strcmp(".", entry->d_name) == 0 || strcmp("..", entry->d_name) == 0) {
                continue;
            }

            long long int subDirSize = GetDirectorySize(subdir);
            totalSize += subDirSize;
        } else {
            totalSize += statbuf.st_size;
        }
    }

    closedir(dp);
    return totalSize;
}

int FileUtils::GetFileSize(const std::string &fileName) {
    std::ifstream fin;
    fin.open(fileName.c_str(), std::ios_base::in | std::ios_base::binary);
    if (fin.fail()) {
        LOGD("open %s fail !", fileName.c_str());
        return -1;
    }

    int size = GetFileSize(fin);
    fin.close();
    return size;
}

int FileUtils::GetRegFileList(const std::string &folder, std::vector<std::string> &files) {
    DIR *dir;
    struct dirent *ptr;
    if ((dir = opendir(folder.c_str())) == nullptr) {
        LOGE("Open folder %s failed!!", folder.c_str());
        return -1;
    }
    // clear file list first
    files.clear();
    // get all reg files
    while ((ptr = readdir(dir)) != nullptr) {
        if (ptr->d_type == DT_REG) {   ///< 等于常规文件
            files.push_back(ptr->d_name);
        }
    }
    closedir(dir);
    return files.size();
}

int FileUtils::GetAllFileList(const std::string &folder, std::vector<std::string> &files) {
    DIR *dir;
    struct dirent *ptr;
    if ((dir = opendir(folder.c_str())) == nullptr) {
        LOGE("Open folder %s failed!!", folder.c_str());
        return -1;
    }
    // clear file list first
    files.clear();
    // get all files
    while ((ptr = readdir(dir)) != nullptr) {
        if (ptr->d_type != DT_DIR) {   ///< 不等于文件夹类型
            files.push_back(ptr->d_name);
        }
    }
    closedir(dir);
    return files.size();
}

int FileUtils::GetRegDirList(const std::string &folder, std::vector<std::string> &files) {
    DIR *dir;
    struct dirent *ptr;

    if ((dir = opendir(folder.c_str())) == nullptr) {
        LOGE("Open folder %s failed!!", folder.c_str());
        return -1;
    }

    // clear file list first
    files.clear();

    // get all reg files
    while ((ptr = readdir(dir)) != nullptr) {
        if ((ptr->d_type == DT_DIR) && strcmp(ptr->d_name, ".") && strcmp(ptr->d_name, "..")) {
            files.push_back(ptr->d_name);
        }
    }

    closedir(dir);
    return files.size();
}

int FileUtils::GetRegFileListWaitoutDots(const std::string &folder, std::vector<std::string> &files) {
    DIR *dir;
    struct dirent *ptr;

    if ((dir = opendir(folder.c_str())) == nullptr) {
        LOGE("Open folder %s failed!!", folder.c_str());
        return -1;
    }

    // clear file list first
    files.clear();

    // get all reg files
    while ((ptr = readdir(dir)) != nullptr) {
        if (strcmp(ptr->d_name, ".") != 0 && strcmp(ptr->d_name, "..") != 0) {
            // printf("get file %s when scan %s", ptr->d_name, folder.c_str());
            files.push_back(ptr->d_name);
        }
    }

    closedir(dir);
    return files.size();
}

std::string FileUtils::SplitNameFromFullPath(const std::string &fullPath) {
    int pos = fullPath.find_last_of("/");
    if (pos > 0) {
        return fullPath.substr(0, pos);
    }
    return fullPath;
}

const char *FileUtils::GetFileNameFromPath(const char *path) {
    const char *ptr = strrchr(path, '/');
    if (ptr == nullptr) {
        return path;
    }
    return ptr + 1;
}

bool FileUtils::ReadFileToStr(const char * file_name, std::string &data) {
    std::ifstream in(file_name);
	if (!in.is_open()) {
		printf("fail to read json file: %s\n", file_name);
		return false;
	}
 
	data = std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
	in.close();
    return true;
}

int64_t FileUtils::GetOldestFile(const char *dir, char *oldest_file, int file_name_len) {
    DIR *dp;
    struct dirent *entry;
    struct stat statbuf;
    int64_t total_size = 0;

    if ((dp = opendir(dir)) == NULL) {
        LOGE("Cannot open dir: %s\n", dir);
        return -1;
    }

    if(file_name_len <= 0) return -1;

    lstat(dir, &statbuf);
    total_size += statbuf.st_size;
    char subdir[257];
    while ((entry = readdir(dp)) != NULL) {    
        snprintf(subdir, sizeof(subdir), "%s/%s", dir, entry->d_name);
        lstat(subdir, &statbuf);

        if (S_ISDIR(statbuf.st_mode)) {
            if (strcmp(".", entry->d_name) == 0 || strcmp("..", entry->d_name) == 0) {
                continue;
            }
            total_size += GetOldestFile(subdir, oldest_file, file_name_len);
        } else {
            total_size += statbuf.st_size;

            if (oldest_file[0] == 0) {
                strncpy(oldest_file, subdir, file_name_len - 1);
                oldest_file[file_name_len - 1] = 0;
            } else {
                if (strcmp(oldest_file, subdir) > 0) {
                    strncpy(oldest_file, subdir, file_name_len - 1);
                    oldest_file[file_name_len - 1] = 0;
                }
            }
        }
    }

    closedir(dp);
    return total_size;
}

int64_t FileUtils::GetNewestFile(const char *dir, char *newest_file, int file_name_len) {
DIR *dp;
    struct dirent *entry;
    struct stat statbuf;
    int64_t total_size = 0;

    if ((dp = opendir(dir)) == NULL) {
        LOGE("Cannot open dir: %s\n", dir);
        return -1;
    }

    if(file_name_len <= 0) return -1;

    lstat(dir, &statbuf);
    total_size += statbuf.st_size;
    char subdir[257];
    while ((entry = readdir(dp)) != NULL) {    
        snprintf(subdir, sizeof(subdir), "%s/%s", dir, entry->d_name);
        lstat(subdir, &statbuf);

        if (S_ISDIR(statbuf.st_mode)) {
            if (strcmp(".", entry->d_name) == 0 || strcmp("..", entry->d_name) == 0) {
                continue;
            }
            total_size += GetOldestFile(subdir, newest_file, file_name_len);
        } else {
            total_size += statbuf.st_size;

            if (newest_file[0] == 0) {
                strncpy(newest_file, subdir, file_name_len - 1);
                newest_file[file_name_len - 1] = 0;
            } else {
                if (strcmp(newest_file, subdir) < 0) {
                    strncpy(newest_file, subdir, file_name_len - 1);
                    newest_file[file_name_len - 1] = 0;
                }
            }
        }
    }

    closedir(dp);
    return total_size;
}

bool FileUtils::RenameFile(const char *old_file_name, const char *new_file_name) {
    if (rename(old_file_name, new_file_name) == 0) {
        return true;
    }
    return false;
}

bool FileUtils::CheckUdiskInserted() {
    DIR *dir;
    struct dirent *entry;

    dir = opendir("/mnt");
    if (dir == NULL) {
        LOGD("open dir fail");
        return false;
    }

    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_type == DT_DIR && strncmp(entry->d_name, "sd", strlen("sd")) == 0) {
            closedir(dir);
            return true; // 目录存在
        }
    }

    closedir(dir);
    return false; // 目录不存在
}

bool FileUtils::GetUdiskMountedPath(char *udisk_path, uint16_t udisk_path_len) {
        DIR *dir;
    struct dirent *entry;

    dir = opendir("/mnt");
    if (dir == NULL) {
        LOGD("open dir fail");
        return false;
    }

    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_type == DT_DIR && strncmp(entry->d_name, "sd", strlen("sd")) == 0) {
            if (strlen(entry->d_name) <= 20) {
                snprintf(udisk_path, udisk_path_len, "/mnt/%s", entry->d_name);
                closedir(dir);
                return true; // 目录存在
            }
        }
    }

    closedir(dir);
    return false; // 目录不存在
}

int FileUtils::GetDirectoryFileCnt(const char * dir)
{
    int cnt = 0;
#ifndef _WINDOWS
    DIR *dp;
    struct dirent *entry;

    if ((dp = opendir(dir)) == NULL) {
        FLOGD("Cannot open dir: %s", dir);
        return -1;
    }
    while ((entry = readdir(dp)) != NULL) {
        if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, "..")) {
            continue;
        }
        cnt++;
    }
    closedir(dp);

#endif
    return cnt;
}

int FileUtils::FindNewMcuBinFile(const char *path, const char *file_mark, int cur_fw_ver, int cur_hw_ver,
                                  char *out_name, int max_name_len) {
    int ret             = -1;
    // check directory
    if (!FileUtils::FileDirExists(path)) {
        LOGD("MCU bin directory:%s not exist", path);
        return -1;
    }

#ifdef _WINDOWS
    return -1;
#else
    char soft_ware_version[8] = {0};
    char hardware_version[5]  = {0};
    DIR *dir;
    struct dirent *ptr = nullptr;
    if ((dir = opendir(path)) == NULL)
        return -1;
    while ((ptr = readdir(dir)) != NULL) {
        if (strcmp(ptr->d_name, ".") == 0 || strcmp(ptr->d_name, "..") == 0)   /// current dir OR parrent dir
            continue;
        if (ptr->d_type == 8) {
            if (memcmp(ptr->d_name, file_mark, strlen(file_mark)) == 0) {
                if (strstr(ptr->d_name, "boot") != nullptr) {
                    continue;
                }
                LOGD("Firmware name %s\n", ptr->d_name);
                char *hardware_substr = strstr(ptr->d_name, "_h") + strlen("_h");
                if (hardware_substr == nullptr) {
                    continue;
                }
                for (size_t k = 0; k < sizeof(hardware_version) - 1; k++) {
                    if (hardware_substr[k] != '_') {
                        hardware_version[k] = hardware_substr[k];
                    } else {
                        hardware_version[k] = 0;
                        break;
                    }
                }
                char *software_substr = strstr(ptr->d_name, "_v") + strlen("_v");
                if(software_substr == nullptr) {
                    continue;
                }
                for (size_t k = 0; k < sizeof(soft_ware_version) - 1; k++) {
                    if (software_substr[k] != '.'&& software_substr[k] != '_') {
                        soft_ware_version[k] = software_substr[k];
                    } else {
                        soft_ware_version[k] = 0;
                        break;
                    }
                }
                int new_hard_version = atoi(hardware_version);
                if(cur_hw_ver != new_hard_version) {
                    LOGD("Hard version not right, cur hard version:%d, new hard version:%d", cur_hw_ver, new_hard_version);
                    //TODO 暂时屏蔽硬件版本校验
                    //continue;
                }
                int new_ver = strtol(soft_ware_version, nullptr, 16);
                LOGD("newVer %d, needLen = %d,giveLen=%d\n", new_ver, (strlen(ptr->d_name) + strlen(path) + 1),
                     (size_t)(max_name_len - 1));
                // TODO:是否能降级,降级应该允许
                if (new_ver != cur_fw_ver && (strlen(ptr->d_name) + strlen(path) + 1) < (size_t)(max_name_len - 1)) {
                    snprintf(out_name, max_name_len, "%s", path);
                    LOGD("Find the new mcu version:%s", out_name);
                    ret = new_ver;
                    break;
                } else {
                    LOGD("The same mcu software version");
                    continue;
                }
            }
        }
    }
    closedir(dir);

    return ret;
#endif   // _WINDOWS
}