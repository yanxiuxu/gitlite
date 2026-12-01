#include "../include/Commit.h"
#include "../include/Utils.h"
#include <sstream>

std::string Commit::serialize() const{
    std::string result = "type=commit\n";
    result += "msg=";
    result += message;
    result += "\n";

    result += "time=";
    result += std::to_string(timeT);
    result += "\n";

    for(int i = 0;i < (int)parents.size();i ++){
        result += "parent=";
        std::string s = parents[i];
        result += s;
        result += "\n";
    }

    for(const auto& e : files){
        result += "file=";
        result += e.first;
        result += " ";
        result += e.second;
        result += "\n";
    }

    return result;
}
Commit Commit::parse(const std::string &text){
    Commit c;
    std::istringstream in(text);
    std::string s;
    while(std::getline(in,s)){
        if(s.rfind("msg=",0) == 0){
            c.message = s.substr(4);
        }else if(s.rfind("time=",0) == 0){
            c.timeT = std::stoll(s.substr(5));
        }else if(s.rfind("parent=",0) == 0){
            c.parents.emplace_back(s.substr(7));
        }else if(s.rfind("file=",0) == 0){
            std::string rest = s.substr(5);
            std::size_t sp = rest.rfind(' ');
            c.files[rest.substr(0, sp)] = rest.substr(sp + 1);
        }
    }
    return c;
}
std::string Commit::computeId() const{
    return Utils::sha1(serialize());
}
