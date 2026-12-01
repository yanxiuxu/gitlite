#include "../include/Repository.h"
#include "../include/Utils.h"
#include <fstream>
#include <queue>

std::string Repository::getGitliteDir() {
    return ".gitlite";
}

std::string Repository::headPath() const {

    std::string result = "";
    result = Utils::join(Repository::getGitliteDir(), "HEAD");
    return result;
}

std::string Repository::indexPath() const {

    std::string result = "";
    result = Utils::join(Repository::getGitliteDir(), "index");
    return result;
}

std::string Repository::branchPath(const std::string& name) const {

    std::string result = "";
    result = Utils::join(getGitliteDir(), "refs/heads");
    result = Utils::join(result, name);
    return result;
}

std::string Repository::commitPath(const std::string& id) const {

    std::string result = "";
    result = Utils::join(getGitliteDir(), "objects/commit");
    result = Utils::join(result, id);
    return result;
}

std::string Repository::blobPath(const std::string& id) const {

    std::string result = "";
    result = Utils::join(getGitliteDir(), "objects/blob");
    result = Utils::join(result, id);
    return result;
}

bool Repository::initialized() const {

    if(Utils::isDirectory(getGitliteDir()) == true)  return true;
    return false;
}

void Repository::createLayout() const {

    Utils::createDirectories(Utils::join(getGitliteDir(), "refs/heads"));
    Utils::createDirectories(Utils::join(getGitliteDir(), "refs/tags"));
    Utils::createDirectories(Utils::join(getGitliteDir(), "objects/commit"));
    Utils::createDirectories(Utils::join(getGitliteDir(), "objects/blob"));
    return;
}

std::string Repository::putCommit(const Commit& c) const {

    std::string text = c.serialize();
    std::string id = Utils::sha1(text);
    Utils::writeContents(commitPath(id), text);
    return id;
}

Commit Repository::getCommit(const std::string& id) const {

    if(id == "" || !Utils::isFile(commitPath(id))) return Commit{};
    std::string text = Utils::readContentsAsString(commitPath(id));
    Commit c = Commit::parse(text);
    c.id = id;
    return c;
}

bool Repository::hasCommit(const std::string& id) const {

    if(id == "" || !Utils::isFile(commitPath(id))) return false;
    return true;
}

std::string Repository::putBlob(const std::string& content) const {

    std::string id = Utils::sha1(content);
    if(Utils::isFile(blobPath(id))) return id;
    Utils::writeContents(blobPath(id), content);
    return id;
}

std::string Repository::getBlob(const std::string& id) const {

    if(!Utils::isFile(blobPath(id))) return "";
    return Utils::readContentsAsString(blobPath(id));
}

std::string Repository::headBranch() const {

    if(!Utils::isFile(headPath()))  return "";
    std::string context = Utils::readContentsAsString(headPath());
    context.pop_back();
    std::istringstream in(context);
    std::string s;
    std::string result = "";
    while(std::getline(in,s)){
        if(s.rfind("ref: refs/heads/", 0) == 0){
            result = s.substr(16);
        }else{
            result = context;
        }
    }
    return result;
}

void Repository::setHeadBranch(const std::string& name) const {

    Utils::writeContents(headPath(), "ref: refs/heads/" + name + "\n");
}

std::string Repository::branchHead(const std::string& name) const {

    if(!Utils::isFile(branchPath(name))) return "";
    std::string context = Utils::readContentsAsString(branchPath(name));
    if(!context.empty()) context.pop_back();
    return context;
}

void Repository::setBranchHead(const std::string& name, const std::string& id) const {

    Utils::writeContents(branchPath(name), id + "\n");
}

bool Repository::branchExists(const std::string& name) const {

    if(!Utils::isFile(branchPath(name)) || name == "") return false;
    return true;
}

std::vector<std::string> Repository::branchNames() const {

    std::vector<std::string> result = Utils::plainFilenamesIn(Utils::join(getGitliteDir(), "refs/heads"));
    return result;
}

std::string Repository::tagPath(const std::string& name) const {

    std::string result = Utils::join(getGitliteDir(), "refs/tags");
    result = Utils::join(result, name);
    return result;
}

std::string Repository::headId() const {

    std::string result = branchHead(headBranch());
    return result;
}

Commit Repository::headCommit() const {

    Commit c;
    c = getCommit(headId());
    return c;
}

std::map<std::string, std::string> Repository::stagedAdd() const {

    std::map<std::string, std::string> m;
    if(!Utils::isFile(indexPath())) return m;
    std::string text = Utils::readContentsAsString(indexPath());
    std::istringstream in(text);
    std::string s = "";
    while(std::getline(in,s)){
        if(s.rfind("a\t",0) == 0){
            s = s.substr(2);
            size_t num = s.find("\t");
            if(num > (size_t)s.size()) continue;
            std::string name = s.substr(0,num);
            std::string hash = s.substr(num + 1);
            m.insert({name,hash});
        }
    }
    return m;
}

std::set<std::string> Repository::stagedRemove() const {

    std::set<std::string> set;
    if(!Utils::isFile(indexPath())) return set;
    std::string text = Utils::readContentsAsString(indexPath());
    std::istringstream in(text);
    std::string s = "";
    while(std::getline(in,s)){
        if(s.rfind("r\t",0) == 0){
            s = s.substr(2);
            set.insert(s);
        }
    }
    return set;
}

