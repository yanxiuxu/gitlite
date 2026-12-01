#ifndef REPOSITORY_H
#define REPOSITORY_H

#include <map>
#include <set>
#include <string>
#include <vector>

#include "Commit.h"

// ============================================================================
// Repository：仓库持久化状态的唯一入口。
//
//   它不打印任何东西，也不做命令逻辑，只负责「读写 .gitlite 里的文件」。
//
// 目录布局（createLayout 只建目录，文件由各命令自己写）：
//
//   .gitlite/HEAD                   文件，内容：ref: refs/heads/master
//   .gitlite/index                  文件，暂存区
//   .gitlite/refs/heads/<分支名>     文件，内容：40 位提交 ID
//   .gitlite/refs/tags/<标签名>      文件，内容：40 位提交 ID
//   .gitlite/objects/commit/<ID>    文件，内容：Commit::serialize() 的文本
//   .gitlite/objects/blob/<哈希>     文件，内容：文件原文
//
// 注释里的 <分支名>、<ID> 都是【占位符】，不是字面量：
//   比如 <分支名> 填 master 时，那个路径就是 .gitlite/refs/heads/master
// ============================================================================
class Repository {
public:
    // 元数据目录名，固定返回 ".gitlite"。
    // main.cpp 的 checkCWD 依赖这个方法，不能删、不能改名。
    static std::string getGitliteDir();

    // ---------- 路径：只拼字符串，不读写文件 ----------
    std::string headPath() const;                           // 返回 ".gitlite/HEAD"
    std::string indexPath() const;                          // 返回 ".gitlite/index"
    std::string branchPath(const std::string& name) const;  // name="master" → ".gitlite/refs/heads/master"
    std::string tagPath(const std::string& name) const;     // name="v1" → ".gitlite/refs/tags/v1"
    std::string commitPath(const std::string& id) const;    // id="4db9.." → ".gitlite/objects/commit/4db9.."
    std::string blobPath(const std::string& id) const;      // id="71a5.." → ".gitlite/objects/blob/71a5.."

    // ---------- 初始化 ----------
    bool initialized() const;   // ".gitlite" 是不是一个目录
    void createLayout() const;  // 建 4 个目录（不建 HEAD、不建提交）

    // ---------- 对象库 ----------
    std::string putCommit(const Commit& c) const;   // 存提交，返回 ID
    Commit getCommit(const std::string& id) const;  // 读提交，读不到返回空对象
    bool hasCommit(const std::string& id) const;
    std::string putBlob(const std::string& content) const;  // 存内容，返回哈希
    std::string getBlob(const std::string& id) const;

    // ---------- 引用 ----------
    std::string headBranch() const;   // 读 HEAD，得到 "master"
    void setHeadBranch(const std::string& name) const;
    std::string branchHead(const std::string& name) const;  // 读分支文件，得到 40 位 ID
    void setBranchHead(const std::string& name, const std::string& id) const;
    bool branchExists(const std::string& name) const;
    void removeBranch(const std::string& name) const;       // 只删引用文件，不删提交
    std::vector<std::string> branchNames() const;           // 已按字典序排序

    // ---------- 当前提交（add / commit 用） ----------
    std::string headId() const;  // 当前分支头提交的 ID
    Commit headCommit() const;   // 当前分支头提交对象

    // ---------- 暂存区 index（add / commit / rm / status 用） ----------
    // index 文件格式（每行一条，用 Tab 分隔）：
    //     a<TAB>文件名<TAB>blob哈希     待添加
    //     r<TAB>文件名                  待删除
    // 文件不存在时，读出来是两个空集合，不要报错。
    std::map<std::string, std::string> stagedAdd() const;   // 待添加：文件名 -> blob 哈希
    std::set<std::string> stagedRemove() const;             // 待删除：文件名集合
    void saveIndex(const std::map<std::string, std::string>& added,
                   const std::set<std::string>& removed) const;  // 覆盖写 index

    // ---------- 工作区（add / status / checkout / reset / merge 用） ----------
    bool workExists(const std::string& name) const;      // 工作目录里有没有这个普通文件
    std::string readWorkFile(const std::string& name) const;
    void writeWorkFile(const std::string& name, const std::string& content) const;
    void deleteWorkFile(const std::string& name) const;
    std::vector<std::string> workFiles() const;          // 工作目录里的普通文件名（已排序）

    // ---------- 标签（tag 用） ----------
    std::string tagTarget(const std::string& name) const;  // 标签指向的提交 ID
    void setTag(const std::string& name, const std::string& id) const;
    bool tagExists(const std::string& name) const;
    std::vector<std::string> tagNames() const;             // 已排序

    // ---------- revision 解析（tag rev / checkout rev / reset / diff / show 用） ----------
    std::vector<std::string> allCommitIds() const;  // 对象库里所有提交 ID（用于前缀匹配）
    bool resolveRevision(const std::string& text, std::string& out) const;

    // ---------- 提交图（merge 用） ----------
    std::set<std::string> ancestors(const std::string& id) const;  // 全部祖先（含自身）
    std::string mergeBase(const std::string& a, const std::string& b) const;

    // ---------- 忽略规则（add / status / merge 用） ----------
    // 读工作目录根下的 .gitliteignore；文件不存在时一切都不忽略。
    bool isIgnored(const std::string& name) const;
};

#endif  // REPOSITORY_H
