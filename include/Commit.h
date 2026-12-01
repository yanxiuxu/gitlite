#ifndef COMMIT_H
#define COMMIT_H

// 建议类：抽象一次提交（消息、时间戳、父提交、文件快照），可自由设计或删除。
// tag 是指向提交的仓库引用，不属于 Commit 对象自身。
#include<map>
#include<string>
#include<vector>

class Commit {
    public:
        std::string message = "";
        long long timeT = 0;
        std::vector<std::string> parents;
        std::map<std::string,std::string> files;
        std::string id;

        std::string serialize() const;
        static Commit parse(const std::string &text);
        std::string computeId() const;
};
#endif // COMMIT_H
