#include "../include/SomeObj.h"

#include <ctime>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "../include/Commit.h"
#include "../include/Utils.h"
#include "../include/Repository.h"

#include <algorithm>
#include <cstdio>

SomeObj::SomeObj() {}

namespace {

std::string formatCommitDate(long long timeT) {
    static const char* kWeek[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    static const char* kMon[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                 "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    std::time_t raw = static_cast<std::time_t>(timeT);
    struct tm parts;
    localtime_r(&raw, &parts);

    char zone[8] = {0};
    std::strftime(zone, sizeof(zone), "%z", &parts);

    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%s %s %02d %02d:%02d:%02d %d %s",
                  kWeek[parts.tm_wday % 7], kMon[parts.tm_mon % 12], parts.tm_mday,
                  parts.tm_hour, parts.tm_min, parts.tm_sec,
                  parts.tm_year + 1900, zone);
    return std::string(buffer);
}

void printOneLogEntry(const Commit& c) {
    std::cout << "===\n";
    std::cout << "commit " << c.id << "\n";
    if (c.parents.size() >= 2) {
        std::cout << "Merge: " << c.parents[0].substr(0, 7) << " "
                  << c.parents[1].substr(0, 7) << "\n";
    }
    std::cout << "Date: " << formatCommitDate(c.timeT) << "\n";
    std::cout << c.message << "\n";
    std::cout << "\n";
}

}

void SomeObj::init() {

    Repository repo;

    if(repo.initialized()){
        Utils::exitWithMessage("A Gitlite version-control system already exists in the current directory.");
        return;
    }

    repo.createLayout();

    Commit c;
    c.message = "initial commit";
    c.timeT = 0;

    std::string id = repo.putCommit(c);

    repo.setBranchHead("master", id);

    repo.setHeadBranch("master");
    return;
}

void SomeObj::add(const std::string& f) {

    Repository rep;
    if(!rep.workExists(f)){
        Utils::exitWithMessage("File does not exist.");
        return;
    }
    Commit head = rep.headCommit();
    std::string hash = rep.putBlob(rep.readWorkFile(f));
    auto added = rep.stagedAdd();
    auto removed = rep.stagedRemove();

    if (rep.isIgnored(f) && head.files.count(f) == 0 && added.count(f) == 0) {
        return;
    }
    if(head.files.count(f) && head.files[f] == hash){
        added.erase(f);
        removed.erase(f);
    }else{
        removed.erase(f);
        added[f] = hash;
    }
    rep.saveIndex(added,removed);
}

void SomeObj::commit(const std::string& m) {

    Repository rep;
    if(m == ""){
        Utils::exitWithMessage("Please enter a commit message.");
        return;
    }
    auto added = rep.stagedAdd();
    auto removed = rep.stagedRemove();
    if(added.empty() && removed.empty()){
        Utils::exitWithMessage("No changes added to the commit.");
        return;
    }
    Commit head = rep.headCommit();
    Commit h;
    h.message = m;
    h.timeT = (long long)std::time(nullptr);
    h.parents.push_back(head.id);
    h.files = head.files;
    for(auto &name :removed) h.files.erase(name);
    for(auto &e : added) h.files[e.first] = e.second;
    std::string id = rep.putCommit(h);
    rep.setBranchHead(rep.headBranch(),id);
    rep.saveIndex({},{});
}

void SomeObj::rm(const std::string& f) {

    Repository rep;
    Commit head = rep.headCommit();
    auto added = rep.stagedAdd();
    auto removed = rep.stagedRemove();
    if(added.count(f) && !head.files.count(f)){
        added.erase(f);
        rep.saveIndex(added,removed);
        return;
    }else if(head.files.count(f)){
        added.erase(f);
        removed.insert(f);
        rep.saveIndex(added,removed);
        if(rep.workExists(f)) rep.deleteWorkFile(f);
        return;
    }else{
        Utils::exitWithMessage("No reason to remove the file.");
    }
    return;
}

void SomeObj::log() {
    Repository repo;
    std::set<std::string> seen;
    std::string id = repo.headId();
    while (!id.empty() && seen.count(id) == 0) {
        seen.insert(id);
        Commit c = repo.getCommit(id);
        printOneLogEntry(c);
        id = c.parents.empty() ? std::string() : c.parents[0];
    }
}

void SomeObj::globalLog() {
    Repository repo;

    std::set<std::string> starts;
    for (const std::string& name : repo.branchNames()) {
        starts.insert(repo.branchHead(name));
    }
    for (const std::string& name : repo.tagNames()) {
        starts.insert(repo.tagTarget(name));
    }

    std::set<std::string> seen;
    std::vector<std::string> stack(starts.begin(), starts.end());
    std::vector<Commit> commits;
    while (!stack.empty()) {
        std::string id = stack.back();
        stack.pop_back();
        if (id.empty() || !repo.hasCommit(id) || !seen.insert(id).second) {
            continue;
        }
        Commit c = repo.getCommit(id);
        commits.push_back(c);
        for (const std::string& p : c.parents) {
            stack.push_back(p);
        }
    }

    std::sort(commits.begin(), commits.end(),
              [](const Commit& a, const Commit& b) {
                  if (a.timeT != b.timeT) {
                      return a.timeT > b.timeT;
                  }
                  return a.id < b.id;
              });

    for (const Commit& c : commits) {
        printOneLogEntry(c);
    }
}

void SomeObj::listTags() {
    Repository repo;
    for (const std::string& name : repo.tagNames()) {
        std::cout << name << " " << repo.tagTarget(name) << "\n";
    }
}

void SomeObj::tag(const std::string& n) {

    Repository rep;
    if(rep.tagExists(n)){
        Utils::exitWithMessage("A tag with that name already exists.");
        return;
    }
    rep.setTag(n,rep.headId());
    return;
}

void SomeObj::tag(const std::string& n, const std::string& rev) {

    Repository rep;
    if(rep.tagExists(n)){
        Utils::exitWithMessage("A tag with that name already exists.");
        return;
    }
    std::string id;
    if(!rep.resolveRevision(rev,id)){
        Utils::exitWithMessage("No commit with that id exists.");
        return;
    }
    rep.setTag(n,id);
    return;
}

void SomeObj::status() {
    Repository repo;
    const Commit head = repo.headCommit();
    const std::map<std::string, std::string> added = repo.stagedAdd();
    const std::set<std::string> removed = repo.stagedRemove();
    const std::string currentBranch = repo.headBranch();

    std::vector<std::string> branchLines;
    for (const std::string& name : repo.branchNames()) {
        branchLines.push_back((name == currentBranch ? "*" : "") + name);
    }

    std::vector<std::string> staged;
    for (const auto& entry : added) {
        staged.push_back(entry.first);
    }

    std::vector<std::string> removedFiles(removed.begin(), removed.end());

    std::set<std::string> candidates;
    for (const auto& entry : head.files) {
        candidates.insert(entry.first);
    }
    for (const auto& entry : added) {
        candidates.insert(entry.first);
    }
    std::vector<std::string> modified;
    for (const std::string& f : candidates) {
        if (removed.count(f) != 0) {
            continue;
        }
        std::string expected;
        if (added.count(f) != 0) {
            expected = added.at(f);
        } else {
            expected = head.files.at(f);
        }
        if (!repo.workExists(f)) {
            modified.push_back(f + " (deleted)");
        } else if (Utils::sha1(repo.readWorkFile(f)) != expected) {
            modified.push_back(f + " (modified)");
        }
    }

    std::vector<std::string> untracked;
    for (const std::string& f : repo.workFiles()) {
        if (added.count(f) != 0) {
            continue;
        }
        if (head.files.count(f) != 0) {
            if (removed.count(f) == 0) {
                continue;
            }
            untracked.push_back(f);
            continue;
        }
        if (removed.count(f) != 0) {
            continue;
        }
        if (repo.isIgnored(f)) {
            continue;
        }
        untracked.push_back(f);
    }

    std::sort(staged.begin(), staged.end());
    std::sort(removedFiles.begin(), removedFiles.end());
    std::sort(modified.begin(), modified.end());
    std::sort(untracked.begin(), untracked.end());

    struct Section {
        const char* title;
        const std::vector<std::string>* items;
    };
    const Section sections[] = {
        {"=== Branches ===", &branchLines},
        {"=== Staged Files ===", &staged},
        {"=== Removed Files ===", &removedFiles},
        {"=== Modifications Not Staged For Commit ===", &modified},
        {"=== Untracked Files ===", &untracked},
    };
    const int count = static_cast<int>(sizeof(sections) / sizeof(sections[0]));
    for (int i = 0; i < count; ++i) {
        std::cout << sections[i].title << "\n";
        for (const std::string& line : *sections[i].items) {
            std::cout << line << "\n";
        }
        if (i + 1 < count) {
            std::cout << "\n";
        }
    }
}

void SomeObj::branch(const std::string& b) {

    Repository rep;
    if(rep.branchExists(b)){
        Utils::exitWithMessage("A branch with that name already exists.");
        return ;
    }
    rep.setBranchHead(b,rep.headId());
    return;
}

void SomeObj::rmBranch(const std::string& b) {

    Repository rep;
    if(!rep.branchExists(b)){
        Utils::exitWithMessage("A branch with that name does not exist.");
        return;
    }
    if(rep.headBranch() == b){
        Utils::exitWithMessage("Cannot remove the current branch.");
        return;
    }
    rep.removeBranch(b);
    return;
}

void SomeObj::checkoutBranch(const std::string& b) {
    Repository repo;

    if (!repo.branchExists(b)) {
        Utils::exitWithMessage("No such branch exists.");
    }

    if (b == repo.headBranch()) {
        Utils::exitWithMessage("No need to checkout the current branch.");
    }

    const Commit current = repo.headCommit();
    const Commit target = repo.getCommit(repo.branchHead(b));
    const std::map<std::string, std::string> added = repo.stagedAdd();

    for (const auto& entry : target.files) {
        const std::string& f = entry.first;
        if (repo.workExists(f) && current.files.count(f) == 0 &&
            added.count(f) == 0 && !repo.isIgnored(f)) {
            Utils::exitWithMessage(
                "There is an untracked file in the way; delete it, or add and commit it first.");
        }
    }

    for (const auto& entry : target.files) {
        repo.writeWorkFile(entry.first, repo.getBlob(entry.second));
    }

    for (const auto& entry : current.files) {
        if (target.files.count(entry.first) == 0) {
            repo.deleteWorkFile(entry.first);
        }
    }

    repo.setHeadBranch(b);
    const std::map<std::string, std::string> emptyAdded;
    const std::set<std::string> emptyRemoved;
    repo.saveIndex(emptyAdded, emptyRemoved);
}

void SomeObj::checkoutFile(const std::string& f) {
    Repository repo;
    const Commit head = repo.headCommit();
    auto it = head.files.find(f);
    if (it == head.files.end()) {
        Utils::exitWithMessage("File does not exist in that commit.");
    }
    repo.writeWorkFile(f, repo.getBlob(it->second));
}

void SomeObj::checkoutFileInCommit(const std::string& rev, const std::string& f) {
    Repository repo;
    std::string id;
    if (!repo.resolveRevision(rev, id)) {
        Utils::exitWithMessage("No commit with that id exists.");
    }
    const Commit c = repo.getCommit(id);
    auto it = c.files.find(f);
    if (it == c.files.end()) {
        Utils::exitWithMessage("File does not exist in that commit.");
    }
    repo.writeWorkFile(f, repo.getBlob(it->second));
}

void SomeObj::reset(const std::string& rev) {

    Repository rep;
    std::string id = "";
    if (!rep.resolveRevision(rev, id)) {
        Utils::exitWithMessage("No commit with that id exists.");
        return;
    }
    Commit target = rep.getCommit(id);
    const Commit current = rep.headCommit();
    const std::map<std::string, std::string> added = rep.stagedAdd();

    for (const auto& entry : target.files) {
        const std::string& f = entry.first;
        if (rep.workExists(f) && current.files.count(f) == 0 &&
            added.count(f) == 0 && !rep.isIgnored(f)) {
            Utils::exitWithMessage(
                "There is an untracked file in the way; delete it, or add and commit it first.");
        }
    }

    for (const auto& entry : target.files) {
        rep.writeWorkFile(entry.first, rep.getBlob(entry.second));
    }

    for (const auto& entry : current.files) {
        if (target.files.count(entry.first) == 0) {
            rep.deleteWorkFile(entry.first);
        }
    }

    rep.setBranchHead(rep.headBranch(), id);

    const std::map<std::string, std::string> emptyAdded;
    const std::set<std::string> emptyRemoved;
    rep.saveIndex(emptyAdded, emptyRemoved);
}

void SomeObj::merge(const std::string& b) {
    Repository rep;

    const std::map<std::string, std::string> idxAdd = rep.stagedAdd();
    const std::set<std::string> idxRem = rep.stagedRemove();
    if (!idxAdd.empty() || !idxRem.empty()) {
        Utils::exitWithMessage("You have uncommitted changes.");
    }

    if (!rep.branchExists(b)) {
        Utils::exitWithMessage("A branch with that name does not exist.");
    }

    const std::string curBranch = rep.headBranch();
    if (b == curBranch) {
        Utils::exitWithMessage("Cannot merge a branch with itself.");
    }

    Commit c = rep.headCommit();
    Commit g = rep.getCommit(rep.branchHead(b));
    const std::string baseId = rep.mergeBase(c.id, g.id);
    Commit ba = rep.getCommit(baseId);

    if (baseId == g.id) {
        Utils::message("Given branch is an ancestor of the current branch.");
        return;
    }

    if (baseId == c.id) {
        for (const auto& e : g.files) {
            if (rep.workExists(e.first) && c.files.count(e.first) == 0 &&
                idxAdd.count(e.first) == 0 && !rep.isIgnored(e.first)) {
                Utils::exitWithMessage(
                    "There is an untracked file in the way; delete it, or add and commit it first.");
            }
        }
        for (const auto& e : g.files) {
            rep.writeWorkFile(e.first, rep.getBlob(e.second));
        }
        for (const auto& e : c.files) {
            if (g.files.count(e.first) == 0) {
                rep.deleteWorkFile(e.first);
            }
        }
        rep.setBranchHead(curBranch, g.id);
        const std::map<std::string, std::string> emptyA;
        const std::set<std::string> emptyR;
        rep.saveIndex(emptyA, emptyR);
        Utils::message("Current branch fast-forwarded.");
        return;
    }

    std::set<std::string> names;
    for (const auto& e : c.files)  names.insert(e.first);
    for (const auto& e : g.files)  names.insert(e.first);
    for (const auto& e : ba.files) names.insert(e.first);

    auto hashOf = [](const std::map<std::string, std::string>& files,
                     const std::string& name) -> std::string {
        auto it = files.find(name);
        return it == files.end() ? std::string() : it->second;
    };

    struct Plan {
        int action;
        std::string hash;
    };
    std::map<std::string, Plan> plans;
    for (const std::string& f : names) {
        const std::string bH = hashOf(ba.files, f);
        const std::string cH = hashOf(c.files, f);
        const std::string gH = hashOf(g.files, f);
        Plan p;
        p.action = 0;
        if (cH == bH) {
            if (gH != bH) {
                if (gH.empty()) {
                    p.action = 2;
                } else {
                    p.action = 1;
                    p.hash = gH;
                }
            }
        } else {
            if (gH == bH || gH == cH) {
                p.action = 0;
            } else {
                p.action = 3;
                p.hash = gH;
            }
        }
        plans[f] = p;
    }

    for (const auto& kv : plans) {
        if (kv.second.action == 0) {
            continue;
        }
        if (rep.workExists(kv.first) && c.files.count(kv.first) == 0 &&
            idxAdd.count(kv.first) == 0 && !rep.isIgnored(kv.first)) {
            Utils::exitWithMessage(
                "There is an untracked file in the way; delete it, or add and commit it first.");
        }
    }

    std::map<std::string, std::string> snapshot = c.files;
    std::map<std::string, std::string> newAdded;
    bool conflicted = false;
    for (const auto& kv : plans) {
        const std::string& f = kv.first;
        if (kv.second.action == 1) {
            rep.writeWorkFile(f, rep.getBlob(kv.second.hash));
            snapshot[f] = kv.second.hash;
            newAdded[f] = kv.second.hash;
        } else if (kv.second.action == 2) {
            if (rep.workExists(f)) {
                rep.deleteWorkFile(f);
            }
            snapshot.erase(f);
        } else if (kv.second.action == 3) {
            std::string curText = c.files.count(f) ? rep.getBlob(c.files.at(f)) : std::string();
            std::string givText = g.files.count(f) ? rep.getBlob(g.files.at(f)) : std::string();
            if (!curText.empty() && curText.back() != '\n') {
                curText += '\n';
            }
            if (!givText.empty() && givText.back() != '\n') {
                givText += '\n';
            }
            std::string merged = "<<<<<<< HEAD\n" + curText + "=======\n" + givText + ">>>>>>>\n";
            const std::string nh = rep.putBlob(merged);
            rep.writeWorkFile(f, merged);
            snapshot[f] = nh;
            newAdded[f] = nh;
            conflicted = true;
        }
    }

    Commit mc;
    mc.message = "Merged " + b + " into " + curBranch + ".";
    mc.timeT = static_cast<long long>(std::time(nullptr));
    mc.parents.push_back(c.id);
    mc.parents.push_back(g.id);
    mc.files = snapshot;
    const std::string newId = rep.putCommit(mc);
    rep.setBranchHead(curBranch, newId);

    const std::map<std::string, std::string> emptyA;
    const std::set<std::string> emptyR;
    rep.saveIndex(emptyA, emptyR);

    if (conflicted) {
        Utils::message("Encountered a merge conflict.");
    }
}

void SomeObj::addRemote(const std::string&, const std::string&) {}

void SomeObj::rmRemote(const std::string&) {}

void SomeObj::push(const std::string&, const std::string&) {}

void SomeObj::fetch(const std::string&, const std::string&) {}

void SomeObj::pull(const std::string&, const std::string&) {}

namespace {

std::vector<std::string> splitLines(const std::string& text) {
    std::vector<std::string> result;
    size_t pos = 0;
    while(pos < text.size()){
        size_t nl = text.find('\n',pos);
        if(nl == std::string::npos){
            result.push_back(text.substr(pos));
            break;
        }
        result.push_back(text.substr(pos,nl - pos + 1));
        pos = nl + 1;
    }
    return result;
}

int max(const int &a,const int &b){
    return (a > b)? a : b;
}
std::vector<std::vector<int>> lcsTable(const std::vector<std::string>& a,const std::vector<std::string>& b){
    size_t n = a.size();
    size_t m = b.size();
    std::vector<std::vector<int>> dp(n + 1,std::vector<int>(m + 1,0));
    for(size_t i = n;i -- > 0;){
        for(size_t j = m;j -- > 0;){
            if(a[i] == b[j]){
                dp[i][j] = dp[i + 1][j + 1] + 1;
            }else{
                dp[i][j] = std::max(dp[i + 1][j],dp[i][j + 1]);
            }
        }
    }
    return dp;
}

void printFileDiff(const std::string& name,bool hasOld, const std::string& oldText,bool hasNew, const std::string& newText) {

    std::cout << "diff --gitlite a/" << name << " b/" << name << "\n";
    if(hasOld){
        std::cout << "--- a/" << name << "\n";
    }else{
        std::cout << "--- /dev/null\n";
    }
    if(hasNew){
        std::cout << "+++ b/" << name << "\n";
    }else{
        std::cout << "+++ /dev/null\n";
    }

    std::vector<std::string> a = splitLines(oldText);
    std::vector<std::string> b = splitLines(newText);
    if(a.empty() && b.empty()) return;

    std::vector<std::vector<int>> dp = lcsTable(a,b);

    struct Op {
        char type;
        std::string line;
    };
    std::vector<Op> ops;
    size_t i = 0;
    size_t j = 0;
    while(i < a.size() || j < b.size()){
        if(i < a.size() && j < b.size() && a[i] == b[j]){
            ops.push_back({' ',a[i]});
            i ++;
            j ++;
        }else if(i < a.size() && (j >= b.size() || dp[i + 1][j] >= dp[i][j + 1])){
            ops.push_back({'-',a[i]});
            i ++;
        }else{
            ops.push_back({'+',b[j]});
            j ++;
        }
    }

    struct Group {
        size_t first;
        size_t last;
    };
    std::vector<Group> groups;
    for(size_t k = 0;k < ops.size();k ++){
        if(ops[k].type == ' ') continue;
        if(groups.empty()){
            groups.push_back({k,k});
        }else if(k - groups.back().last - 1 <= 6){
            groups.back().last = k;
        }else{
            groups.push_back({k,k});
        }
    }

    size_t oldBefore = 0;
    size_t newBefore = 0;
    size_t cursor = 0;
    for(size_t g = 0;g < groups.size();g ++){
        size_t start = groups[g].first >= 3 ? groups[g].first - 3 : 0;
        size_t end = groups[g].last + 3;
        if(end >= ops.size()) end = ops.size() - 1;

        while(cursor < start){
            if(ops[cursor].type != '+') oldBefore ++;
            if(ops[cursor].type != '-') newBefore ++;
            cursor ++;
        }

        size_t oldCount = 0;
        size_t newCount = 0;
        for(size_t k = start;k <= end;k ++){
            if(ops[k].type != '+') oldCount ++;
            if(ops[k].type != '-') newCount ++;
        }
        size_t oldStart = oldCount == 0 ? 0 : oldBefore + 1;
        size_t newStart = newCount == 0 ? 0 : newBefore + 1;

        std::cout << "@@ -" << oldStart << "," << oldCount
                  << " +" << newStart << "," << newCount << " @@\n";

        for(size_t k = start;k <= end;k ++){
            std::cout << ops[k].type << ops[k].line;
            if(!ops[k].line.empty() && ops[k].line.back() != '\n'){
                std::cout << "\n\\ No newline at end of file\n";
            }
            if(ops[k].type != '+') oldBefore ++;
            if(ops[k].type != '-') newBefore ++;
        }
        cursor = end + 1;
    }
}

}

void SomeObj::diff() {
    Repository repo;
    Commit head = repo.headCommit();
    for(const auto& e : head.files){
        std::string oldText = repo.getBlob(e.second);
        bool hasNew = repo.workExists(e.first);
        std::string newText = hasNew ? repo.readWorkFile(e.first) : "";
        if(hasNew && oldText == newText) continue;
        printFileDiff(e.first,true,oldText,hasNew,newText);
    }
}

void SomeObj::diffWithCommit(const std::string& rev) {
    Repository repo;
    std::string id;
    if(!repo.resolveRevision(rev,id)){
        Utils::exitWithMessage("No commit with that id exists.");
    }
    Commit old = repo.getCommit(id);
    for(const auto& e : old.files){
        std::string oldText = repo.getBlob(e.second);
        bool hasNew = repo.workExists(e.first);
        std::string newText = hasNew ? repo.readWorkFile(e.first) : "";
        if(hasNew && oldText == newText) continue;
        printFileDiff(e.first,true,oldText,hasNew,newText);
    }
}

void SomeObj::diffBetween(const std::string& rev1, const std::string& rev2) {
    Repository repo;
    std::string id1;
    std::string id2;
    if(!repo.resolveRevision(rev1,id1)){
        Utils::exitWithMessage("No commit with that id exists.");
    }
    if(!repo.resolveRevision(rev2,id2)){
        Utils::exitWithMessage("No commit with that id exists.");
    }
    Commit c1 = repo.getCommit(id1);
    Commit c2 = repo.getCommit(id2);
    std::set<std::string> names;
    for(const auto& e : c1.files) names.insert(e.first);
    for(const auto& e : c2.files) names.insert(e.first);
    for(const auto& f : names){
        bool hasOld = c1.files.count(f) != 0;
        bool hasNew = c2.files.count(f) != 0;
        std::string oldText = hasOld ? repo.getBlob(c1.files.at(f)) : "";
        std::string newText = hasNew ? repo.getBlob(c2.files.at(f)) : "";
        if(hasOld && hasNew && oldText == newText) continue;
        printFileDiff(f,hasOld,oldText,hasNew,newText);
    }
}

void SomeObj::show() {
    Repository repo;
    Commit c = repo.headCommit();
    printOneLogEntry(c);
    Commit parent;
    bool hasParent = !c.parents.empty();
    if(hasParent) parent = repo.getCommit(c.parents[0]);
    std::set<std::string> names;
    for(const auto& e : c.files) names.insert(e.first);
    if(hasParent){
        for(const auto& e : parent.files) names.insert(e.first);
    }
    for(const auto& f : names){
        bool hasOld = hasParent && parent.files.count(f) != 0;
        std::string oldText = hasOld ? repo.getBlob(parent.files.at(f)) : "";
        std::string newText = repo.getBlob(c.files.at(f));
        if(hasOld && oldText == newText) continue;
        printFileDiff(f,hasOld,oldText,true,newText);
    }
}

void SomeObj::show(const std::string& rev) {
    Repository repo;
    std::string id;
    if(!repo.resolveRevision(rev,id)){
        Utils::exitWithMessage("No commit with that id exists.");
    }
    Commit c = repo.getCommit(id);
    printOneLogEntry(c);
    Commit parent;
    bool hasParent = !c.parents.empty();
    if(hasParent) parent = repo.getCommit(c.parents[0]);
    std::set<std::string> names;
    for(const auto& e : c.files) names.insert(e.first);
    if(hasParent){
        for(const auto& e : parent.files) names.insert(e.first);
    }
    for(const auto& f : names){
        bool hasOld = hasParent && parent.files.count(f) != 0;
        std::string oldText = hasOld ? repo.getBlob(parent.files.at(f)) : "";
        std::string newText = repo.getBlob(c.files.at(f));
        if(hasOld && oldText == newText) continue;
        printFileDiff(f,hasOld,oldText,true,newText);
    }
}
