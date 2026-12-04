#include "minic/codegen.hpp"
#include <sstream>
namespace minic {
namespace {
std::vector<std::string> split(const std::string&s){std::istringstream in(s);std::vector<std::string>v;std::string x;while(in>>x)v.push_back(x);return v;}
}
std::vector<std::string> generate_assembly(const std::vector<std::string>& ir){std::vector<std::string> out;for(const auto&line:ir){auto v=split(line);if(v.empty())continue;if(v[0].back()==':'){out.push_back(v[0]);continue;}if(v[0]=="goto"&&v.size()>1){out.push_back("JMP "+v[1]);continue;}if(v[0]=="if"&&v.size()>3){out.push_back("LOAD R1, "+v[1]);out.push_back("JNZ R1, "+v[3]);continue;}if(v[0]=="return"){if(v.size()>1){out.push_back("LOAD R1, "+v[1]);out.push_back("RET R1");}else out.push_back("RET");continue;}if(v.size()>=3&&v[1]=="="){if(v.size()>=4&&v[2]=="call"){std::string fn=v[3];if(!fn.empty()&&fn.back()==',')fn.pop_back();out.push_back("CALL "+fn);out.push_back("STORE "+v[0]+", R0");continue;}if(v.size()==3){out.push_back("LOAD R1, "+v[2]);out.push_back("STORE "+v[0]+", R1");continue;}if(v.size()>=5){out.push_back("LOAD R1, "+v[2]);std::string op=v[3]=="+"?"ADD":v[3]=="-"?"SUB":v[3]=="*"?"MUL":v[3]=="/"?"DIV":"CMP";out.push_back(op+" R1, "+v[4]);if(v[3]=="==")out.push_back("SETEQ R1");else if(v[3]=="<")out.push_back("SETLT R1");else if(v[3]==">")out.push_back("SETGT R1");out.push_back("STORE "+v[0]+", R1");}}else if(v[0]=="param"&&v.size()>1)out.push_back("PARAM "+v[1]);}return out;}
}