void Repository::saveIndex(const std::map<std::string, std::string>& added,
                           const std::set<std::string>& removed) const {

    std::string text = "";
    for (const auto& s : added){
        text += "a\t";
        text += s.first;
        text += "\t";
        text += s.second;
        text += "\n";
    }
    for (const auto& s : removed){
        text += "r\t";
        text += s;
        text += "\n";
    }
    Utils::writeContents(indexPath(),text);
}

bool Repository::workExists(const std::string& name) const {

    if(Utils::isFile(name)) return true;
    return false;
}

std::string Repository::readWorkFile(const std::string& name) const {

    std::string result;
    result = Utils::readContentsAsString(name);
    return result;
}

void Repository::writeWorkFile(const std::string& name, const std::string& content) const {

    Utils::writeContents(name,content);
    return;
}

void Repository::deleteWorkFile(const std::string& name) const {

    if(Utils::isFile(name) == true)  std::remove(name.c_str());
    return;
}

std::vector<std::string> Repository::workFiles() const {

    return Utils::plainFilenamesIn(".");
}

std::string Repository::tagTarget(const std::string& name) const {

    if(!Utils::isFile(tagPath(name))) return "";
    std::string context = Utils::readContentsAsString(tagPath(name));
    if(!context.empty()) context.pop_back();
    return context;
}

void Repository::setTag(const std::string& name, const std::string& id) const {

    Utils::writeContents(tagPath(name), id + "\n");
}

bool Repository::tagExists(const std::string& name) const {

    if(name != "" && Utils::isFile(tagPath(name))) return true;
    return false;
}

std::vector<std::string> Repository::tagNames() const {

    return Utils::plainFilenamesIn(Utils::join(getGitliteDir(), "refs/tags"));
}

void Repository::removeBranch(const std::string& name) const {

    std::remove(branchPath(name).c_str());
}

std::vector<std::string> Repository::allCommitIds() const {

    return Utils::plainFilenamesIn(Utils::join(getGitliteDir(), "objects/commit"));
}

bool Repository::resolveRevision(const std::string& text, std::string& out) const {

    if (text.empty()) {
        return false;
    }
    if (tagExists(text)) {
        out = tagTarget(text);
        return true;
    }
    if (text.size() == 40 && hasCommit(text)) {
        out = text;
        return true;
    }
    for (const std::string& id : allCommitIds()) {
        if (id.rfind(text, 0) == 0) {
            out = id;
            return true;
        }
    }
    return false;
}

std::set<std::string> Repository::ancestors(const std::string& id) const {

    std::set<std::string> seen;
    std::queue<std::string> q;
    q.push(id);
    while(!q.empty()){
        std::string s = q.front();
        q.pop();
        if(!s.find(s)){
            seen.insert(s);
            Commit c = getCommit(s);
            for(size_t i = 0;i < (size_t)c.parents.size(); i ++){
                q.push(c.parents[i]);
            }

        }
    }
    return seen;
}

std::string Repository::mergeBase(const std::string& a, const std::string& b) const {

    std::set<std::string> old = ancestors(a);
    std::set<std::string> vis;
    std::queue<std::string> q;
    q.push(b);
    while(!q.empty()){
        std::string s = q.front();
        q.pop();
        vis.insert(s);
        if(old.count(s) != 0){
            return s;
        }
        Commit c = getCommit(s);
        for(const auto &e : c.parents){
            if(vis.count(e) == 0) q.push(e);
        }
    }
    return "";
}

namespace {

bool globMatch(const std::string& pat, std::size_t pi,
               const std::string& text, std::size_t ti) {
    while (pi < pat.size()) {
        const char c = pat[pi];
        if (c == '\\' && pi + 1 < pat.size()) {
            ++pi;
            const char lit = pat[pi];
            if (ti >= text.size() || text[ti] != lit) {
                return false;
            }
            ++pi;
            ++ti;
        } else if (c == '*') {
            ++pi;
            for (std::size_t k = ti; k <= text.size(); ++k) {
                if (globMatch(pat, pi, text, k)) {
                    return true;
                }
            }
            return false;
        } else if (c == '?') {
            if (ti >= text.size()) {
                return false;
            }
            ++pi;
            ++ti;
        } else {
            if (ti >= text.size() || text[ti] != c) {
                return false;
            }
            ++pi;
            ++ti;
        }
    }
    return ti == text.size();
}

}
bool Repository::isIgnored(const std::string& name) const {
    const std::string ignorePath = ".gitliteignore";
    if (!Utils::isFile(ignorePath)) {
        return false;
    }

    std::istringstream in(Utils::readContentsAsString(ignorePath));
    std::string line;
    bool ignored = false;

    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty()) {
            continue;
        }
        if (line[0] == '#') {
            continue;
        }

        bool negated = false;
        std::size_t i = 0;
        if (line[0] == '!') {
            negated = true;
            i = 1;
        }
        if (i < line.size() && line[i] == '/') {
            ++i;
        }

        if (globMatch(line, i, name, 0)) {
            ignored = !negated;
        }
    }
    return ignored;
}
