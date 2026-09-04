#include "param_manager.hpp"

#include <mutex>
#include <sys/stat.h>

#include <nlohmann/json.hpp>

#include "file_utils.h"
#include "ld_log.h"
#include "default_config.h"

ParamManager::ParamManager() = default;
ParamManager::~ParamManager() = default;

bool ParamManager::Load(const std::string& path) {
    std::unique_lock<std::shared_mutex> lock(mutex_);
    return DoLoad(path);
}

bool ParamManager::ReloadIfChanged() {
    std::unique_lock<std::shared_mutex> lock(mutex_);
    if (fileState_.path.empty()) {
        return false;
    }

    FileState current{};
    current.path = fileState_.path;

    if (!FileUtils::FileExist(current.path)) {
        return false;
    }

    current.size = static_cast<std::size_t>(FileUtils::GetFileSize(current.path));

    struct stat file_stat {};
    if (::stat(current.path.c_str(), &file_stat) != 0) {
        LOGE("ParamManager::ReloadIfChanged stat failed for %s", current.path.c_str());
        return false;
    }
    current.mtime = file_stat.st_mtime;

    if (!StatChanged(current, fileState_)) {
        return false;
    }

    return DoLoad(current.path);
}

bool ParamManager::Has(const std::string& dottedPath) const {
    std::shared_lock<std::shared_mutex> lock(mutex_);
    return ResolveNode(dottedPath) != nullptr;
}

bool ParamManager::Loaded() const noexcept {
    std::shared_lock<std::shared_mutex> lock(mutex_);
    return root_ != nullptr;
}

std::size_t ParamManager::Size() const {
    std::shared_lock<std::shared_mutex> lock(mutex_);
    return root_ ? root_->size() : 0;
}

bool ParamManager::DoLoad(const std::string& path) {
    if (!FileUtils::FileExist(path)) {
        LOGE("ParamManager::Load file not found: %s", path.c_str());
        root_.reset();
        fileState_ = FileState{};
        return false;
    }

    std::string content;
    if (!FileUtils::ReadFileToStr(path.c_str(), content)) {
        LOGE("ParamManager::Load failed to read: %s", path.c_str());
        root_.reset();
        fileState_ = FileState{};
        return false;
    }

    try {
        auto newRoot = std::make_unique<nlohmann::json>(nlohmann::json::parse(content));
        root_ = std::move(newRoot);
    } catch (const nlohmann::json::parse_error& e) {
        LOGE("ParamManager::Load parse error in %s: %s", path.c_str(), e.what());
        root_.reset();
        fileState_ = FileState{};
        return false;
    }

    fileState_.path = path;
    fileState_.size = content.size();

    struct stat file_stat {};
    if (::stat(path.c_str(), &file_stat) == 0) {
        fileState_.mtime = file_stat.st_mtime;
    } else {
        fileState_.mtime = 0;
    }

    return true;
}

bool ParamManager::StatChanged(const FileState& current,
                               const FileState& previous) const noexcept {
    return current.size != previous.size || current.mtime != previous.mtime;
}

std::vector<std::string_view> ParamManager::SplitDottedPath(std::string_view path) {
    std::vector<std::string_view> segments;
    while (!path.empty() && path.front() == '.') {
        path.remove_prefix(1);
    }
    while (!path.empty() && path.back() == '.') {
        path.remove_suffix(1);
    }

    std::size_t start = 0;
    while (start <= path.size()) {
        std::size_t end = path.find('.', start);
        if (end == std::string_view::npos) {
            end = path.size();
        }
        if (end == start) {
            segments.clear();
            return segments;
        }
        segments.emplace_back(path.substr(start, end - start));
        start = end + 1;
    }
    return segments;
}

const nlohmann::json* ParamManager::ResolveNode(const std::string& dottedPath) const {
    if (!root_) {
        return nullptr;
    }

    const auto segments = SplitDottedPath(dottedPath);
    if (segments.empty()) {
        return nullptr;
    }

    const nlohmann::json* node = root_.get();
    for (const auto& segment : segments) {
        if (!node->is_object()) {
            return nullptr;
        }
        auto it = node->find(segment);
        if (it == node->end()) {
            return nullptr;
        }
        node = &*it;
    }

    // 兼容 L1 源文件格式 {"field": {"value": <实际值>, "type": "...", ...}}。
    // 叶子节点是含 "value" 子字段的对象时,自动解包到 value,使调用方
    // 可写 cfg.Get("time_zone", 8) 而非 cfg.Get("time_zone.value", 8)。
    // 对纯值 JSON (runtime.json) 无影响 —— 没有 "value" 子键时原样返回。
    if (node->is_object()) {
        auto it = node->find("value");
        if (it != node->end()) {
            node = &*it;
        }
    }

    return node;
}

ParamManager& ParamManagerInstance() {
    static ParamManager instance;
    return instance;
}

ParamManager& GLOBAL_PARAM() {
    static ParamManager* instance = []() -> ParamManager* {
        auto* p = new ParamManager();
        const char* kPath = CONFIG_MANAGER_GLOBAL_PATH;
        if (!p->Load(kPath)) {
            LOGW("GLOBAL_PARAM: failed to load %s", kPath);
        }
        return p;
    }();
    return *instance;
}
